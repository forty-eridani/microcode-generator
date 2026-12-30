#ifndef PARSER_H_
#define PARSER_H_

#include <stdbool.h>

#include "Token.h"

typedef enum {
  SYNC_IDENTIFIER = 0,
  SYNC_SEMICOLON = 1,
  SYNC_CLOSE_BRACE = 2,
  SYNC_EOF = 3,
  NO_SYNC = 4,
} SyncToken;

typedef struct {
  Tokenizer tokenizer;
  Token curToken;
  Token nextToken;
  bool isError;
} Parser;

void Syncronize(Parser *parser, SyncToken syncToken, bool consumeSync);

int GetTokenRank(TokenType type);

// On initialization `curToken` is undefined
Parser CreateParser(char *source);

Token Peek(Parser *parser);

bool Iterate(Parser *parser, SyncToken syncToken, bool consumeSync,
             Token *token);

bool Consume(Parser *parser, TokenType tokenType, SyncToken syncToken,
             Token *token);

Tokenizer* GetTokenizer(Parser* parser);

#endif
