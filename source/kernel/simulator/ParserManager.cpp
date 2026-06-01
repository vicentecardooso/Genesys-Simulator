/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   ParserManager.cpp
 * Author: rlcancian
 * 
 * Created on 11 de Setembro de 2019, 20:34
 */

#include "ParserManager.h"

#include "SystemDependencyResolver.h"

#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

//using namespace GenesysKernel;

ParserManager::ParserManager() {
}

std::string ParserManager::_mergeFragments(const std::list<std::string>& fragments) {
	std::string merged;
	std::set<std::string> seen;
	for (const std::string& fragment : fragments) {
		if (fragment.empty()) {
			continue;
		}
		if (!seen.insert(fragment).second) {
			continue;
		}
		if (!merged.empty()) {
			merged += "\n";
		}
		merged += fragment;
	}
	return merged;
}

ParserChangesInformation* ParserManager::aggregateChanges(const std::list<ParserChangesInformation*>& changesList) {
	std::list<std::string> includes;
	std::list<std::string> tokens;
	std::list<std::string> typeObjs;
	std::list<std::string> expressions;
	std::list<std::string> expressionProductions;
	std::list<std::string> assignments;
	std::list<std::string> functionProdutions;
	std::list<std::string> lexicalRules;
	std::list<std::string> lexicalLiterals;

	for (ParserChangesInformation* changes : changesList) {
		if (changes == nullptr) {
			continue;
		}
		includes.push_back(changes->getincludes());
		tokens.push_back(changes->gettokens());
		typeObjs.push_back(changes->gettypeObjs());
		expressions.push_back(changes->getexpressions());
		expressionProductions.push_back(changes->getexpressionProductions());
		assignments.push_back(changes->getassignments());
		functionProdutions.push_back(changes->getfunctionProdutions());
		lexicalRules.push_back(changes->getlexicalRules());
		lexicalLiterals.push_back(changes->getlexicalLiterals());
	}

	ParserChangesInformation* aggregated = new ParserChangesInformation();
	aggregated->setIncludes(_mergeFragments(includes));
	aggregated->setTokens(_mergeFragments(tokens));
	aggregated->setTypeObjs(_mergeFragments(typeObjs));
	aggregated->setExpressions(_mergeFragments(expressions));
	aggregated->setExpressionProductions(_mergeFragments(expressionProductions));
	aggregated->setAssignments(_mergeFragments(assignments));
	aggregated->setFunctionProdutions(_mergeFragments(functionProdutions));
	aggregated->setLexicalRules(_mergeFragments(lexicalRules));
	aggregated->setLexicalLiterals(_mergeFragments(lexicalLiterals));
	return aggregated;
}

std::string ParserManager::_injectBeforeMarker(const std::string& content, const std::string& endMarkerToken, const std::string& block) {
	if (block.empty()) {
		return content;
	}
	std::string::size_type markerPos = content.find(endMarkerToken);
	if (markerPos == std::string::npos) {
		return content;
	}
	std::string::size_type lineStart = content.rfind('\n', markerPos);
	if (lineStart == std::string::npos) {
		lineStart = 0;
	} else {
		lineStart += 1;
	}
	std::string result = content;
	result.insert(lineStart, block + "\n");
	return result;
}

std::string ParserManager::injectBisonChanges(const std::string& baseBisonContent, ParserChangesInformation* changes) {
	if (changes == nullptr) {
		return baseBisonContent;
	}
	std::string content = baseBisonContent;
	content = _injectBeforeMarker(content, "end_Includes_plugins", changes->getincludes());
	content = _injectBeforeMarker(content, "end_Tokens_plugins", changes->gettokens());
	content = _injectBeforeMarker(content, "end_TypeObj_plugins", changes->gettypeObjs());
	content = _injectBeforeMarker(content, "end_Expression_plugins", changes->getexpressions());
	content = _injectBeforeMarker(content, "end_ExpressionProdution_plugins", changes->getexpressionProductions());
	content = _injectBeforeMarker(content, "end_Assignment_plugins", changes->getassignments());
	content = _injectBeforeMarker(content, "end_FunctionProdution_plugins", changes->getfunctionProdutions());
	return content;
}

std::string ParserManager::injectFlexChanges(const std::string& baseFlexContent, ParserChangesInformation* changes) {
	if (changes == nullptr) {
		return baseFlexContent;
	}
	std::string content = baseFlexContent;
	content = _injectBeforeMarker(content, "end_Includes_plugins", changes->getincludes());
	content = _injectBeforeMarker(content, "end_Lexical_plugins", changes->getlexicalRules());
	content = _injectBeforeMarker(content, "end_LexicalLiterals_plugins", changes->getlexicalLiterals());
	return content;
}

bool ParserManager::_readFile(const std::string& path, std::string& content) {
	std::ifstream input(path, std::ios::binary);
	if (!input.is_open()) {
		return false;
	}
	std::ostringstream buffer;
	buffer << input.rdbuf();
	content = buffer.str();
	return true;
}

bool ParserManager::_writeFile(const std::string& path, const std::string& content) {
	std::ofstream output(path, std::ios::binary | std::ios::trunc);
	if (!output.is_open()) {
		return false;
	}
	output << content;
	return output.good();
}

std::string ParserManager::_joinPath(const std::string& dir, const std::string& file) {
	if (dir.empty()) {
		return file;
	}
	if (dir.back() == '/' || dir.back() == '\\') {
		return dir + file;
	}
	return dir + "/" + file;
}

ParserManager::GenerateNewParserResult ParserManager::generateNewParser(ParserChangesInformation* changes) {
	SystemShellCommandExecutor executor;
	ParserGenerationConfig config;
	return generateNewParser(changes, executor, config);
}

ParserManager::GenerateNewParserResult ParserManager::generateNewParser(ParserChangesInformation* changes, SystemCommandExecutor_if& executor, const ParserGenerationConfig& config) {
	GenerateNewParserResult result;

	std::string baseBison;
	if (!_readFile(config.baseBisonFile, baseBison)) {
		result.bisonMessages = "Could not read base bison file: " + config.baseBisonFile;
		return result;
	}
	std::string baseFlex;
	if (!_readFile(config.baseFlexFile, baseFlex)) {
		result.lexMessages = "Could not read base flex file: " + config.baseFlexFile;
		return result;
	}

	const std::string newBison = injectBisonChanges(baseBison, changes);
	const std::string newFlex = injectFlexChanges(baseFlex, changes);

	std::error_code ec;
	std::filesystem::create_directories(config.workingDir, ec);
	if (ec) {
		result.compilationMessages = "Could not create working directory: " + config.workingDir + " (" + ec.message() + ")";
		return result;
	}

	const std::string bisonPath = _joinPath(config.workingDir, config.generatedBisonFile);
	const std::string flexPath = _joinPath(config.workingDir, config.generatedFlexFile);
	if (!_writeFile(bisonPath, newBison)) {
		result.bisonMessages = "Could not write generated bison file: " + bisonPath;
		return result;
	}
	if (!_writeFile(flexPath, newFlex)) {
		result.lexMessages = "Could not write generated flex file: " + flexPath;
		return result;
	}
	result.newParser.bisonFilename = bisonPath;
	result.newParser.flexFilename = flexPath;

	const std::string parserSource = _joinPath(config.workingDir, config.parserSourceOutput);
	const std::string parserHeader = _joinPath(config.workingDir, config.parserHeaderOutput);
	const std::string bisonCommand = config.bisonCommand + " " + config.bisonOptions
		+ " --defines=" + parserHeader + " -o " + parserSource + " " + bisonPath;
	const SystemCommandResult bisonRun = executor.run(bisonCommand);
	result.bisonMessages = bisonCommand + "\n" + bisonRun.output + bisonRun.errorMessage;
	if (!bisonRun.succeeded()) {
		return result;
	}

	const std::string scannerSource = _joinPath(config.workingDir, config.scannerSourceOutput);
	const std::string flexCommand = config.flexCommand + " -o " + scannerSource + " " + flexPath;
	const SystemCommandResult flexRun = executor.run(flexCommand);
	result.lexMessages = flexCommand + "\n" + flexRun.output + flexRun.errorMessage;
	if (!flexRun.succeeded()) {
		return result;
	}

	const std::string compiledPath = _joinPath(config.workingDir, config.compiledParserFile);
	std::string includeFlags;
	for (const std::string& includeDir : config.includeDirs) {
		includeFlags += " -I" + includeDir;
	}
	const std::string compileCommand = config.compilerCommand + " " + config.compilerFlags + includeFlags
		+ " " + parserSource + " " + scannerSource + " -o " + compiledPath;
	const SystemCommandResult compileRun = executor.run(compileCommand);
	result.compilationMessages = compileCommand + "\n" + compileRun.output + compileRun.errorMessage;
	if (!compileRun.succeeded()) {
		return result;
	}
	result.newParser.compiledParserFilename = compiledPath;

	result.result = true;
	return result;
}


