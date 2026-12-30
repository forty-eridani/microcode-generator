#include "ConfigParser.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "Parser.h"

#define NULL_INPUT                                                             \
  (Input) {                                                                    \
    .bitIndex = 0, .identifier = {.location = NULL, .len = 0 }                 \
  }

#define NULL_SIGNAL                                                            \
  (Signal) {                                                                   \
    .bitIndex = 0, .identifier = {.location = NULL, .len = 0 }                 \
  }

static int ipow(int base, int exp) {
  int result = 1;
  for (int i = 0; i < exp; i++) {
    result *= base;
  }

  return result;
}

// Returns true if there was an error
static bool parseAssignment(Parser *parser, uint8_t *num) {
  assert(parser);

  Token number;
  if (Consume(parser, TOKEN_EQUAL, SYNC_SEMICOLON, &number)) {
    return true;
  }

  if (Consume(parser, TOKEN_NUMBER, SYNC_SEMICOLON, &number)) {
    return true;
  }

  *num = number.data.num;
  return false;
}

Config ParseConfig(Parser *parser) {

  bool filledAddressLen = false;
  bool filledOutputWidth = false;
  bool filledOpLen = false;
  bool filledInputs = false;
  bool filledSignals = false;
  bool filledIterLen = false;

  Config config;
  config.inputCount = 0;
  config.signalCount = 0;
  config.emtpyInputs = 0;

  Token token;

  if (Consume(parser, TOKEN_OPEN_BRACE, SYNC_CLOSE_BRACE, &token)) {
    return config;
  }

  while (GetTokenRank(Peek(parser).type) < GetTokenRank(TOKEN_CLOSE_BRACE)) {
    do {
      if (Peek(parser).type == TOKEN_ADDRESS_LEN) {
        if (Iterate(parser, SYNC_SEMICOLON, true, NULL))
          break;

        uint8_t num;
        if (parseAssignment(parser, &num))
          break;

        config.addressLen = num;
        filledAddressLen = true;
      } else if (Peek(parser).type == TOKEN_OUTPUT_WIDTH) {
        if (Iterate(parser, SYNC_SEMICOLON, true, NULL))
          break;

        uint8_t num;
        if (parseAssignment(parser, &num))
          break;

        config.outputWidth = num;
        filledOutputWidth = true;
      } else if (Peek(parser).type == TOKEN_OP_LEN) {
        if (Iterate(parser, SYNC_SEMICOLON, true, NULL))
          break;

        uint8_t num;
        if (parseAssignment(parser, &num))
          break;

        config.opLen = num;
        filledOpLen = true;
      } else if (Peek(parser).type == TOKEN_INPUTS) {
        if (Iterate(parser, SYNC_SEMICOLON, true, NULL))
          break;

        if (Consume(parser, TOKEN_EQUAL, SYNC_SEMICOLON, &token))
          break;

        while (Peek(parser).type == TOKEN_IDENTIFIER) {
          do {
            if (Consume(parser, TOKEN_IDENTIFIER, SYNC_IDENTIFIER, &token))
              break;

            Identifier identifier =
                GetIdentifierStringFromToken(GetTokenizer(parser), token);

            if (Consume(parser, TOKEN_COLON, SYNC_IDENTIFIER, &token))
              break;

            if (Consume(parser, TOKEN_NUMBER, SYNC_IDENTIFIER, &token))
              break;

            config.inputs[config.inputCount++] =
                (Input){.identifier = identifier, .bitIndex = token.data.num};
          } while (false);
        }

        filledInputs = true;
      } else if (Peek(parser).type == TOKEN_SIGNALS) {
        if (Iterate(parser, SYNC_SEMICOLON, true, NULL))
          break;

        if (Consume(parser, TOKEN_EQUAL, SYNC_SEMICOLON, &token))
          break;

        while (Peek(parser).type == TOKEN_IDENTIFIER) {
          do {
            if (Consume(parser, TOKEN_IDENTIFIER, SYNC_IDENTIFIER, &token))
              break;

            Identifier identifier =
                GetIdentifierStringFromToken(GetTokenizer(parser), token);

            if (Consume(parser, TOKEN_COLON, SYNC_IDENTIFIER, &token))
              break;

            if (Consume(parser, TOKEN_NUMBER, SYNC_IDENTIFIER, &token))
              break;

            config.signals[config.signalCount++] =
                (Signal){.identifier = identifier, .bitIndex = token.data.num};
          } while (false);
        }
        filledSignals = true;
      } else if (Peek(parser).type == TOKEN_ITER_LEN) {
        if (Iterate(parser, SYNC_SEMICOLON, true, NULL))
          break;

        uint8_t num;
        if (parseAssignment(parser, &num))
          break;

        config.iterLen = num;
        filledIterLen = true;
      } else {
        fprintf(stderr,
                "[Config Error Line %u] Expected config parameter, got %s "
                "instead.\n",
                Peek(parser).line, GetTokenString(Peek(parser).type));
        Syncronize(parser, SYNC_SEMICOLON, true);
      }
      Consume(parser, TOKEN_SEMICOLON, SYNC_SEMICOLON, NULL);
    } while (false);
  }

  char missingParameters[128] = {'\0'};
  bool missingConfig = !filledAddressLen || !filledOutputWidth ||
                       !filledOpLen || !filledInputs || !filledSignals ||
                       !filledIterLen;

  if (!filledAddressLen) {
    strcat(missingParameters, "'address_len' ");
  }
  if (!filledOutputWidth) {
    strcat(missingParameters, "'output_width' ");
  }
  if (!filledOpLen) {
    strcat(missingParameters, "'op_len' ");
  }
  if (!filledInputs) {
    strcat(missingParameters, "'inputs' ");
  }
  if (!filledSignals) {
    strcat(missingParameters, "'signals' ");
  }
  if (!filledIterLen) {
    strcat(missingParameters, "'iter_len' ");
  }

  if (missingConfig && !parser->isError) {
    fprintf(stderr,
            "[Config Error] Config does not contain these parameters: %s.\n",
            missingParameters);
    parser->isError = true;
  }

  for (int i = 0; i < config.inputCount; i++) {
    config.emtpyInputs |= 1 << config.inputs[i].bitIndex;
  }
  config.emtpyInputs |= ~0 << config.addressLen;
  config.emtpyInputs |= ipow(2, config.iterLen) - 1;
  config.emtpyInputs |= (ipow(2, config.opLen) - 1)
                        << (config.addressLen - config.opLen);
  config.emtpyInputs = ~config.emtpyInputs;

  Consume(parser, TOKEN_CLOSE_BRACE, SYNC_CLOSE_BRACE, NULL);

  return config;
}

Input GetInput(Config config, Identifier identifier) {
  for (int i = 0; i < config.inputCount; i++) {
    size_t cmpSize = identifier.len > config.inputs[i].identifier.len
                         ? identifier.len
                         : config.inputs[i].identifier.len;
    if (strncmp(config.inputs[i].identifier.location, identifier.location,
                cmpSize) == 0)
      return config.inputs[i];
  }

  return NULL_INPUT;
}

Signal GetSignal(Config config, Identifier identifier) {
  for (int i = 0; i < config.signalCount; i++) {
    size_t cmpSize = identifier.len > config.signals[i].identifier.len
                         ? identifier.len
                         : config.signals[i].identifier.len;
    if (strncmp(config.signals[i].identifier.location, identifier.location,
                cmpSize) == 0)
      return config.signals[i];
  }

  return NULL_SIGNAL;
}

void PrintConfig(Config config) {
  printf("Config: {\n");
  printf("	address_len: %u,\n", config.addressLen);
  printf("	output_width: %u,\n", config.outputWidth);
  printf("	op_len: %u,\n", config.opLen);
  printf("	inputs:");
  for (int i = 0; i < config.inputCount; i++) {
    char buf[UINT8_MAX] = {'\0'};
    strncpy(buf, config.inputs[i].identifier.location,
            config.inputs[i].identifier.len);
    printf(" '%s:%u'", buf, config.inputs[i].bitIndex);
  }

  printf("\n	signals:");
  for (int i = 0; i < config.signalCount; i++) {
    char buf[UINT8_MAX] = {'\0'};
    strncpy(buf, config.signals[i].identifier.location,
            config.signals[i].identifier.len);
    printf(" '%s:%u'", buf, config.signals[i].bitIndex);
  }

  printf("\n	iter_len: %u\n", config.iterLen);
  printf("}\n");
}
