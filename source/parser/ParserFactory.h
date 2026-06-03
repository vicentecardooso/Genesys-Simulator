#ifndef GENESYS_PARSER_FACTORY_H
#define GENESYS_PARSER_FACTORY_H

#include "kernel/simulator/Parser_if.h"
#include "kernel/simulator/model/Model.h"
#include "kernel/statistics/Sampler_if.h"

#if defined(_WIN32) || defined(__CYGWIN__)
  #ifdef GENESYS_PARSER_EXPORTS
    #define GENESYS_PARSER_API __declspec(dllexport)
  #else
    #define GENESYS_PARSER_API __declspec(dllimport)
  #endif
#else
  #if __GNUC__ >= 4
    #define GENESYS_PARSER_API __attribute__ ((visibility("default")))
  #else
    #define GENESYS_PARSER_API
  #endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef Parser_if* (*CreateParserFunc)(Model* model, Sampler_if* sampler, bool throws);

GENESYS_PARSER_API Parser_if* createGenesysParser(Model* model, Sampler_if* sampler, bool throws);
GENESYS_PARSER_API void destroyGenesysParser(Parser_if* parser);

#ifdef __cplusplus
}
#endif

#endif // GENESYS_PARSER_FACTORY_H
