#include "RoutinesParser.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int ipow(int base, int exp) {
  int result = 1;
  for (int i = 0; i < exp; i++) {
    result *= base;
  }

  return result;
}

static bool consumeState(Parser *parser) {
  TokenType type = Peek(parser).type;

  if (type == TOKEN_NUMBER) {
    Token number = Iterate(parser);
    return number.data.num == 1;
  } else if (type == TOKEN_ON) {
    Iterate(parser);
    return true;
  } else if (type == TOKEN_OFF) {
    Iterate(parser);
    return false;
  }

  return false;
}

static RawSignal getBaseSignal(Config config, uint8_t op, uint8_t iteration) {
  uint32_t opMask = ~(UINT32_MAX >> config.opLen);
  uint32_t iterationMask = (UINT32_MAX >> (32 - config.iterLen))
                           << (32 - config.outputWidth);

  uint32_t mask = opMask | iterationMask;

  uint32_t transformedInput =
      ((uint32_t)op << (32 - config.opLen)) |
      ((uint32_t)iteration << (32 - config.outputWidth));

  return mask & transformedInput;
}

static RawSignal getIndividualSignal(uint8_t index, bool state) {
  return (state ? 1 : 0) << (31 - index);
}

static RawSignal parseInstruction(Parser *parser, Config config) {
  RawSignal signal = 0;
  while (Peek(parser).type != TOKEN_SEMICOLON) {
    Token identifier = Consume(parser, TOKEN_IDENTIFIER);
    Consume(parser, TOKEN_COLON);
    bool state = consumeState(parser);

    uint8_t index =
        GetSignal(config, GetIdentifierStringFromToken(identifier)).bitIndex;
    signal |= getIndividualSignal(index, state);
  }

  Consume(parser, TOKEN_SEMICOLON);

  return signal;
}

static void loopOverSignals(HexData* hexData, uint32_t loopSignals) {

}

HexData GetHexData(Parser *parser, Config config) {
  size_t hexLen =
      ipow(2, config.addressLen) * ceil((double)config.outputWidth / 8.0);

  HexData data = {.addresses = ipow(2, config.addressLen),
                  .width = ceil((double)config.outputWidth / 8.0),
                  .bytes = calloc(sizeof(uint8_t), hexLen),
                  .len = hexLen};

  Consume(parser, TOKEN_OPEN_BRACE);

  while (Peek(parser).type == TOKEN_OP) {
    Consume(parser, TOKEN_OP); // Technically consume not necessary

    Token op = Consume(parser, TOKEN_NUMBER);

    Consume(parser, TOKEN_OPEN_BRACE);

    while (Peek(parser).type != TOKEN_CLOSE_BRACE) {
      parseInstruction(parser, config);
    }

    Consume(parser, TOKEN_CLOSE_BRACE);
  }

  Consume(parser, TOKEN_CLOSE_BRACE);

  return data;
}

void FreeHexData(HexData *data) {
  data->len = 0;
  free(data->bytes);
}
