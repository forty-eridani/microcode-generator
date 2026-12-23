#ifndef ROUTINES_PARSER_H_
#define ROUTINES_PARSER_H_

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "ConfigParser.h"
#include "Parser.h"

#define MAX_INPUTS 256
#define MAX_SIGNALS 256

typedef uint32_t RawInput;
typedef uint32_t RawSignal;

typedef struct {
  size_t addresses;
  size_t width;

  size_t len;
  uint8_t *bytes;
} HexData;

HexData GetHexData(Parser *parser, Config config);

void FreeHexData(HexData *data);

#endif
