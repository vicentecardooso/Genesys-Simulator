#include "ParserFactory.h"
#include "kernel/simulator/ParserDefaultImpl2.h"

extern "C" GENESYS_PARSER_API Parser_if* createGenesysParser(Model* model, Sampler_if* sampler, bool throws) {
	return new ParserDefaultImpl2(model, sampler, throws);
}

extern "C" GENESYS_PARSER_API void destroyGenesysParser(Parser_if* parser) {
	delete parser;
}
