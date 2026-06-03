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
#include "model/Model.h"
#include "ParserDefaultImpl2.h"
#include "model/ModelDataManager.h"
#include "kernel/util/Util.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>
#include <array>
#include <memory>
#include <stdexcept>
#include <dlfcn.h>
#include <filesystem>

namespace {

std::string execCommand(const char* cmd) {
	std::array<char, 128> buffer;
	std::string result;
	std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);
	if (!pipe) {
		return "popen() failed!";
	}
	while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
		result += buffer.data();
	}
	return result;
}

bool replaceBetweenMarkers(std::string& content, const std::string& beginMarker, const std::string& endMarker, const std::string& newBlock) {
	size_t beginPos = content.find(beginMarker);
	if (beginPos == std::string::npos) {
		return false;
	}
	size_t endPos = content.find(endMarker, beginPos);
	if (endPos == std::string::npos) {
		return false;
	}
	endPos += endMarker.length();
	content.replace(beginPos, endPos - beginPos, beginMarker + "\n\n" + newBlock + "\n" + endMarker);
	return true;
}

} // anonymous namespace

ParserManager::ParserManager(Model* model) : _model(model) {
}

std::list<ParserChangesInformation*> ParserManager::_collectParserChanges() {
	std::list<ParserChangesInformation*> changes;
	if (_model == nullptr || _model->getDataManager() == nullptr) {
		return changes;
	}
	std::list<std::string> classnames = _model->getDataManager()->getDataDefinitionClassnames();
	for (const std::string& classname : classnames) {
		List<ModelDataDefinition*>* list = _model->getDataManager()->getDataDefinitionList(classname);
		if (list == nullptr) continue;
		for (ModelDataDefinition* data : *list->list()) {
			if (data == nullptr) continue;
			ParserChangesInformation* info = data->_getParserChangesInformation();
			if (info != nullptr) {
				changes.push_back(info);
			}
		}
	}
	return changes;
}

std::string ParserManager::_readFile(const std::string& path) {
	std::ifstream file(path);
	if (!file.is_open()) {
		return "";
	}
	std::stringstream ss;
	ss << file.rdbuf();
	return ss.str();
}

bool ParserManager::_writeFile(const std::string& path, const std::string& content) {
	std::ofstream file(path);
	if (!file.is_open()) {
		return false;
	}
	file << content;
	return file.good();
}

bool ParserManager::_injectChangesIntoFile(const std::string& sourcePath, const std::string& outputPath,
                                            const std::list<ParserChangesInformation*>& changes) {
	std::string content = _readFile(sourcePath);
	if (content.empty()) {
		return false;
	}

	// Aggregate changes per field
	std::string includesBlock, tokensBlock, typeObjsBlock, expressionsBlock,
	            expressionProductionsBlock, assignmentsBlock, functionProdutionsBlock;
	for (ParserChangesInformation* info : changes) {
		if (info == nullptr) continue;
		if (!info->getincludes().empty()) {
			includesBlock += info->getincludes() + "\n";
		}
		if (!info->gettokens().empty()) {
			tokensBlock += info->gettokens() + "\n";
		}
		if (!info->gettypeObjs().empty()) {
			typeObjsBlock += info->gettypeObjs() + "\n";
		}
		if (!info->getexpressions().empty()) {
			expressionsBlock += info->getexpressions() + "\n";
		}
		if (!info->getexpressionProductions().empty()) {
			expressionProductionsBlock += info->getexpressionProductions() + "\n";
		}
		if (!info->getassignments().empty()) {
			assignmentsBlock += info->getassignments() + "\n";
		}
		if (!info->getfunctionProdutions().empty()) {
			functionProdutionsBlock += info->getfunctionProdutions() + "\n";
		}
	}
	// Replace in bison grammar markers
	replaceBetweenMarkers(content, "/****begin_Includes_plugins****/", "/****end_Includes_plugins****/", includesBlock);
	replaceBetweenMarkers(content, "/****begin_Tokens_plugins****/", "/****end_Tokens_plugins****/", tokensBlock);
	replaceBetweenMarkers(content, "/****begin_TypeObj_plugins****/", "/****end_TypeObj_plugins****/", typeObjsBlock);
	replaceBetweenMarkers(content, "/****begin_Expression_plugins****/", "/****end_Expression_plugins****/", expressionsBlock);
	replaceBetweenMarkers(content, "/****begin_ExpressionProdution_plugins****/", "/****end_ExpressionProdution_plugins****/", expressionProductionsBlock);
	replaceBetweenMarkers(content, "/****begin_Assignment_plugins****/", "/****end_Assignment_plugins****/", assignmentsBlock);
	replaceBetweenMarkers(content, "/****begin_FunctionProdution_plugins****/", "/****end_FunctionProdution_plugins****/", functionProdutionsBlock);

	return _writeFile(outputPath, content);
}

bool ParserManager::_injectFlexChangesIntoFile(const std::string& sourcePath, const std::string& outputPath,
                                                const std::list<ParserChangesInformation*>& changes) {
	std::string content = _readFile(sourcePath);
	if (content.empty()) {
		return false;
	}

	std::string includesBlock, lexicalBlock, lexicalLiteralsBlock;
	for (ParserChangesInformation* info : changes) {
		if (info == nullptr) continue;
		if (!info->getincludes().empty()) {
			includesBlock += info->getincludes() + "\n";
		}
		if (!info->getlexical().empty()) {
			lexicalBlock += info->getlexical() + "\n";
		}
		if (!info->getlexicalLiterals().empty()) {
			lexicalLiteralsBlock += info->getlexicalLiterals() + "\n";
		}
	}
	replaceBetweenMarkers(content, "%{/****begin_Lexical_plugins****/%}", "%{/****end_Lexical_plugins****/%}", lexicalBlock);
	replaceBetweenMarkers(content, "/****begin_LexicalLiterals_plugins****/", "/****end_LexicalLiterals_plugins****/", lexicalLiteralsBlock);
	replaceBetweenMarkers(content, "/**begin_Includes_plugins**/", "/**end_Includes_plugins**/", includesBlock);

	return _writeFile(outputPath, content);
}

bool ParserManager::_invokeBison(const std::string& inputFile, const std::string& outputFile, std::string& messages) {
	std::string headerFile = std::filesystem::path(outputFile).parent_path().string() + "/GenesysParser.h";
	std::string cmd = "bison --defines=" + headerFile + " -o " + outputFile + " " + inputFile + " 2>&1";
	messages = execCommand(cmd.c_str());
	return std::filesystem::exists(outputFile);
}

bool ParserManager::_invokeFlex(const std::string& inputFile, const std::string& outputFile, std::string& messages) {
	std::string cmd = "flex -o " + outputFile + " " + inputFile + " 2>&1";
	messages = execCommand(cmd.c_str());
	return std::filesystem::exists(outputFile);
}

bool ParserManager::_compileParserSharedLibrary(const std::string& bisonCpp, const std::string& flexCpp,
                                                 const std::string& outputSo, std::string& messages) {
	std::string genesysDir = ".genesys_parser_build";
	std::filesystem::create_directories(genesysDir);

	// Copy driver header to build dir so it picks up the generated GenesysParser.h
	std::filesystem::copy(
		std::string(CMAKE_SOURCE_DIR) + "/source/parser/Genesys++-driver.h",
		genesysDir + "/Genesys++-driver.h",
		std::filesystem::copy_options::overwrite_existing
	);
	std::filesystem::copy(
		std::string(CMAKE_SOURCE_DIR) + "/source/parser/Genesys++-driver.cpp",
		genesysDir + "/Genesys++-driver.cpp",
		std::filesystem::copy_options::overwrite_existing
	);

	std::string cmd = "g++ -shared -fPIC -std=c++23 ";
	cmd += " -I" + genesysDir;
	cmd += " -I" + std::string(CMAKE_SOURCE_DIR) + "/source";
	cmd += " -I" + std::string(CMAKE_SOURCE_DIR) + "/source/parser";
	cmd += " " + bisonCpp + " " + flexCpp;
	cmd += " " + genesysDir + "/Genesys++-driver.cpp";
	cmd += " " + std::string(CMAKE_SOURCE_DIR) + "/source/parser/ParserFactory.cpp";
	cmd += " -o " + outputSo;
	cmd += " 2>&1";
	messages = execCommand(cmd.c_str());
	return std::filesystem::exists(outputSo);
}

ParserManager::GenerateNewParserResult ParserManager::generateNewParser() {
	GenerateNewParserResult result;
	result.result = false;

	if (_model == nullptr) {
		result.compilationMessages = "Model is null. Cannot generate parser without a model.";
		return result;
	}

	std::list<ParserChangesInformation*> changes = _collectParserChanges();

	std::string baseDir = std::string(CMAKE_SOURCE_DIR) + "/source/parser/parserBisonFlex";
	std::string workDir = ".genesys_parser_build";
	std::filesystem::create_directories(workDir);

	std::string bisonInput = baseDir + "/bisonparser.yy";
	std::string flexInput  = baseDir + "/lexerparser.ll";
	std::string bisonOutput = workDir + "/bisonparser_injected.yy";
	std::string flexOutput  = workDir + "/lexerparser_injected.ll";

	if (!_injectChangesIntoFile(bisonInput, bisonOutput, changes)) {
		result.bisonMessages = "Failed to inject changes into bison file.";
		for (ParserChangesInformation* info : changes) delete info;
		return result;
	}
	if (!_injectFlexChangesIntoFile(flexInput, flexOutput, changes)) {
		result.lexMessages = "Failed to inject changes into flex file.";
		for (ParserChangesInformation* info : changes) delete info;
		return result;
	}

	std::string bisonCpp = workDir + "/GenesysParser.cpp";
	std::string bisonH   = workDir + "/GenesysParser.h";
	std::string flexCpp  = workDir + "/Genesys++-scanner.cpp";

	if (!_invokeBison(bisonOutput, bisonCpp, result.bisonMessages)) {
		result.compilationMessages = "Bison generation failed.";
		for (ParserChangesInformation* info : changes) delete info;
		return result;
	}
	if (!_invokeFlex(flexOutput, flexCpp, result.lexMessages)) {
		result.compilationMessages = "Flex generation failed.";
		for (ParserChangesInformation* info : changes) delete info;
		return result;
	}

	std::string outputSo = workDir + "/genesys_parser_dynamic.so";
	if (!_compileParserSharedLibrary(bisonCpp, flexCpp, outputSo, result.compilationMessages)) {
		for (ParserChangesInformation* info : changes) delete info;
		return result;
	}

	result.newParser.bisonFilename = bisonOutput;
	result.newParser.flexFilename = flexOutput;
	result.newParser.compiledParserFilename = outputSo;
	result.result = true;

	// Clean up collected parser change objects
	for (ParserChangesInformation* info : changes) {
		delete info;
	}
	return result;
}

bool ParserManager::connectNewParser(ParserManager::NewParser newParser) {
	if (_model == nullptr) {
		return false;
	}
	if (newParser.compiledParserFilename.empty()) {
		return false;
	}

	// Load the new parser shared library
	void* handle = dlopen(newParser.compiledParserFilename.c_str(), RTLD_NOW | RTLD_LOCAL);
	if (handle == nullptr) {
		std::cerr << "Failed to load parser shared library: " << dlerror() << std::endl;
		return false;
	}

	// Resolve factory symbol
	dlerror(); // clear previous errors
	Parser_if* (*createFunc)(Model*, Sampler_if*, bool) =
		reinterpret_cast<Parser_if* (*)(Model*, Sampler_if*, bool)>(dlsym(handle, "createGenesysParser"));
	const char* dlsymError = dlerror();
	if (dlsymError != nullptr || createFunc == nullptr) {
		std::cerr << "Failed to resolve createGenesysParser: " << (dlsymError ? dlsymError : "symbol not found") << std::endl;
		dlclose(handle);
		return false;
	}

	// Preserve sampler from current parser by releasing ownership
	Sampler_if* currentSampler = nullptr;
	if (_model->getParser() != nullptr) {
		ParserDefaultImpl2* oldImpl = dynamic_cast<ParserDefaultImpl2*>(_model->getParser());
		if (oldImpl != nullptr) {
			currentSampler = oldImpl->releaseSampler();
		} else {
			currentSampler = _model->getParser()->getSampler();
		}
	}
	bool throws = false;

	// Create new parser instance
	Parser_if* newParserInstance = createFunc(_model, currentSampler, throws);
	if (newParserInstance == nullptr) {
		dlclose(handle);
		return false;
	}

	// Swap parsers safely
	_model->setParser(newParserInstance);

	// Close previous handle if any
	if (_currentParserHandle != nullptr) {
		dlclose(_currentParserHandle);
	}
	_currentParserHandle = handle;
	return true;
}
