/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   Formula.cpp
 * Author: rlcancian
 * 
 * Created on 20 de Junho de 2019, 00:56
 */

#include "plugins/data/Logic/Formula.h"
#include <iostream>
#include "../../../kernel/simulator/model/ModelDataManager.h"
#include "../../../kernel/simulator/model/Model.h"
#include "kernel/TraitsKernel.h"

#ifdef PLUGINCONNECT_DYNAMIC

extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &Formula::GetPluginInformation;
}
#endif

//Parser_if* Formula::_myPrivateParser = new TraitsKernel<Parser_if>::Implementation(model, sampler);

ModelDataDefinition* Formula::NewInstance(Model* model, std::string name) {
	return new Formula(model, name);
}

Formula::Formula(Model* model, std::string name) : ModelDataDefinition(model, Util::TypeOf<Formula>(), name) {
	//_myPrivateParser = new TraitsKernel<Parser_if>::Implementation(_parentModel, new TraitsKernel<Sampler_if>::Implementation()); //@TODO: !! Really, really BAD. 
}

std::string Formula::show() {
	std::string expressions = "";
	//unsigned int i = 0;
	// for (std::list<std::string>::iterator it = _formulaExpressions->list()->begin(); it != _formulaExpressions->list()->end(); it++) {
	//expressions += "expression[" + std::to_string(i++) + "]=\"" + (*it) + "\"; ";
	//}
	return ModelDataDefinition::show() + expressions;
}

unsigned int Formula::size() {
	return _formulaExpressions->size();
}

void Formula::setExpression(std::string formulaExpression, std::string index) {
	std::map<std::string, std::string>::iterator mapIt = _formulaExpressions->find(index);
	if (mapIt != _formulaExpressions->end()) {//found
		(*mapIt).second = formulaExpression;
	} else {//not found
		_formulaExpressions->insert({index, formulaExpression});
	}
}

std::string Formula::getExpression(std::string index) {
	std::map<std::string, std::string>::iterator it = _formulaExpressions->find(index);
	if (it == _formulaExpressions->end()) {
		return ""; // index does not exist. No formula expressions returned. @TODO: Should it be traced?.
	} else {
		return it->second;
	}
}

double Formula::getValue(std::string index) {
	std::string strexpression = this->getExpression(index);
	double value = 0.0;
	try {
		value = _parentModel->parseExpression(strexpression);
		//value = this->_myPrivateParser->parse(strexpression); // @TODO: must create another wrapper / driver
	} catch (const std::exception& e) {
		traceError("Error parsing formula \"" + strexpression + "\"", e);
	}
	return value;
}

PluginInformation* Formula::GetPluginInformation() {
	PluginInformation* info = new PluginInformation(Util::TypeOf<Formula>(), &Formula::LoadInstance, &Formula::NewInstance);
	info->setCategory("Logic");
	return info;
}

ModelDataDefinition* Formula::LoadInstance(Model* model, PersistenceRecord *fields) {
	Formula* newElement = new Formula(model);
	try {
		newElement->_loadInstance(fields);
	} catch (const std::exception& e) {

	}
	return newElement;
}

bool Formula::_loadInstance(PersistenceRecord *fields) {
	bool res = ModelDataDefinition::_loadInstance(fields);
	if (res) {
		/*!
		 * \brief Load formula expressions map.
		 */
		_formulaExpressions->clear();
		unsigned int expressions = fields->loadField("expressions", 0u);
		for (unsigned int i = 0; i < expressions; i++) {
			std::string suffix = Util::StrIndex(i);
			std::string index = fields->loadField("exprIndex" + suffix, "");
			std::string expression = fields->loadField("exprValue" + suffix, "");
			_formulaExpressions->insert({index, expression});
		}
	}
	return res;
}

void Formula::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	ModelDataDefinition::_saveInstance(fields, saveDefaultValues);
	/*!
	 * \brief Persist formula expressions map.
	 */
	fields->saveField("expressions", _formulaExpressions->size(), 0u, saveDefaultValues);
	unsigned int i = 0;
	for (const auto& pair : *_formulaExpressions) {
		std::string suffix = Util::StrIndex(i);
		fields->saveField("exprIndex" + suffix, pair.first, "", saveDefaultValues);
		fields->saveField("exprValue" + suffix, pair.second, "", saveDefaultValues);
		i++;
	}
}

bool Formula::_check(std::string& errorMessage) {
	bool res, resAll = true;
	//unsigned int i = 0;
	for (std::map<std::string, std::string>::iterator it = _formulaExpressions->begin(); it != _formulaExpressions->end(); it++) {
		res = _parentModel->checkExpression((*it).second, "formula expression[" + (*it).first + "]", errorMessage);
		if (!res) {
			traceError("Error parsing expression \"" + (*it).second + "\"");
		}
		resAll &= res;
	}
	return resAll;
}

// void Formula::_createInternalStatisticReporters() { }

// void Formula::_createEditableDataDefinitions() { }

void Formula::_createAttachedAttributes() { ///@ToDo: NOT AN ATTRIBUTE
	this->_optionalEditableDataDefinitionInsert("Itself", this); // @TODO: Self reference to avoid it to be excluded during orphan checking, since no comonent knows its expression may have a formula
}

ParserChangesInformation* Formula::_getParserChangesInformation() {
	ParserChangesInformation* changes = new ParserChangesInformation();

	changes->setIncludes(
		"\t/**begin_Includes:Formula**/\n"
		"\t#include \"plugins/data/Logic/Formula.h\"\n"
		"\t/**end_Includes:Formula**/\n"
	);

	changes->setTokens(
		"\t/**begin_Tokens:Formula**/\n"
		"\t%token <obj_t> FORM\n"
		"\t/**end_Tokens:Formula**/\n"
	);

	changes->setTypeObjs(
		"\t/**begin_TypeObj::Formula**/\n"
		"\t%type <obj_t> formula\n"
		"\t/**end_TypeObj::Formula**/\n"
	);

	changes->setExpressions(
		"\t/**begin_Expression:Formula**/\n"
		"\t| formula\t{$$.valor = $1.valor;}\n"
		"\t/**end_Expression:Formula**/\n"
	);

	changes->setExpressionProductions(
		"\t/**begin_ExpressionProdution:Formula**/\n"
		"\tformula : FORM\t{\n"
		"\t\t\tstd::string index = \"\";\n"
		"\t\t\tFormula* formula = dynamic_cast<Formula*>(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Formula>(), $1.id));\n"
		"\t\t\tstd::string expression = formula->getExpression(index);\n"
		"\t\t\tdouble value = 0.0;\n"
		"\t\t\t$$.valor = value;\n"
		"\t\t\t}\n"
		"\t\t| FORM LBRACKET expression RBRACKET\t{\n"
		"\t\t\tstd::string index = std::to_string(static_cast<unsigned int>($3.valor));\n"
		"\t\t\tFormula* formula = dynamic_cast<Formula*>(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Formula>(), $1.id));\n"
		"\t\t\tstd::string expression = formula->getExpression(index);\n"
		"\t\t\tdouble value = 0.0;\n"
		"\t\t\t$$.valor = value;\n"
		"\t\t\t}\n"
		"\t\t| FORM LBRACKET expression \",\" expression RBRACKET\t{\n"
		"\t\t\tstd::string index = std::to_string(static_cast<unsigned int>($3.valor)) +\",\"+std::to_string(static_cast<unsigned int>($5.valor));\n"
		"\t\t\tFormula* formula = dynamic_cast<Formula*>(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Formula>(), $1.id));\n"
		"\t\t\tstd::string expression = formula->getExpression(index);\n"
		"\t\t\tdouble value = 0.0;\n"
		"\t\t\t$$.valor = value;\n"
		"\t\t\t}\n"
		"\t\t| FORM LBRACKET expression \",\" expression \",\" expression RBRACKET\t{\n"
		"\t\t\tstd::string index = std::to_string(static_cast<unsigned int>($3.valor)) +\",\"+std::to_string(static_cast<unsigned int>($5.valor))+\",\"+std::to_string(static_cast<unsigned int>($7.valor));\n"
		"\t\t\tFormula* formula = dynamic_cast<Formula*>(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Formula>(), $1.id));\n"
		"\t\t\tstd::string expression = formula->getExpression(index);\n"
		"\t\t\tdouble value = 0.0;\n"
		"\t\t\t$$.valor = value;\n"
		"\t\t\t}\n"
		"\t\t;\n"
		"\t/**end_ExpressionProdution:Formula**/\n"
	);

	changes->setLexicalLiterals(
		"/**begin_LexicalLiterals:Formula**/\n"
		"        datadef = driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Formula>(), std::string(yytext));\n"
		"        if (datadef != nullptr) {\n"
		"            Formula* form = static_cast<Formula*>(datadef);\n"
		"\t\t\tdriver.addRefered({Util::TypeOf<Formula>(),std::string(yytext)});\n"
		"\t\t\treturn yy::genesyspp_parser::make_FORM(obj_t(0, Util::TypeOf<Formula>(), form->getId()),loc);\n"
		"        }\n"
		"/**end_LexicalLiterals:Formula**/\n"
	);

	return changes;
}
