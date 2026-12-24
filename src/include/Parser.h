#ifndef PARSER_H_
#define PARSER_H_

#include "Token.h"

typedef enum {
  SYNC_SEMICOLON,
  SYNC_CLOSE_BRACE,
  SYNC_IDENTIFIER,
  NO_SYNC,
} SyncToken;

typedef struct {
  Tokenizer tokenizer;
  Token curToken;
  Token nextToken;
  bool isError;
} Parser;

void Syncronize(Parser* parser, SyncToken syncToken);

// On initialization `curToken` is undefined
Parser CreateParser(char *source);

Token Peek(Parser *parser);

bool Iterate(Parser *parser, SyncToken syncType, Token *token);

bool Consume(Parser *parser, TokenType expected, SyncToken syncType,
             Token *token);

#endif
