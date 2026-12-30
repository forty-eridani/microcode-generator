#include "Parser.h"

#include <assert.h>
#include <stdio.h>

#define ERROR_TOKEN                                                            \
  (Token) { .type = TOKEN_ERROR }

static const TokenType SyncMap[] = {
    [SYNC_SEMICOLON] = TOKEN_SEMICOLON,
    [SYNC_CLOSE_BRACE] = TOKEN_CLOSE_BRACE,
    [SYNC_IDENTIFIER] = TOKEN_IDENTIFIER,
};

int GetTokenRank(TokenType type) {
  switch (type) {
  case TOKEN_IDENTIFIER:
    return 0;
  case TOKEN_SEMICOLON:
    return 1;
  case TOKEN_CLOSE_BRACE:
    return 2;
  case TOKEN_EOF:
	return 3;
  default:
    return -1;
  }
}

void Syncronize(Parser *parser, SyncToken syncToken, bool consumeSync) {
  assert(syncToken >= SYNC_IDENTIFIER && syncToken <= SYNC_CLOSE_BRACE);

  while (GetTokenRank(Peek(parser).type) < (int)syncToken &&
         Peek(parser).type != TOKEN_EOF) {
    Iterate(parser, NO_SYNC, false, NULL);
  }

  if (Peek(parser).type == SyncMap[syncToken] && consumeSync) {
    Iterate(parser, NO_SYNC, false, NULL);
  }
}

Parser CreateParser(char *source) {
  Tokenizer tokenizer = {
      .source = source,
      .cur = source,
  };

  Parser parser;
  parser.tokenizer = tokenizer;
  parser.isError = false;

  Iterate(&parser, SYNC_CLOSE_BRACE, true, NULL);

  return parser;
}

Token Peek(Parser *parser) {
  assert(parser);

  return parser->nextToken;
}

bool Iterate(Parser *parser, SyncToken syncToken, bool consumeSync,
             Token *token) {
  assert(parser);

  parser->curToken = parser->nextToken;
  parser->nextToken = GetToken(&parser->tokenizer);

  if (parser->nextToken.type == TOKEN_ERROR && syncToken != NO_SYNC) {
    Syncronize(parser, syncToken, consumeSync);
    parser->isError = true;

    return true;
  }

  if (token)
    *token = parser->curToken;

  return false;
}

bool Consume(Parser *parser, TokenType expected, SyncToken syncToken,
             Token *token) {
  assert(parser);

  if (parser->nextToken.type != expected) {
    fprintf(stderr, "[Parser Error Line %u] Expected '%s'.\n",
            parser->nextToken.line, GetTokenString(expected));

    parser->isError = true;
    Syncronize(parser, syncToken, true);

    if (parser->nextToken.type == TOKEN_EOF && token)
      token->type = TOKEN_EOF;

    return true;
  }

  return Iterate(parser, syncToken, true, token);
}
