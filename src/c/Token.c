#include "Token.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NUM_LENGTH 3
#define NULL_IDENTIFIER                                                        \
  (Identifier) { .location = NULL, .len = 0 }
#define UNKNOWN_TOKEN_INDEX TOKEN_ERROR + 1

static const char *TokenStringMap[] = {
    [TOKEN_OPEN_BRACE] = "<Token '{'>",
    [TOKEN_CLOSE_BRACE] = "<Token '}'>",
    [TOKEN_OPEN_PAREN] = "<Token '('>",
    [TOKEN_CLOSE_PAREN] = "<Token ')'>",
    [TOKEN_SEMICOLON] = "<Token ';'>",
    [TOKEN_COLON] = "<Token ':'>",
    [TOKEN_EQUAL] = "<Token '='>",
    [TOKEN_CONFIG] = "<Token 'config'>",
    [TOKEN_ROUTINES] = "<Token 'routines'>",
    [TOKEN_OP] = "<Token 'op'>",
    [TOKEN_IF] = "<Token 'if'>",
    [TOKEN_ON] = "<Token 'on'>",
    [TOKEN_OFF] = "<Token 'off'>",
    [TOKEN_ADDRESS_LEN] = "<Token 'address_len'>",
    [TOKEN_OUTPUT_WIDTH] = "<Token 'output_width'>",
    [TOKEN_OP_LEN] = "<Token 'op_len'>",
    [TOKEN_INPUTS] = "<Token 'inputs'>",
    [TOKEN_SIGNALS] = "<Token 'signals'>",
    [TOKEN_ITER_LEN] = "<Token 'iter_len'>",
    [TOKEN_IDENTIFIER] = "<Token Identifier>",
    [TOKEN_NUMBER] = "<Token Number>",
    [TOKEN_EOF] = "<Token EOF>",
    [TOKEN_ERROR] = "<Error Token>",
    [UNKNOWN_TOKEN_INDEX] = "Unknown",
};

static inline char peek(const char *s) {
  if (*s == '\0')
    return *s;

  return *(s + 1);
}

static inline char iterate(char **s) {
  if (**s == '\0')
    return **s;

  return *(++(*s));
}

static inline char *skipWhitespace(char *s) {
  while (*s == ' ') {
    s++;
  }

  return s;
}

static inline bool isAlpha(char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static inline bool isNumeric(char c) { return c >= '0' && c <= '9'; }

static inline bool isAlphaNumeric(char c) {
  return isAlpha(c) || isNumeric(c) || c == '_';
}

static Token matchKeyword(Tokenizer *tokenizer, const char *keywordEnd,
                          TokenType type) {
  char *end = tokenizer->cur;
  size_t prefixSize = strlen(keywordEnd);

  while (isAlphaNumeric(peek(end++)))
    ;

  size_t len = end - tokenizer->cur;

  if (len == strlen(keywordEnd) &&
      strncmp(tokenizer->cur, keywordEnd, len) == 0) {
    tokenizer->cur = end;
    return (Token){.type = type, .line = tokenizer->line};
  } else {
    if (tokenizer->nextIdentifierIndex >= MAX_IDENTIFIERS) {
      char buf[MAX_IDENTIFIERS] = {'\0'};
      strncpy(buf, tokenizer->cur, len);

      fprintf(
          stderr,
          "[Token Error tokenizer->line %u] Identifier '%s' exceeds maximum "
          "identifier amount of 256.",
          tokenizer->line, buf);

      tokenizer->cur = end;
      return (Token){
          .type = TOKEN_ERROR, .line = tokenizer->line, .data = {.num = 0}};
    } else if (len > MAX_IDENTIFIER_LEN) {
      fprintf(stderr,
              "[Token Error tokenizer->line %u] Identifier exceeds maximum "
              "identifier character limit of 256.",
              tokenizer->line);

      tokenizer->cur = end;
      return (Token){
          .type = TOKEN_ERROR, .line = tokenizer->line, .data = {.num = 0}};
    }

    tokenizer->identifierTable[tokenizer->nextIdentifierIndex++] = (Identifier){
        .location = tokenizer->cur,
        .len = len,
    };

    tokenizer->cur = end;
    return (Token){.type = TOKEN_IDENTIFIER,
                   .data = tokenizer->nextIdentifierIndex - 1,
                   .line = tokenizer->line};
  }
}

static Token matchIdentifier(Tokenizer *tokenizer) {
  char *end = tokenizer->cur;
  while (isAlphaNumeric(peek(end++)))
    ;

  size_t len = end - tokenizer->cur;

  if (tokenizer->nextIdentifierIndex >= MAX_IDENTIFIERS) {
    char buf[MAX_IDENTIFIER_LEN] = {'\0'};
    strncpy(buf, tokenizer->cur, len);

    fprintf(stderr,
            "[Token Error Line %u] Identifier '%s' exceeds maximum identifier "
            "amount "
            "of 256.\n",
            tokenizer->line, buf);

    tokenizer->cur = end;
    return (Token){
        .type = TOKEN_ERROR, .line = tokenizer->line, .data = {.num = 0}};
  } else if (len > MAX_IDENTIFIER_LEN) {
    fprintf(stderr,
            "[Token Error Line %u] Identifier exceeds maximum "
            "identifier character limit of 256.\n",
            tokenizer->line);

    tokenizer->cur = end;
    return (Token){
        .type = TOKEN_ERROR, .line = tokenizer->line, .data = {.num = 0}};
  }

  tokenizer->identifierTable[tokenizer->nextIdentifierIndex++] = (Identifier){
      .location = tokenizer->cur,
      .len = len,
  };

  tokenizer->cur = end;
  return (Token){.type = TOKEN_IDENTIFIER,
                 .data = {.id = tokenizer->nextIdentifierIndex - 1},
                 .line = tokenizer->line};
}

Tokenizer CreateTokenizer(char *source) {
  return (Tokenizer){.source = source, .cur = source, .line = 1, .nextIdentifierIndex = 0};
}

Token GetToken(Tokenizer *tokenizer) {
  char *s = skipWhitespace(tokenizer->cur);
  tokenizer->cur = s;

  while (*s != '\0') {
    if (isAlpha(*s) || *s == '_') {
      size_t size;
      Token token;

      switch (*s) {
      case 'c':
        token = matchKeyword(tokenizer, "config", TOKEN_CONFIG);
        break;
      case 'r':
        token = matchKeyword(tokenizer, "routines", TOKEN_ROUTINES);
        break;
      case 'o': {
        switch (iterate(&s)) {
        case 'n':
          token = matchKeyword(tokenizer, "on", TOKEN_ON);
          break;
        case 'p': {
          switch (iterate(&s)) {
          case '_':
            token = matchKeyword(tokenizer, "op_len", TOKEN_OP_LEN);
            break;
          default:
            token = matchKeyword(tokenizer, "op", TOKEN_OP);
            break;
          }

          break;
        }
        case 'f':
          token = matchKeyword(tokenizer, "off", TOKEN_OFF);
          break;
        case 'u':
          token = matchKeyword(tokenizer, "output_width", TOKEN_OUTPUT_WIDTH);
          break;
        default:
          token = matchIdentifier(tokenizer);
          break;
        }

        break;
      }
      case 'a':
        token = matchKeyword(tokenizer, "address_len", TOKEN_ADDRESS_LEN);
        break;
      case 'i': {
        switch (iterate(&s)) {
        case 'f':
          token = matchKeyword(tokenizer, "if", TOKEN_IF);
          break;
        case 't':
          token = matchKeyword(tokenizer, "iter_len", TOKEN_ITER_LEN);
          break;
        case 'n':
          token = matchKeyword(tokenizer, "inputs", TOKEN_INPUTS);
          break;
        default:
          token = matchIdentifier(tokenizer);
          break;
        }
        break;
      }
      case 's':
        token = matchKeyword(tokenizer, "signals", TOKEN_SIGNALS);
        break;
      default: {
        token = matchIdentifier(tokenizer);
        break;
      }
      }

      return token;
    } else if (isNumeric(*s)) {
      char *end = s;
      Token token;

      while (isNumeric(peek(end++)))
        ;

      if (end - s > MAX_NUM_LENGTH) {
        fprintf(stderr,
                "[Token Error tokenizer->line %u] Number of length %lu "
                "exceeded maximum "
                "length of %u digits.\n",
                tokenizer->line, end - tokenizer->cur, MAX_NUM_LENGTH);

        tokenizer->cur = end;
        return (Token){
            .type = TOKEN_ERROR, .line = tokenizer->line, .data = {.num = 0}};
      }

      char buf[MAX_NUM_LENGTH + 1] = {'\0'};
      strncpy(buf, s, end - s);

      token = (Token){
          .line = tokenizer->line,
          .type = TOKEN_NUMBER,
          .data = {.num = atoi(buf)},
      };

      tokenizer->cur = end;
      return token;
    } else {
      char c = *(tokenizer->cur++);
      Token token;

      switch (c) {
      case '{':
        token = (Token){.type = TOKEN_OPEN_BRACE, .line = tokenizer->line};
        break;
      case '}':
        token = (Token){.type = TOKEN_CLOSE_BRACE, .line = tokenizer->line};
        break;
      case '(':
        token = (Token){.type = TOKEN_OPEN_PAREN, .line = tokenizer->line};
        break;
      case ')':
        token = (Token){.type = TOKEN_CLOSE_PAREN, .line = tokenizer->line};
        break;
      case ';':
        token = (Token){.type = TOKEN_SEMICOLON, .line = tokenizer->line};
        break;
      case ':':
        token = (Token){.type = TOKEN_COLON, .line = tokenizer->line};
        break;
      case '#':
        while (*tokenizer->cur != '\0' && *tokenizer->cur != '\n')
          tokenizer->cur++;

        return GetToken(tokenizer);
      case '=':
        token = (Token){.type = TOKEN_EQUAL, .line = tokenizer->line};
        break;
      case '\n':
        tokenizer->line++;
        tokenizer->cur++;

        return GetToken(tokenizer);
      default: {
        fprintf(
            stderr,
            "[Token Error tokenizer->line %u] Could not parse token '%c'.\n",
            tokenizer->line, c);
        token = (Token){
            .type = TOKEN_ERROR, .line = tokenizer->line, .data = {.num = 0}};
        break;
      }
      }

      return token;
    }
  }

  return (Token){.type = TOKEN_EOF, .line = tokenizer->line};
}

void PrintToken(Tokenizer *tokenizer, Token token) {
  if (token.type < TOKEN_OPEN_BRACE || token.type > TOKEN_ERROR) {
    printf("<Unknown Token Type '%u'>\n", token.type);
  } else if (token.type == TOKEN_IDENTIFIER) {
    char identifierBuf[MAX_IDENTIFIER_LEN] = {'\0'};
    strncpy(identifierBuf, tokenizer->identifierTable[token.data.id].location,
            tokenizer->identifierTable[token.data.id].len);
    printf("<Token Identifier, '%s'>\n", identifierBuf);
  } else if (token.type == TOKEN_NUMBER) {
    printf("<Token Number, '%u'>\n", token.data.num);
  } else {
    printf("%s\n", TokenStringMap[token.type]);
  }
}

Identifier GetIdentifierStringFromId(Tokenizer *tokenizer, uint8_t id) {
  if (id >= tokenizer->nextIdentifierIndex) {
    fprintf(stderr,
            "[Token Error Line %u] Attempting to retrieve identifier from id "
            "'%u' that "
            "is out of bounds.\n",
            tokenizer->line, id);
    return NULL_IDENTIFIER;
  }

  return tokenizer->identifierTable[id];
}

Identifier GetIdentifierStringFromToken(Tokenizer *tokenizer, Token token) {
  if (token.type != TOKEN_IDENTIFIER) {
    fprintf(stderr,
            "[Token Error token.line %u] Token of type '%u' is not an "
            "identifier.\n",
            token.line, token.type);
    return NULL_IDENTIFIER;
  }

  return GetIdentifierStringFromId(tokenizer, token.data.id);
}

const char *GetTokenString(TokenType type) {
  if (type > TOKEN_ERROR)
    return TokenStringMap[UNKNOWN_TOKEN_INDEX];

  return TokenStringMap[type];
}

bool CopyIdentifierString(char *dest, Identifier identifier) {
  if (identifier.location == NULL)
    return true; // uh oh

  strncpy(dest, identifier.location, identifier.len);
  return true;
}
