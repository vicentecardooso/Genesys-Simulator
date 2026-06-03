/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   Variable.cpp
 * Author: rafael.luiz.cancian
 *
 * Created on 4 de Setembro de 2018, 18:28
 */

#include "plugins/data/Logic/Variable.h"
#include "../../../kernel/simulator/model/Model.h"

#include <exception>

#ifdef PLUGINCONNECT_DYNAMIC

extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &Variable::GetPluginInformation;
}
#endif

ModelDataDefinition* Variable::NewInstance(Model* model, std::string name) {
	return new Variable(model, name);
}

Variable::Variable(Model* model, std::string name)
		: Attribute(model, name, Util::TypeOf<Variable>()) {
	// This control is specific to Variable and keeps the global runtime values.
	SimulationControlGenericClass<ModelDataDefinition*, Model*, ModelDataDefinition>* propScope =
			new SimulationControlGenericClass<ModelDataDefinition*, Model*, ModelDataDefinition>(
					_parentModel,
					std::bind(&Variable::get_scope, this),
					std::bind(&Variable::set_scope, this, std::placeholders::_1),
					Util::TypeOf<Variable>(), getName(), "Scope", "");
	_parentModel->getControls()->insert(propScope);
	_addSimulationControl(propScope);
}

Variable::~Variable() {
	delete _values;
	_values = nullptr;
}

std::string Variable::show() {
	return Attribute::show() + ", values:" + this->_values->showValues();
}

PluginInformation* Variable::GetPluginInformation() {
	PluginInformation* info = new PluginInformation(Util::TypeOf<Variable>(), &Variable::LoadInstance, &Variable::NewInstance);
	info->setCategory("Logic");
	return info;
}

double Variable::getValue(std::string index) {
	return _values->value(index);
}

void Variable::setValue(double value, std::string index) {
	_values->setValue(value, index);
}

std::string Variable::getInitialValuesText() const {
	return Attribute::getInitialValuesText();
}

void Variable::setInitialValuesText(std::string valuesText) {
	Attribute::setInitialValuesText(valuesText);
	if (isInitialValuesTextValid()) {
		*this->_values = *getInitialValueStore();
	}
}

void Variable::insertDimentionSize(unsigned int size) {
	// Dimension metadata applies both to initial values and runtime values.
	Attribute::insertDimentionSize(size);
	_values->insertDimensionSize(size);
}

ModelDataDefinition* Variable::LoadInstance(Model* model, PersistenceRecord *fields) {
	Variable* newElement = new Variable(model);
	try {
		newElement->_loadInstance(fields);
	} catch (const std::exception&) {
	}
	return newElement;
}

bool Variable::_loadInstance(PersistenceRecord *fields) {
	bool res = Attribute::_loadInstance(fields);
	if (res) {
		// Preserve the legacy runtime copy while reusing the attribute initial-values store.
		*this->_values = *getInitialValueStore();
	}
	return res;
}

void Variable::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	Attribute::_saveInstance(fields, saveDefaultValues);
}

bool Variable::_check(std::string& errorMessage) {
	return Attribute::_check(errorMessage);
}

void Variable::_initBetweenReplications() {
	*this->_values = *getInitialValueStore();
}

ModelDataDefinition* Variable::get_scope() {
	return scope;
}

void Variable::set_scope(ModelDataDefinition* const scope) {
	this->scope = scope;
}

std::map<std::string, double> *Variable::getValues() const {
	return _values->values();
}

SparseValueStore* Variable::getValueStore() {
	return _values;
}

// void Variable::_createInternalStatisticReporters() { }

// void Variable::_createEditableDataDefinitions() { }

// void Variable::_createAttachedAttributes() { }

ParserChangesInformation* Variable::_getParserChangesInformation() {
	ParserChangesInformation* changes = new ParserChangesInformation();

	changes->setIncludes(
		"\t/**begin_Includes:Variable**/\n"
		"\t#include \"plugins/data/Logic/Variable.h\"\n"
		"\t/**end_Includes:Variable**/\n"
	);

	changes->setTokens(
		"\t/**begin_Tokens:Variable**/\n"
		"\t%token <obj_t> VARI\n"
		"\t/**end_Tokens:Variable**/\n"
	);

	changes->setTypeObjs(
		"\t/**begin_TypeObj::Variable**/\n"
		"\t%type <obj_t> variable\n"
		"\t/**end_TypeObj::Variable**/\n"
	);

	changes->setExpressions(
		"\t/**begin_Expression:Variable**/\n"
		"\t| variable\t{$$.valor = $1.valor;}\n"
		"\t/**end_Expression:Variable**/\n"
	);

	changes->setExpressionProductions(
		"\t/**begin_ExpressionProdution:Variable**/\n"
		"\tvariable : VARI {$$.valor = ((Variable*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), $1.id)))->getValue();}\n"
		"\t\t| VARI LBRACKET indexList RBRACKET\t{\n"
		"\t\t\t$$.valor = ((Variable*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), $1.id)))->getValue($3); }\n"
		"\t\t;\n"
		"\t/**end_ExpressionProdution:Variable**/\n"
	);

	changes->setAssignments(
		"\t/**begin_Assignment:Variable**/\n"
		"\t\t| VARI ASSIGN expression\t{\n"
		"\t\t\t((Variable*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), $1.id)))->setValue($3.valor);\n"
		"\t\t\t$$.valor = $3.valor;\n"
		"\t\t\t}\n"
		"\t\t| VARI LBRACKET indexList RBRACKET ASSIGN expression\t{\n"
		"\t\t\t((Variable*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), $1.id)))->setValue($6.valor, $3);\n"
		"\t\t\t$$.valor = $6.valor; }\n"
		"\t/**end_Assignment:Variable**/\n"
	);

	changes->setLexicalLiterals(
		"/**begin_LexicalLiterals:Variable**/\n"
		"        datadef = driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), std::string(yytext));\n"
		"        if (datadef != nullptr) {\n"
		"            Variable* var = static_cast<Variable*>(datadef);\n"
		"\t\t\tdriver.addRefered({Util::TypeOf<Variable>(),std::string(yytext)});\n"
		"\t\t\treturn yy::genesyspp_parser::make_VARI(obj_t(0, Util::TypeOf<Variable>(), var->getId()),loc);\n"
		"        }\n"
		"/**end_LexicalLiterals:Variable**/\n"
	);

	return changes;
}
