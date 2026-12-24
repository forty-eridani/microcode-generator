#include "Parser.h"

#include <assert.h>
#include <stdio.h>

#define ERROR_TOKEN                                                            \
  (Token) { .type = TOKEN_ERROR }

static const TokenType SyncMap[NO_SYNC] = {
    [SYNC_SEMICOLON] = TOKEN_SEMICOLON,
    [SYNC_CLOSE_BRACE] = TOKEN_CLOSE_BRACE,
    [SYNC_IDENTIFIER] = TOKEN_IDENTIFIER,
};

void Syncronize(Parser *parser, SyncToken syncToken) {
  assert(syncToken >= SYNC_SEMICOLON && syncToken <= SYNC_IDENTIFIER);

  TokenType syncTo = SyncMap[syncToken];

  Token token;
  Iterate(parser, NO_SYNC, &token);
  while (token.type != syncTo && token.type != TOKEN_EOF)
    Iterate(parser, NO_SYNC, &token);
}

Parser CreateParser(char *source) {
  Tokenizer tokenizer = {
      .source = source,
      .cur = source,
  };

  Parser parser;
  parser.tokenizer = tokenizer;
  parser.isError = false;

  Iterate(&parser, SYNC_CLOSE_BRACE, NULL);

  return parser;
}

Token Peek(Parser *parser) {
  assert(parser);

  return parser->nextToken;
}

bool Iterate(Parser *parser, SyncToken syncType, Token *token) {
  assert(parser);

  parser->curToken = parser->nextToken;
  parser->nextToken = GetToken(&parser->tokenizer);

  if (parser->nextToken.type == TOKEN_ERROR && syncType != NO_SYNC) {
    Syncronize(parser, syncType);
    parser->isError = true;

    return true;
  }

  if (token)
    *token = parser->curToken;

  return false;
}

bool Consume(Parser *parser, TokenType expected, SyncToken syncType,
             Token *token) {
  assert(parser);

  if (parser->nextToken.type != expected) {
    fprintf(stderr, "[Parser Error Line %u] Expected '%s'.\n",
            parser->nextToken.line, GetTokenString(expected));

    parser->isError = true;
    Syncronize(parser, syncType);

    if (parser->nextToken.type == TOKEN_EOF && token)
      token->type = TOKEN_EOF;

    return true;
  }

  return Iterate(parser, syncType, token);
}
