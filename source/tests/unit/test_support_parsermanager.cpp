#include <gtest/gtest.h>

#include <unistd.h>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <list>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "kernel/simulator/ParserManager.h"
#include "kernel/simulator/ParserChangesInformation.h"
#include "kernel/simulator/SystemDependencyResolver.h"

TEST(SupportParserManagerClassTest, ResultDefaultsToFailureAndEmptyArtifacts) {
    ParserManager::GenerateNewParserResult result;

    EXPECT_FALSE(result.result);
    EXPECT_EQ(result.bisonMessages, "");
    EXPECT_EQ(result.lexMessages, "");
    EXPECT_EQ(result.compilationMessages, "");
    EXPECT_EQ(result.newParser.bisonFilename, "");
    EXPECT_EQ(result.newParser.flexFilename, "");
    EXPECT_EQ(result.newParser.compiledParserFilename, "");
}

TEST(SupportParserManagerClassTest, NewParserStartsWithEmptyPaths) {
    ParserManager::NewParser parser;

    EXPECT_EQ(parser.bisonFilename, "");
    EXPECT_EQ(parser.flexFilename, "");
    EXPECT_EQ(parser.compiledParserFilename, "");
}

TEST(ParserChangesInformationClassTest, LexicalFieldsDefaultToEmptyAndRoundTrip) {
    ParserChangesInformation changes;

    EXPECT_EQ(changes.getlexicalRules(), "");
    EXPECT_EQ(changes.getlexicalLiterals(), "");

    changes.setLexicalRules("[nN][qQ] {return make_fNQ();}");
    changes.setLexicalLiterals("// check QUEUE literal");

    EXPECT_EQ(changes.getlexicalRules(), "[nN][qQ] {return make_fNQ();}");
    EXPECT_EQ(changes.getlexicalLiterals(), "// check QUEUE literal");
}

TEST(SupportParserManagerClassTest, AggregateChangesOnEmptyListReturnsEmptyBundle) {
    ParserManager manager;
    std::list<ParserChangesInformation*> empty;

    std::unique_ptr<ParserChangesInformation> aggregated(manager.aggregateChanges(empty));

    ASSERT_NE(aggregated, nullptr);
    EXPECT_EQ(aggregated->getincludes(), "");
    EXPECT_EQ(aggregated->gettokens(), "");
    EXPECT_EQ(aggregated->getfunctionProdutions(), "");
    EXPECT_EQ(aggregated->getlexicalRules(), "");
    EXPECT_EQ(aggregated->getlexicalLiterals(), "");
}

TEST(SupportParserManagerClassTest, AggregateChangesMergesFragmentsFromMultiplePlugins) {
    ParserManager manager;

    ParserChangesInformation queueChanges;
    queueChanges.setIncludes("#include \"Queue.h\"");
    queueChanges.setTokens("%token <obj> fNQ");
    queueChanges.setLexicalRules("[nN][qQ] {return make_fNQ();}");

    ParserChangesInformation resourceChanges;
    resourceChanges.setIncludes("#include \"Resource.h\"");
    resourceChanges.setTokens("%token <obj> fNR");
    resourceChanges.setLexicalRules("[nN][rR] {return make_fNR();}");

    std::list<ParserChangesInformation*> changesList{&queueChanges, &resourceChanges};
    std::unique_ptr<ParserChangesInformation> aggregated(manager.aggregateChanges(changesList));

    ASSERT_NE(aggregated, nullptr);
    EXPECT_EQ(aggregated->getincludes(), "#include \"Queue.h\"\n#include \"Resource.h\"");
    EXPECT_EQ(aggregated->gettokens(), "%token <obj> fNQ\n%token <obj> fNR");
    EXPECT_EQ(aggregated->getlexicalRules(), "[nN][qQ] {return make_fNQ();}\n[nN][rR] {return make_fNR();}");
}

TEST(SupportParserManagerClassTest, AggregateChangesDeduplicatesIdenticalFragments) {
    ParserManager manager;

    ParserChangesInformation first;
    first.setIncludes("#include \"Queue.h\"");
    first.setFunctionProdutions("function: fNQ '(' QUEUE ')' { ... }");

    ParserChangesInformation second;
    second.setIncludes("#include \"Queue.h\"");
    second.setFunctionProdutions("function: fNQ '(' QUEUE ')' { ... }");

    std::list<ParserChangesInformation*> changesList{&first, &second};
    std::unique_ptr<ParserChangesInformation> aggregated(manager.aggregateChanges(changesList));

    ASSERT_NE(aggregated, nullptr);
    EXPECT_EQ(aggregated->getincludes(), "#include \"Queue.h\"");
    EXPECT_EQ(aggregated->getfunctionProdutions(), "function: fNQ '(' QUEUE ')' { ... }");
}

TEST(SupportParserManagerClassTest, AggregateChangesSkipsNullAndEmptyEntries) {
    ParserManager manager;

    ParserChangesInformation populated;
    populated.setTokens("%token <obj> fNUMSET");

    ParserChangesInformation emptyChanges;

    std::list<ParserChangesInformation*> changesList{nullptr, &emptyChanges, &populated};
    std::unique_ptr<ParserChangesInformation> aggregated(manager.aggregateChanges(changesList));

    ASSERT_NE(aggregated, nullptr);
    EXPECT_EQ(aggregated->gettokens(), "%token <obj> fNUMSET");
    EXPECT_EQ(aggregated->getincludes(), "");
}

namespace {

const std::string kBisonBase =
    "/****begin_Includes_plugins****/\n"
    "/****end_Includes_plugins****/\n"
    "/****begin_Tokens_plugins****/\n"
    "/****end_Tokens_plugins****/\n"
    "/****begin_TypeObj_plugins****/\n"
    "/****end_TypeObj_plugins****/\n"
    "/****begin_Expression_plugins****/\n"
    "/****end_Expression_plugins****/\n"
    "/****begin_ExpressionProdution_plugins****/\n"
    "/****end_ExpressionProdution_plugins****/\n"
    "/****begin_Assignment_plugins****/\n"
    "/****end_Assignment_plugins****/\n"
    "/**begin_FunctionProdution_plugins**/\n"
    "    | EXISTING_QUEUE_RULE\n"
    "/****end_FunctionProdution_plugins****/\n";

const std::string kFlexBase =
    "/**begin_Includes_plugins**/\n"
    "/**end_Includes_plugins**/\n"
    "%{/****begin_Lexical_plugins****/%}\n"
    "%{/****end_Lexical_plugins****/%}\n"
    "/****begin_LexicalLiterals_plugins****/\n"
    "/****end_LexicalLiterals_plugins****/\n";

void ExpectBlockInRegion(const std::string& content,
                         const std::string& beginToken,
                         const std::string& endToken,
                         const std::string& block) {
    const std::string::size_type begin = content.find(beginToken);
    const std::string::size_type end = content.find(endToken);
    const std::string::size_type pos = content.find(block);
    ASSERT_NE(begin, std::string::npos) << beginToken;
    ASSERT_NE(end, std::string::npos) << endToken;
    ASSERT_NE(pos, std::string::npos) << block;
    EXPECT_GT(pos, begin) << "block '" << block << "' should be after " << beginToken;
    EXPECT_LT(pos, end) << "block '" << block << "' should be before " << endToken;
}

} // namespace

TEST(SupportParserManagerClassTest, InjectBisonChangesPlacesBlocksInCorrectRegions) {
    ParserManager manager;

    ParserChangesInformation changes;
    changes.setIncludes("INC_BLOCK");
    changes.setTokens("TOK_BLOCK");
    changes.setTypeObjs("TYPE_BLOCK");
    changes.setExpressions("EXPR_BLOCK");
    changes.setExpressionProductions("EXPRPROD_BLOCK");
    changes.setAssignments("ASSIGN_BLOCK");
    changes.setFunctionProdutions("FUNC_BLOCK");

    const std::string out = manager.injectBisonChanges(kBisonBase, &changes);

    ExpectBlockInRegion(out, "begin_Includes_plugins", "end_Includes_plugins", "INC_BLOCK");
    ExpectBlockInRegion(out, "begin_Tokens_plugins", "end_Tokens_plugins", "TOK_BLOCK");
    ExpectBlockInRegion(out, "begin_TypeObj_plugins", "end_TypeObj_plugins", "TYPE_BLOCK");
    ExpectBlockInRegion(out, "begin_Expression_plugins", "end_Expression_plugins", "EXPR_BLOCK");
    ExpectBlockInRegion(out, "begin_ExpressionProdution_plugins", "end_ExpressionProdution_plugins", "EXPRPROD_BLOCK");
    ExpectBlockInRegion(out, "begin_Assignment_plugins", "end_Assignment_plugins", "ASSIGN_BLOCK");
    ExpectBlockInRegion(out, "begin_FunctionProdution_plugins", "end_FunctionProdution_plugins", "FUNC_BLOCK");
}

TEST(SupportParserManagerClassTest, InjectBisonChangesPreservesExistingHardcodedRules) {
    ParserManager manager;

    ParserChangesInformation changes;
    changes.setFunctionProdutions("    | fFAKE \"(\" QUEUE \")\" { ... }");

    const std::string out = manager.injectBisonChanges(kBisonBase, &changes);

    const std::string::size_type existing = out.find("EXISTING_QUEUE_RULE");
    const std::string::size_type injected = out.find("fFAKE");
    const std::string::size_type endMarker = out.find("end_FunctionProdution_plugins");

    ASSERT_NE(existing, std::string::npos);
    ASSERT_NE(injected, std::string::npos);
    ASSERT_NE(endMarker, std::string::npos);
    EXPECT_LT(existing, injected);
    EXPECT_LT(injected, endMarker);
}

TEST(SupportParserManagerClassTest, InjectFlexChangesPlacesLexicalBlocksInCorrectRegions) {
    ParserManager manager;

    ParserChangesInformation changes;
    changes.setIncludes("FLEX_INC_BLOCK");
    changes.setLexicalRules("LEX_RULE_BLOCK");
    changes.setLexicalLiterals("LEX_LITERAL_BLOCK");

    const std::string out = manager.injectFlexChanges(kFlexBase, &changes);

    ExpectBlockInRegion(out, "begin_Includes_plugins", "end_Includes_plugins", "FLEX_INC_BLOCK");
    ExpectBlockInRegion(out, "begin_Lexical_plugins", "end_Lexical_plugins", "LEX_RULE_BLOCK");
    ExpectBlockInRegion(out, "begin_LexicalLiterals_plugins", "end_LexicalLiterals_plugins", "LEX_LITERAL_BLOCK");
}

TEST(SupportParserManagerClassTest, InjectFlexChangesDoesNotConfuseLexicalAndLexicalLiterals) {
    ParserManager manager;

    ParserChangesInformation changes;
    changes.setLexicalRules("ONLY_LEXICAL_RULE");

    const std::string out = manager.injectFlexChanges(kFlexBase, &changes);

    const std::string::size_type endLexical = out.find("end_Lexical_plugins");
    const std::string::size_type beginLiterals = out.find("begin_LexicalLiterals_plugins");
    const std::string::size_type pos = out.find("ONLY_LEXICAL_RULE");

    ASSERT_NE(pos, std::string::npos);
    EXPECT_LT(pos, endLexical);
    EXPECT_LT(pos, beginLiterals);
}

TEST(SupportParserManagerClassTest, InjectChangesWithNullOrEmptyLeavesContentUnchanged) {
    ParserManager manager;

    EXPECT_EQ(manager.injectBisonChanges(kBisonBase, nullptr), kBisonBase);
    EXPECT_EQ(manager.injectFlexChanges(kFlexBase, nullptr), kFlexBase);

    ParserChangesInformation emptyChanges;
    EXPECT_EQ(manager.injectBisonChanges(kBisonBase, &emptyChanges), kBisonBase);
    EXPECT_EQ(manager.injectFlexChanges(kFlexBase, &emptyChanges), kFlexBase);
}

TEST(SupportParserManagerClassTest, InjectBisonChangesIgnoresMissingMarkers) {
    ParserManager manager;

    ParserChangesInformation changes;
    changes.setTokens("TOK_BLOCK");

    const std::string contentWithoutMarkers = "no markers here\n";
    EXPECT_EQ(manager.injectBisonChanges(contentWithoutMarkers, &changes), contentWithoutMarkers);
}

namespace {

class QueuedCommandExecutor : public SystemCommandExecutor_if {
public:
    std::vector<std::string> commands;
    std::vector<SystemCommandResult> results;
    std::size_t index = 0;

    SystemCommandResult run(const std::string& command) override {
        commands.push_back(command);
        if (index < results.size()) {
            return results[index++];
        }
        SystemCommandResult fallback;
        fallback.started = true;
        fallback.exitCode = 0;
        return fallback;
    }
};

SystemCommandResult CommandOk(const std::string& output = "") {
    SystemCommandResult r;
    r.started = true;
    r.exitCode = 0;
    r.output = output;
    return r;
}

SystemCommandResult CommandFail(const std::string& output) {
    SystemCommandResult r;
    r.started = true;
    r.exitCode = 1;
    r.output = output;
    return r;
}

std::filesystem::path MakeUniqueTempDir() {
    static std::atomic<unsigned> counter{0};
    const std::filesystem::path dir = std::filesystem::temp_directory_path() /
        ("genesys_parsergen_" + std::to_string(counter.fetch_add(1)) + "_" + std::to_string(::getpid()));
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    return dir;
}

std::string ReadWholeFile(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

ParserManager::ParserGenerationConfig MakeConfigWithBaseFiles(const std::filesystem::path& dir) {
    const std::filesystem::path basePath = dir / "base.yy";
    const std::filesystem::path baseFlexPath = dir / "base.ll";
    std::ofstream(basePath, std::ios::binary) << kBisonBase;
    std::ofstream(baseFlexPath, std::ios::binary) << kFlexBase;

    ParserManager::ParserGenerationConfig config;
    config.baseBisonFile = basePath.string();
    config.baseFlexFile = baseFlexPath.string();
    config.workingDir = (dir / "gen").string();
    return config;
}

} // namespace

TEST(SupportParserManagerClassTest, GenerateNewParserSucceedsWhenAllToolchainStepsSucceed) {
    const std::filesystem::path dir = MakeUniqueTempDir();
    ParserManager manager;
    ParserManager::ParserGenerationConfig config = MakeConfigWithBaseFiles(dir);

    ParserChangesInformation changes;
    changes.setFunctionProdutions("    | fFAKE \"(\" QUEUE \")\" { ... }");
    changes.setLexicalRules("[fF][aA][kK][eE] {return make_fFAKE();}");

    QueuedCommandExecutor executor;
    executor.results = {CommandOk("bison ok"), CommandOk("flex ok"), CommandOk("compile ok")};

    const ParserManager::GenerateNewParserResult result = manager.generateNewParser(&changes, executor, config);

    EXPECT_TRUE(result.result);
    ASSERT_EQ(executor.commands.size(), 3u);
    EXPECT_NE(executor.commands[0].find("bison"), std::string::npos);
    EXPECT_NE(executor.commands[1].find("flex"), std::string::npos);
    EXPECT_NE(executor.commands[2].find("g++"), std::string::npos);

    EXPECT_FALSE(result.newParser.bisonFilename.empty());
    EXPECT_FALSE(result.newParser.flexFilename.empty());
    EXPECT_FALSE(result.newParser.compiledParserFilename.empty());

    const std::string generatedBison = ReadWholeFile(result.newParser.bisonFilename);
    const std::string generatedFlex = ReadWholeFile(result.newParser.flexFilename);
    EXPECT_NE(generatedBison.find("fFAKE"), std::string::npos);
    EXPECT_NE(generatedFlex.find("make_fFAKE"), std::string::npos);

    std::filesystem::remove_all(dir);
}

TEST(SupportParserManagerClassTest, GenerateNewParserStopsAndReportsWhenBisonFails) {
    const std::filesystem::path dir = MakeUniqueTempDir();
    ParserManager manager;
    ParserManager::ParserGenerationConfig config = MakeConfigWithBaseFiles(dir);

    ParserChangesInformation changes;

    QueuedCommandExecutor executor;
    executor.results = {CommandFail("syntax error in grammar")};

    const ParserManager::GenerateNewParserResult result = manager.generateNewParser(&changes, executor, config);

    EXPECT_FALSE(result.result);
    EXPECT_EQ(executor.commands.size(), 1u);
    EXPECT_NE(result.bisonMessages.find("syntax error in grammar"), std::string::npos);
    EXPECT_TRUE(result.newParser.compiledParserFilename.empty());

    std::filesystem::remove_all(dir);
}

TEST(SupportParserManagerClassTest, GenerateNewParserStopsAndReportsWhenFlexFails) {
    const std::filesystem::path dir = MakeUniqueTempDir();
    ParserManager manager;
    ParserManager::ParserGenerationConfig config = MakeConfigWithBaseFiles(dir);

    ParserChangesInformation changes;

    QueuedCommandExecutor executor;
    executor.results = {CommandOk("bison ok"), CommandFail("bad lexical rule")};

    const ParserManager::GenerateNewParserResult result = manager.generateNewParser(&changes, executor, config);

    EXPECT_FALSE(result.result);
    EXPECT_EQ(executor.commands.size(), 2u);
    EXPECT_NE(result.lexMessages.find("bad lexical rule"), std::string::npos);
    EXPECT_TRUE(result.newParser.compiledParserFilename.empty());

    std::filesystem::remove_all(dir);
}

TEST(SupportParserManagerClassTest, GenerateNewParserStopsAndReportsWhenCompilationFails) {
    const std::filesystem::path dir = MakeUniqueTempDir();
    ParserManager manager;
    ParserManager::ParserGenerationConfig config = MakeConfigWithBaseFiles(dir);

    ParserChangesInformation changes;

    QueuedCommandExecutor executor;
    executor.results = {CommandOk("bison ok"), CommandOk("flex ok"), CommandFail("undefined reference")};

    const ParserManager::GenerateNewParserResult result = manager.generateNewParser(&changes, executor, config);

    EXPECT_FALSE(result.result);
    EXPECT_EQ(executor.commands.size(), 3u);
    EXPECT_NE(result.compilationMessages.find("undefined reference"), std::string::npos);
    EXPECT_TRUE(result.newParser.compiledParserFilename.empty());

    std::filesystem::remove_all(dir);
}

TEST(SupportParserManagerClassTest, GenerateNewParserFailsWhenBaseFileMissing) {
    const std::filesystem::path dir = MakeUniqueTempDir();
    ParserManager manager;

    ParserManager::ParserGenerationConfig config;
    config.baseBisonFile = (dir / "does_not_exist.yy").string();
    config.baseFlexFile = (dir / "does_not_exist.ll").string();
    config.workingDir = (dir / "gen").string();

    ParserChangesInformation changes;
    QueuedCommandExecutor executor;

    const ParserManager::GenerateNewParserResult result = manager.generateNewParser(&changes, executor, config);

    EXPECT_FALSE(result.result);
    EXPECT_EQ(executor.commands.size(), 0u);
    EXPECT_NE(result.bisonMessages.find("Could not read base bison file"), std::string::npos);

    std::filesystem::remove_all(dir);
}
