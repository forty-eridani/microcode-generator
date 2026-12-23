#include "ConfigParser.h"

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

static uint8_t ParseAssignment(Parser *parser) {
  Consume(parser, TOKEN_EQUAL);

  Token number = Consume(parser, TOKEN_NUMBER);
  return number.data.num;
}

Config ParseConfig(Parser *parser) {
  Consume(parser, TOKEN_OPEN_BRACE);

  bool filledAddressLen = false;
  bool filledOutputWidth = false;
  bool filledOpLen = false;
  bool filledInputs = false;
  bool filledSignals = false;
  bool filledIterLen = false;

  Config config;

  while (Peek(parser).type != TOKEN_CLOSE_BRACE) {
    Token token = Iterate(parser);

    if (token.type == TOKEN_ADDRESS_LEN) {
      if (filledAddressLen) {
        fprintf(stderr,
                "[Config Warning Line %u] Duplicate 'address_len' parameter, "
                "using last one.\n",
                token.line);
      }

      config.addressLen = ParseAssignment(parser);
      filledAddressLen = true;
    } else if (token.type == TOKEN_OUTPUT_WIDTH) {
      if (filledOutputWidth) {
        fprintf(stderr,
                "[Config Warning Line %u] Duplicate 'output_width' parameter, "
                "using last one.\n",
                token.line);
      }

      config.outputWidth = ParseAssignment(parser);
      filledOutputWidth = true;
    } else if (token.type == TOKEN_OP_LEN) {
      if (filledOpLen) {
        fprintf(stderr,
                "[Config Warning Line %u] Duplicate 'op_len' parameter, "
                "using last one.\n",
                token.line);
      }

      config.opLen = ParseAssignment(parser);
      filledOpLen = true;
    } else if (token.type == TOKEN_INPUTS) {
      config.inputCount = 0;
      if (filledInputs) {
        fprintf(stderr,
                "[Config Warning Line %u] Duplicate 'inputs' parameter, "
                "using last one.\n",
                token.line);
      }

      Consume(parser, TOKEN_EQUAL);

      while (Peek(parser).type != TOKEN_SEMICOLON) {
        Token inputIdentifier = Consume(parser, TOKEN_IDENTIFIER);
        Consume(parser, TOKEN_COLON);
        Token bitIndex = Consume(parser, TOKEN_NUMBER);

        if (inputIdentifier.type != TOKEN_ERROR &&
            bitIndex.type != TOKEN_ERROR) {
          config.inputs[config.inputCount++] = (Input){
              .bitIndex = bitIndex.data.num,
              .identifier = GetIdentifierStringFromToken(inputIdentifier)};
        }
      }

      filledInputs = true;
    } else if (token.type == TOKEN_SIGNALS) {
      config.signalCount = 0;
      if (filledSignals) {
        fprintf(stderr,
                "[Config Warning Line %u] Duplicate 'signals' parameter, "
                "using latest one.\n",
                token.line);
      }

      Consume(parser, TOKEN_EQUAL);

      while (Peek(parser).type != TOKEN_SEMICOLON) {
        Token signalIdentifier = Consume(parser, TOKEN_IDENTIFIER);
        Consume(parser, TOKEN_COLON);
        Token bitIndex = Consume(parser, TOKEN_NUMBER);

        if (signalIdentifier.type != TOKEN_ERROR &&
            bitIndex.type != TOKEN_ERROR) {
          config.signals[config.signalCount++] = (Signal){
              .bitIndex = bitIndex.data.num,
              .identifier = GetIdentifierStringFromToken(signalIdentifier)};
        }
      }

      filledSignals = true;
    } else if (token.type == TOKEN_ITER_LEN) {
      if (filledIterLen) {
        fprintf(stderr,
                "[Config Warning Line %u] Duplicate 'iter_len' parameter, "
                "using latest one.\n",
                token.line);
      }

      config.iterLen = ParseAssignment(parser);
      filledIterLen = true;
    }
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

  if (missingConfig) {
    fprintf(stderr,
            "[Config Error] Config does not contain these parameters: %s.\n",
            missingParameters);
    parser->isError = true;
  }

  Consume(parser, TOKEN_CLOSE_BRACE);

  return config;
}

Input GetInput(Config config, Identifier identifier) {
  for (int i = 0; i < config.inputCount; i++) {
    size_t cmpSize = identifier.len > config.inputs[i].identifier.len;
    if (strncmp(config.inputs[i].identifier.location, identifier.location,
                cmpSize) == 0)
      return config.inputs[i];
  }

  return NULL_INPUT;
}

Signal GetSignal(Config config, Identifier identifier) {
  for (int i = 0; i < config.signalCount; i++) {
    size_t cmpSize = identifier.len > config.signals[i].identifier.len;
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
