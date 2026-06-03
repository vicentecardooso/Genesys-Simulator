#include <gtest/gtest.h>
#include <fstream>
#include <sstream>

#include "kernel/simulator/Simulator.h"
#include "kernel/simulator/model/Model.h"
#include "kernel/simulator/ParserManager.h"
#include "plugins/data/DiscreteProcessing/Queue.h"
#include "plugins/data/DiscreteProcessing/Resource.h"
#include "plugins/data/Logic/Set.h"
#include "plugins/data/Logic/Variable.h"
#include "plugins/data/Logic/Formula.h"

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

TEST(SupportParserManagerClassTest, GenerateNewParserForEmptyModel) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    // Essential plugins required for base parser grammar
    new Variable(model, "TestVariable");
    new Formula(model, "TestFormula");

    ParserManager* pm = model->getParserManager();
    ASSERT_NE(pm, nullptr);

    ParserManager::GenerateNewParserResult result = pm->generateNewParser();

    EXPECT_TRUE(result.result) << "Bison: " << result.bisonMessages
                               << " Flex: " << result.lexMessages
                               << " Compile: " << result.compilationMessages;
    EXPECT_FALSE(result.newParser.bisonFilename.empty());
    EXPECT_FALSE(result.newParser.flexFilename.empty());
    EXPECT_FALSE(result.newParser.compiledParserFilename.empty());
}

TEST(SupportParserManagerClassTest, GeneratedBisonFileContainsQueuePluginTokens) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    // Essential base plugins required for parser compilation
    new Variable(model, "TestVariable");
    new Formula(model, "TestFormula");

    // Insert Queue plugin so its parser changes are collected
    Queue* queue = new Queue(model, "TestQueue");
    ASSERT_NE(queue, nullptr);

    ParserManager* pm = model->getParserManager();
    ASSERT_NE(pm, nullptr);

    ParserManager::GenerateNewParserResult result = pm->generateNewParser();
    ASSERT_TRUE(result.result) << "Compilation failed: " << result.compilationMessages;

    // Read the generated bison file and verify Queue tokens are present
    std::ifstream bisonFile(result.newParser.bisonFilename);
    ASSERT_TRUE(bisonFile.is_open());
    std::stringstream ss;
    ss << bisonFile.rdbuf();
    std::string content = ss.str();

    EXPECT_NE(content.find("%token <obj_t> QUEUE"), std::string::npos);
    EXPECT_NE(content.find("%token <obj_t> fNQ"), std::string::npos);
    EXPECT_NE(content.find("%token <obj_t> fFIRSTINQ"), std::string::npos);
}

TEST(SupportParserManagerClassTest, GeneratedBisonFileContainsResourcePluginTokens) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    new Variable(model, "TestVariable");
    new Formula(model, "TestFormula");

    Resource* resource = new Resource(model, "TestResource");
    ASSERT_NE(resource, nullptr);

    ParserManager* pm = model->getParserManager();
    ASSERT_NE(pm, nullptr);

    ParserManager::GenerateNewParserResult result = pm->generateNewParser();
    ASSERT_TRUE(result.result) << "Compilation failed: " << result.compilationMessages;

    std::ifstream bisonFile(result.newParser.bisonFilename);
    ASSERT_TRUE(bisonFile.is_open());
    std::stringstream ss;
    ss << bisonFile.rdbuf();
    std::string content = ss.str();

    EXPECT_NE(content.find("%token <obj_t> RESOURCE"), std::string::npos);
    EXPECT_NE(content.find("%token <obj_t> fNR"), std::string::npos);
    EXPECT_NE(content.find("%token <obj_t> fMR"), std::string::npos);
}

TEST(SupportParserManagerClassTest, ConnectNewParserLoadsDynamicLibrary) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    new Variable(model, "TestVariable");
    new Formula(model, "TestFormula");

    Queue* queue = new Queue(model, "TestQueue");
    ASSERT_NE(queue, nullptr);

    ParserManager* pm = model->getParserManager();
    ASSERT_NE(pm, nullptr);

    ParserManager::GenerateNewParserResult result = pm->generateNewParser();
    ASSERT_TRUE(result.result) << "Generation failed: " << result.compilationMessages;

    bool connected = pm->connectNewParser(result.newParser);
    EXPECT_TRUE(connected);

    // The model should now have a parser loaded from the dynamic library
    EXPECT_NE(model->getParser(), nullptr);
}

TEST(SupportParserManagerClassTest, ConnectNewParserFailsForInvalidPath) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ParserManager* pm = model->getParserManager();
    ASSERT_NE(pm, nullptr);

    ParserManager::NewParser badParser;
    badParser.compiledParserFilename = "/nonexistent/path/parser.so";
    bool connected = pm->connectNewParser(badParser);
    EXPECT_FALSE(connected);
}
