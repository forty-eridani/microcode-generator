#ifndef CONFIG_PARSER_H_
#define CONFIG_PARSER_H_

#include <stdint.h>
#include <stdlib.h>

#include "Parser.h"
#include "Token.h"

#define MAX_IDENTIFIER_COUNT 256

typedef struct {
  uint8_t bitIndex;
  Identifier identifier;
} Input;

typedef struct {
  uint8_t bitIndex;
  Identifier identifier;
} Signal;

typedef struct {
  uint8_t addressLen;
  uint8_t outputWidth;
  uint8_t opLen;
  uint8_t iterLen;

  size_t inputCount;
  Input
      inputs[MAX_IDENTIFIER_COUNT]; // Both contain the identifier and bit index
  uint32_t emtpyInputs; // Inputs that we still have to loop over, but aren't
                        // connected to signals

  size_t signalCount;
  Signal signals[MAX_IDENTIFIER_COUNT];

  bool isError;
} Config;

Config ParseConfig(Parser *parser);

Input GetInput(Config config, Identifier identifier);

Signal GetSignal(Config config, Identifier identifier);

void PrintConfig(Config config);

#endif
