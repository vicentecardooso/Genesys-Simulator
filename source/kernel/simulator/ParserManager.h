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

class Model;
class ModelDataDefinition;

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
public:
	ParserManager(Model* model);
	virtual ~ParserManager() = default;
public:
	/*!
	 * \brief Collects parser changes from all loaded plugins and generates a new parser.
	 * \return Result of the generation process with messages and paths.
	 */
	ParserManager::GenerateNewParserResult generateNewParser();
	/*!
	 * \brief Loads the generated parser shared library and swaps the active parser.
	 * \param newParser Paths to the generated artifacts.
	 * \return true if the new parser was loaded successfully.
	 */
	bool connectNewParser(ParserManager::NewParser newParser);
private:
	std::list<ParserChangesInformation*> _collectParserChanges();
	bool _injectChangesIntoFile(const std::string& sourcePath, const std::string& outputPath,
	                            const std::list<ParserChangesInformation*>& changes);
	bool _injectFlexChangesIntoFile(const std::string& sourcePath, const std::string& outputPath,
	                                const std::list<ParserChangesInformation*>& changes);
	bool _invokeBison(const std::string& inputFile, const std::string& outputFile, std::string& messages);
	bool _invokeFlex(const std::string& inputFile, const std::string& outputFile, std::string& messages);
	bool _compileParserSharedLibrary(const std::string& bisonCpp, const std::string& flexCpp,
	                                 const std::string& outputSo, std::string& messages);
	std::string _readFile(const std::string& path);
	bool _writeFile(const std::string& path, const std::string& content);
private:
	Model* _model = nullptr;
	void* _currentParserHandle = nullptr;
};
//namespace\\}
#endif /* PARSERMANAGER_H */
