#ifndef PARSER_H_
#define PARSER_H_

#include "Token.h"

typedef enum {
  SYNC_IDENTIFIER = 0,
  SYNC_SEMICOLON = 1,
  SYNC_CLOSE_BRACE = 2,
  NO_SYNC = 3,
} SyncToken;

typedef struct {
  Tokenizer tokenizer;
  Token curToken;
  Token nextToken;
  bool isError;
} Parser;

void Syncronize(Parser *parser, SyncToken syncToken);

// On initialization `curToken` is undefined
Parser CreateParser(char *source);

Token Peek(Parser *parser);

bool Iterate(Parser *parser, SyncToken syncToken, Token *token);

bool Consume(Parser *parser, TokenType tokenType, SyncToken syncToken,
             Token *token);

#endif
