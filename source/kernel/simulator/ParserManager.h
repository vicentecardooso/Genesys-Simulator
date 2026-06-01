/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   ParserManager.h
 * Author: rlcancian
 *
 * Created on 11 de Setembro de 2019, 20:34
 */

#ifndef PARSERMANAGER_H
#define PARSERMANAGER_H

#include "ParserChangesInformation.h"

#include <list>
#include <string>

class SystemCommandExecutor_if;

//namespace GenesysKernel {

class ParserManager {
public:

	/**
	 * @brief Paths associated with a generated parser artifact set.
	 */
	struct NewParser {
		std::string bisonFilename;
		std::string flexFilename;
		std::string compiledParserFilename;
	};

	/**
	 * @brief Result bundle for parser generation requests.
	 */
	struct GenerateNewParserResult {
		bool result = false;
		std::string bisonMessages;
		std::string lexMessages;
		std::string compilationMessages;
		NewParser newParser;
	};

	/**
	 * @brief Toolchain paths and options used to regenerate and compile the parser.
	 */
	struct ParserGenerationConfig {
		std::string baseBisonFile = "source/parser/parserBisonFlex/bisonparser.yy";
		std::string baseFlexFile = "source/parser/parserBisonFlex/lexerparser.ll";
		std::string workingDir = ".genesys_parser_gen";
		std::string generatedBisonFile = "bisonparser.generated.yy";
		std::string generatedFlexFile = "lexerparser.generated.ll";
		std::string parserSourceOutput = "GenesysParser.generated.cpp";
		std::string parserHeaderOutput = "GenesysParser.generated.h";
		std::string scannerSourceOutput = "Genesys++-scanner.generated.cpp";
		std::string compiledParserFile = "libgenesys_parser_dynamic.so";
		std::string bisonCommand = "bison";
		std::string flexCommand = "flex";
		std::string compilerCommand = "g++";
		std::string bisonOptions = "--locations --feature=caret";
		std::string compilerFlags = "-std=c++23 -shared -fPIC";
		std::list<std::string> includeDirs = {"source"};
	};
public:
	ParserManager();
	virtual ~ParserManager() = default;
public:
	/*!
	 * \brief aggregateChanges
	 * \param changesList
	 * \return
	 */
	ParserChangesInformation* aggregateChanges(const std::list<ParserChangesInformation*>& changesList);
	/*!
	 * \brief injectBisonChanges
	 * \param baseBisonContent
	 * \param changes
	 * \return
	 */
	std::string injectBisonChanges(const std::string& baseBisonContent, ParserChangesInformation* changes);
	/*!
	 * \brief injectFlexChanges
	 * \param baseFlexContent
	 * \param changes
	 * \return
	 */
	std::string injectFlexChanges(const std::string& baseFlexContent, ParserChangesInformation* changes);
	/*!
	 * \brief generateNewParser
	 * \param changes
	 * \return
	 */
	// @ToDo: (importante): Implement parser generation workflow and define the expected filesystem/toolchain contract.
	ParserManager::GenerateNewParserResult generateNewParser(ParserChangesInformation* changes);
	/*!
	 * \brief generateNewParser (testable overload with injectable command executor and configuration)
	 * \param changes
	 * \param executor
	 * \param config
	 * \return
	 */
	ParserManager::GenerateNewParserResult generateNewParser(ParserChangesInformation* changes, SystemCommandExecutor_if& executor, const ParserGenerationConfig& config);
	/*!
	 * \brief connectNewParser
	 * \param newParser
	 * \return
	 */
	// @ToDo: (importante): Implement parser loading/activation and define ownership/lifetime rules for connected parsers.
	bool connectNewParser(ParserManager::NewParser newParser);
private:
	static std::string _mergeFragments(const std::list<std::string>& fragments);
	static std::string _injectBeforeMarker(const std::string& content, const std::string& endMarkerToken, const std::string& block);
	static bool _readFile(const std::string& path, std::string& content);
	static bool _writeFile(const std::string& path, const std::string& content);
	static std::string _joinPath(const std::string& dir, const std::string& file);
};
//namespace\\}
#endif /* PARSERMANAGER_H */
