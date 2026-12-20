#include "Token.h"

#include <stdio.h>
#include <string.h>

#define MAX_IDENTIFIERS UINT8_MAX
#define MAX_IDENTIFIER_LEN UINT8_MAX
#define MAX_NUM_LENGTH 4
#define NULL_IDENTIFIER                                                        \
  (Identifier) { .location = NULL, .len = 0 }

static Identifier IdentifierTable[MAX_IDENTIFIERS];
static unsigned int NextIdentifierIndex = 0;
static unsigned int Line = 0;

static const char *TokenStringMap[] = {
    [TOKEN_OPEN_BRACE] = "<Token '{'>",
    [TOKEN_CLOSE_BRACE] = "<Token '}'>",
    [TOKEN_OPEN_PAREN] = "<Token '('>",
    [TOKEN_CLOSE_PAREN] = "<Token ')'>",
    [TOKEN_SEMICOLON] = "<Token ';'>",
    [TOKEN_COLON] = "<Token ':'>",
    [TOKEN_EQUAL] = "<Token '='>",
    [TOKEN_NUMBER] = "<Token '{'>",
    [TOKEN_CONFIG] = "<Token '{'>",
    [TOKEN_ROUTINES] = "<Token 'routines'>",
    [TOKEN_OP] = "<Token '{'>",
    [TOKEN_IF] = "<Token 'if'>",
    [TOKEN_ON] = "<Token '{'>",
    [TOKEN_OFF] = "<Token 'off'>",
    [TOKEN_ADDRESS_LEN] = "<Token '{'>",
    [TOKEN_OUTPUT_WIDTH] = "<Token 'output_width'>",
    [TOKEN_OP_LEN] = "<Token 'op_len'>",
    [TOKEN_INPUTS] = "<Token 'inputs'>",
    [TOKEN_SIGNALS] = "<Token 'signals'>",
    [TOKEN_ITER_LEN] = "<Token 'iter_len'>",
    [TOKEN_EOF] = "<Token EOF>",
    [TOKEN_ERROR] = "<Error Token>",
};

static inline char peek(const char *s) {
  if (*s == '\0')
    return *s;

  return *(s + 1);
}

static inline char iterate(char *s) {
  if (*s == '\0')
    return *s;

  return *(++s);
}

static inline char *skipWhitespace(char *s) {
  while (*s != '\0' && (*s == ' ' || *s == '\n')) {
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

  if (strncmp(tokenizer->cur, keywordEnd, len) == 0) {
    tokenizer->cur = end;
    return (Token){.type = type, .line = Line};
  } else {
    if (NextIdentifierIndex >= MAX_IDENTIFIERS) {
      char buf[MAX_IDENTIFIERS] = {'\0'};
      strncpy(buf, tokenizer->cur, len);

      fprintf(stderr,
              "[Token Error Line %u] Identifier '%s' exceeds maximum "
              "identifier amount "
              "of 256.",
              Line, buf);

      tokenizer->cur = end;
      return (Token){.type = TOKEN_ERROR, .line = Line};
    } else if (len > MAX_IDENTIFIER_LEN) {
      fprintf(stderr,
              "[Token Error Line %u] Identifier exceeds maximum "
              "identifier character limit of 256.",
              Line);

      tokenizer->cur = end;
      return (Token){.type = TOKEN_ERROR, .line = Line};
    }

    IdentifierTable[NextIdentifierIndex++] = (Identifier){
        .location = tokenizer->cur,
        .len = len,
    };

    tokenizer->cur = end;
    return (Token){.type = TOKEN_IDENTIFIER,
                   .data = NextIdentifierIndex - 1,
                   .line = Line};
  }
}

static Token matchIdentifier(Tokenizer *tokenizer) {
  char *end = tokenizer->cur;
  while (isAlphaNumeric(peek(end++)))
    ;

  size_t len = end - tokenizer->cur;

  if (NextIdentifierIndex >= MAX_IDENTIFIERS) {
    char buf[MAX_IDENTIFIER_LEN] = {'\0'};
    strncpy(buf, tokenizer->cur, len);

    fprintf(stderr,
            "[Token Error Line %u] Identifier '%s' exceeds maximum identifier "
            "amount "
            "of 256.\n",
            Line, buf);

    tokenizer->cur = end;
    return (Token){.type = TOKEN_ERROR, .line = Line};
  } else if (len > MAX_IDENTIFIER_LEN) {
    fprintf(stderr,
            "[Token Error Line %u] Identifier exceeds maximum "
            "identifier character limit of 256.\n",
            Line);

    tokenizer->cur = end;
    return (Token){.type = TOKEN_ERROR, .line = Line};
  }

  IdentifierTable[NextIdentifierIndex++] = (Identifier){
      .location = tokenizer->cur,
      .len = len,
  };

  tokenizer->cur = end;
  return (Token){.type = TOKEN_IDENTIFIER,
                 .data = {.id = NextIdentifierIndex - 1},
                 .line = Line};
}

Tokenizer CreateTokenizer(char *source) {
  return (Tokenizer){.source = source, .cur = source};
}

Token GetToken(Tokenizer *tokenizer) {
  char *s = skipWhitespace(tokenizer->cur);
  tokenizer->cur = s;

  while (*s != '\0') {
    if (isAlpha(*s) || *s == '_') {
      size_t size;
      Token token;
      char *start = s;

      switch (*(s++)) {
      case 'c':
        token = matchKeyword(tokenizer, "config", TOKEN_CONFIG);
        break;
      case 'r':
        token = matchKeyword(tokenizer, "routines", TOKEN_ROUTINES);
        break;
      case 'o': {
        iterate(s);
        switch (*(s - 1)) {
        case 'n':
          token = matchKeyword(tokenizer, "on", TOKEN_ON);
          break;
        case 'p':
          token = matchKeyword(tokenizer, "op", TOKEN_OP);
          break;
        case 'f':
          token = matchKeyword(tokenizer, "off", TOKEN_OFF);
          break;
        default:
          token = matchIdentifier(tokenizer);
          break;
        }
      }
      case 'i': {
        token = matchKeyword(tokenizer, "if", TOKEN_IF);
        break;
      }
      default: {
        token = matchIdentifier(tokenizer);
        break;
      }
      }

      return token;
    } else if (isNumeric(*s)) {
      char *start = s;
      Token token;

      while (isNumeric(*(s++)))
        ;

      if (s - start > MAX_IDENTIFIER_LEN) {
        printf(
            "[Token Error Line %u] Number exceeded maximum length of 4 digits",
            Line);
        token = (Token){.type = TOKEN_ERROR, .line = Line};
      }

      return token;
    } else {
      char c = *tokenizer->cur++;
      Token token;

      switch (c) {
      case '{':
        token = (Token){.type = TOKEN_OPEN_BRACE};
        break;
      case '}':
        token = (Token){.type = TOKEN_CLOSE_BRACE};
        break;
      case '(':
        token = (Token){.type = TOKEN_OPEN_PAREN};
        break;
      case ')':
        token = (Token){.type = TOKEN_CLOSE_PAREN};
        break;
      case ';':
        token = (Token){.type = TOKEN_SEMICOLON};
        break;
      case ':':
        token = (Token){.type = TOKEN_COLON};
        break;
      case '#':
        while (*tokenizer->cur != '\0' && *tokenizer->cur != '\n')
          tokenizer->cur++;

        return GetToken(tokenizer);
      default: {
        fprintf(stderr, "[Token Error Line %u] Could not parse token '%c'.\n",
                Line, c);
        token = (Token){.type = TOKEN_ERROR};
        break;
      }
      }

      return token;
    }
  }

  return (Token){.type = TOKEN_EOF, .line = Line};
}

void PrintToken(Token token) {
  if (token.type < TOKEN_OPEN_BRACE || token.type > TOKEN_ERROR) {
    printf("<Unknown Token Type '%u'>\n", token.type);
  } else if (token.type == TOKEN_IDENTIFIER) {
    char identifierBuf[MAX_IDENTIFIER_LEN] = {'\0'};
    strncpy(identifierBuf, IdentifierTable[token.data.id].location,
            IdentifierTable[token.data.id].len);
    printf("<Token Identifier, '%s'>\n", identifierBuf);
  } else if (token.type == TOKEN_NUMBER) {
    printf("<Token Number, '%u'>\n", token.data.num);
  } else {
    printf("%s\n", TokenStringMap[token.type]);
  }
}

Identifier GetTokenStringFromId(uint8_t id) {
  if (id >= NextIdentifierIndex) {
    fprintf(stderr,
            "[Token Error Line %u] Attempting to retrieve identifier from id "
            "'%u' that "
            "is out of bounds.\n",
            Line, id);
    return NULL_IDENTIFIER;
  }

  return IdentifierTable[id];
}

Identifier GetTokenStringFromToken(Token token) {
  if (token.type != TOKEN_IDENTIFIER) {
    fprintf(stderr,
            "[Token Error Line %u] Token of type '%u' is not an identifier.\n",
            Line, token.type);
    return NULL_IDENTIFIER;
  }

  return GetTokenStringFromId(token.data.id);
}
