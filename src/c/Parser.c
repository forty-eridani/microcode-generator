#include "Parser.h"

#include <stdio.h>

Parser CreateParser(char *source) {
  Tokenizer tokenizer = {
      .source = source,
      .cur = source,
  };

  return (Parser){
      .tokenizer = tokenizer,
      .nextToken = GetToken(&tokenizer),
	  .isError = false,
  };
}

Token Peek(Parser *parser) { return parser->nextToken; }

Token GetCurrent(Parser *parser) { return parser->curToken; }

Token Iterate(Parser *parser) {
  parser->curToken = parser->nextToken;
  parser->nextToken = GetToken(&parser->tokenizer);

  return parser->curToken;
}

Token Consume(Parser *parser, TokenType expected) {
  if (parser->nextToken.type != expected) {
    fprintf(stderr, "[Parser Error Line %u] Expected '%s'.\n",
            parser->nextToken.line, GetTokenString(parser->nextToken.type));
	parser->isError = true;
  }

  return Iterate(parser);
}
