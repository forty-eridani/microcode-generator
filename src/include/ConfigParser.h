#ifndef CONFIG_PARSER_H_
#define CONFIG_PARSER_H_

#include <stdint.h>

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

  Input
      inputs[MAX_IDENTIFIER_COUNT]; // Both contain the identifier and bit index
  Signal signals[MAX_IDENTIFIER_COUNT];

  bool isError;
} Config;

Config ParseConfig(const char* source);

#endif
