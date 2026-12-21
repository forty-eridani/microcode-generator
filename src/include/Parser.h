#ifndef PARSER_H_
#define PARSER_H_

#include "Token.h"

typedef struct {
  Tokenizer tokenizer;
  Token curToken;
  Token nextToken;
  bool isError;
} Parser;

// On initialization, `curToken` is undefined
Parser CreateParser(char *source);

Token Peek(Parser *parser);

Token GetCurrent(Parser *parser);

Token Iterate(Parser *parser);

Token Consume(Parser *parser, TokenType expected);

#endif
