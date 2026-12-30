#include "RoutinesParser.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

struct SignalContext {
  uint32_t loopBits;          // Must be looped over
  uint32_t constantBits;      // Typically from an if block
  uint32_t constantBitStates; // State of the signals from the if block
  uint32_t prefix;            // Typically the op
};

#define EMPTY_CONTEXT                                                          \
  (struct SignalContext) {                                                     \
    .activeSignals = 0, .constantSignals = 0, .constantSignalStates = 0,       \
    .prefix = 0                                                                \
  }

static int ipow(int base, int exp) {
  int result = 1;
  for (int i = 0; i < exp; i++) {
    result *= base;
  }

  return result;
}

static bool isNullSignal(Signal signal) {
  return signal.identifier.location == NULL;
}

static bool parseBoolean(Parser *parser, bool *boolean) {
  if (Peek(parser).type == TOKEN_NUMBER) {
    Token num;
    if (Iterate(parser, SYNC_IDENTIFIER, false, &num))
      return true;

    if (num.data.num == 0) {
      *boolean = false;
      return false;
    } else if (num.data.num == 1) {
      *boolean = true;
      return false;
    } else {
      fprintf(stderr,
              "[Routine Parser Line %u] '%u' is not a valid signal state.\n",
              num.line, num.data.num);
      return true;
    }
  } else if (Peek(parser).type == TOKEN_ON) {
    if (Iterate(parser, SYNC_IDENTIFIER, false, NULL))
      return true;

    *boolean = true;
    return false;
  } else if (Peek(parser).type == TOKEN_OFF) {
    if (Iterate(parser, SYNC_IDENTIFIER, false, NULL))
      return true;

    *boolean = false;
    return false;
  } else {
    fprintf(stderr, "Cannot process '%s' as signal state.\n",
            GetTokenString(Peek(parser).type));

    Syncronize(parser, SYNC_IDENTIFIER, false);
    return false;
  }

  return false;
}

static uint32_t getOpMask(Config config) {
  return (ipow(2, config.opLen) - 1) << (config.addressLen - config.opLen);
}

static uint32_t getInputMask(Config config) {
  uint32_t mask = 0;

  for (int i = 0; i < config.inputCount; i++) {
    mask |= (1 << config.inputs[i].bitIndex);
  }

  return mask;
}

// LSB first
static void writeSingleSignal(RawSignal signal, RawInput address, HexData data,
                              Config config) {
  uint32_t trueIndex = data.width * address;

  for (int i = 0; i < data.width; i++) {
    data.bytes[i + trueIndex] = (uint8_t)(signal >> (i * 8));
  }
}

static uint32_t maskNumber(uint32_t mask, uint32_t num) {
  uint32_t result = 0;
  for (int i = 0; i < 32; i++) {
    uint32_t curMask = mask >> i;

    if (curMask % 2 == 1) {
      result |= (num & 1) << i;
      num >>= 1;
    }
  }

  return result;
}

static uint8_t getOneCount(uint32_t num) {
  uint8_t result = 0;

  for (int i = 0; i < 32; i++) {
    result += num % 2 == 1 ? 1 : 0;
    num >>= 1;
  }

  return result;
}

static void writeSignal(RawSignal signal, uint32_t iteration,
                        struct SignalContext context, HexData data,
                        Config config) {
  uint32_t baseInput = context.prefix | context.constantBitStates | iteration;

  for (uint32_t i = 0;
       i < ipow(2, getOneCount(context.loopBits | config.emtpyInputs)); i++) {
    uint32_t curInput =
        baseInput | maskNumber(context.loopBits | config.emtpyInputs, i);
    writeSingleSignal(signal, curInput, data, config);
  }
}

static void parseStatement(Parser *parser, Config config,
                           struct SignalContext context, HexData data,
                           uint32_t *iteration) {
  if (Peek(parser).type == TOKEN_IDENTIFIER) {

    RawSignal instruction = 0;
    uint32_t setSignals = 0;
    while (GetTokenRank(Peek(parser).type) < GetTokenRank(TOKEN_SEMICOLON)) {
      do {
        Token identifierToken;
        if (Consume(parser, TOKEN_IDENTIFIER, SYNC_IDENTIFIER,
                    &identifierToken))
          break;

        Identifier identifier =
            GetIdentifierStringFromToken(GetTokenizer(parser), identifierToken);

        if (Consume(parser, TOKEN_COLON, SYNC_IDENTIFIER, NULL))
          break;

        bool state;
        if (parseBoolean(parser, &state))
          break;

        Signal signal =
            GetSignal(config, GetIdentifierStringFromToken(GetTokenizer(parser),
                                                           identifierToken));

        char signalString[256] = {'\0'};
        CopyIdentifierString(signalString, identifier);

        if (isNullSignal(signal)) {
          fprintf(stderr, "[Routine Error Line %u] Unknown signal '%s'.\n",
                  identifierToken.line, signalString);
          parser->isError = true;

          break;
        }

        if ((setSignals >> signal.bitIndex) % 2 != 0) {
          fprintf(stderr, "[Routine Error Line %u] Already set signal '%s'.\n",
                  identifierToken.line, signalString);

          parser->isError = true;
          break;
        }

        instruction |= (state ? 1 : 0) << signal.bitIndex;
        setSignals |= 1 << signal.bitIndex;

        writeSignal(instruction, *iteration, context, data, config);
        *iteration += 1;
      } while (false);
    }

    Consume(parser, TOKEN_SEMICOLON, SYNC_SEMICOLON, NULL);

  } else if (Peek(parser).type == TOKEN_IF) {

  } else {
    Syncronize(parser, SYNC_CLOSE_BRACE, false);
  }
}

HexData GetHexData(Parser *parser, Config config) {
  HexData data;
  data.width = ceil((double)config.outputWidth / 8.0);
  data.addresses = ipow(2, config.addressLen);
  data.len = data.addresses * data.width;
  data.bytes = calloc(sizeof(uint8_t), data.len);

  if (Consume(parser, TOKEN_OPEN_BRACE, SYNC_CLOSE_BRACE, NULL))
    return data;

  while (GetTokenRank(Peek(parser).type) < GetTokenRank(TOKEN_CLOSE_BRACE)) {

    do {
      if (Peek(parser).type == TOKEN_OP) {
        if (Consume(parser, TOKEN_OP, SYNC_CLOSE_BRACE, NULL))
          break;

        Token num;

        if (Consume(parser, TOKEN_NUMBER, SYNC_CLOSE_BRACE, &num))
          break;

        if (num.data.num >= ipow(2, config.opLen)) {
          fprintf(stderr,
                  "[Routine Error Line %u] Operator value '%u' exceeds maximum "
                  "operator value '%u'.\n",
                  num.line, num.data.num, ipow(2, config.opLen) - 1);
          parser->isError = true;
          break;
        }

        // Top level context
        struct SignalContext context = {
            .prefix = maskNumber(getOpMask(config), num.data.num),
            .loopBits = getInputMask(config),
            .constantBits = 0,
            .constantBitStates = 0,
        };

        if (Consume(parser, TOKEN_OPEN_BRACE, SYNC_CLOSE_BRACE, NULL))
          break;

        uint32_t it;
        while (Peek(parser).type == TOKEN_IDENTIFIER)
          parseStatement(parser, config, context, data, &it);

        if (Consume(parser, TOKEN_CLOSE_BRACE, SYNC_CLOSE_BRACE, NULL))
          break;
      } else if (Peek(parser).type == TOKEN_IF) {

      } else {
        printf("[Routine Error Line %u] Unexpected token '%s'.\n",
               Peek(parser).line, GetTokenString(Peek(parser).type));
        Syncronize(parser, SYNC_CLOSE_BRACE, false);
        break;
      }
    } while (false);
  }

  Consume(parser, TOKEN_CLOSE_BRACE, SYNC_CLOSE_BRACE, NULL);

  return data;
}

void FreeHexData(HexData *data) {
  data->len = 0;
  free(data->bytes);
}
