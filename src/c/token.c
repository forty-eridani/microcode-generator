#include "token.h"

#include <stdio.h>
#include <string.h>

#define MAX_IDENTIFIERS UINT8_MAX
#define MAX_IDENTIFIER_LEN UINT8_MAX
#define MAX_NUM_LENGTH 4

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

static Token matchKeyword(char *s, const char *keywordEnd, TokenType type,
                          size_t *size) {
  char *end = s;
  size_t prefixSize = strlen(keywordEnd);

  while (isAlphaNumeric(peek(end++)))
    ;

  size_t len = end - s;
  *size = len;

  if (strncmp(s, keywordEnd, len) == 0)
    return (Token){.type = type, .line = Line};
  else {
    if (NextIdentifierIndex >= MAX_IDENTIFIERS) {
      char buf[MAX_IDENTIFIERS] = {'\0'};
      strncpy(buf, s, len);

      fprintf(stderr,
              "[Token Error] Identifier '%s' exceeds maximum identifier amount "
              "of 256.",
              buf);
      return (Token){.type = TOKEN_ERROR, .line = Line};
    } else if (len > MAX_IDENTIFIER_LEN) {
      fprintf(stderr,
              "[Token Error] Identifier at line '%u' exceeds maximum "
              "identifier character limit of 256.",
              Line);
      return (Token){.type = TOKEN_ERROR, .line = Line};
    }

    IdentifierTable[NextIdentifierIndex++] = (Identifier){
        .location = s,
        .len = len,
    };

    return (Token){.type = TOKEN_IDENTIFIER,
                   .data = NextIdentifierIndex - 1,
                   .line = Line};
  }
}

static Token matchIdentifier(char *s, size_t *size) {
  char *end = s;
  while (isAlphaNumeric(peek(end++)))
    ;

  size_t len = end - s;
  *size = len;
  if (NextIdentifierIndex >= MAX_IDENTIFIERS) {
    char buf[MAX_IDENTIFIERS] = {'\0'};
    strncpy(buf, s, len);

    fprintf(stderr,
            "[Token Error] Identifier '%s' exceeds maximum identifier amount "
            "of 256.",
            buf);
    return (Token){.type = TOKEN_ERROR, .line = Line};
  } else if (len > MAX_IDENTIFIER_LEN) {
    fprintf(stderr,
            "[Token Error] Identifier at line '%u' exceeds maximum "
            "identifier character limit of 256.",
            Line);
    return (Token){.type = TOKEN_ERROR, .line = Line};
  }

  IdentifierTable[NextIdentifierIndex++] = (Identifier){
      .location = s,
      .len = len,
  };

  return (Token){.type = TOKEN_IDENTIFIER,
                 .data = {.id = NextIdentifierIndex - 1},
                 .line = Line};
}

Token GetToken(char *s, char **end) {
  s = skipWhitespace(s);

  while (*s != '\0') {
    if (isAlpha(*s) || *s == '_') {
      size_t size;
      Token token;
      char *start = s;

      switch (*(s++)) {
      case 'c':
        token = matchKeyword(s - 1, "config", TOKEN_CONFIG, &size);
		break;
      case 'r':
        token = matchKeyword(s - 1, "routines", TOKEN_ROUTINES, &size);
		break;
      case 'o': {
        iterate(s);
        switch (*(s - 1)) {
        case 'n':
          token = matchKeyword(s - 2, "on", TOKEN_ON, &size);
          break;
        case 'p':
          token = matchKeyword(s - 2, "op", TOKEN_OP, &size);
          break;
        case 'f':
          token = matchKeyword(s - 2, "off", TOKEN_OFF, &size);
          break;
        default:
          token = matchIdentifier(s - 2, &size);
          break;
        }
      }
      case 'i': {
        token = matchKeyword(s - 1, "if", TOKEN_IF, &size);
        break;
      }
      default: {
        token = matchIdentifier(s - 1, &size);
        break;
      }
      }

      *end = start + size;
      return token;
    } else if (isNumeric(*s)) {
      char *start = s;
      Token token;

      while (isNumeric(*(s++)))
        ;

      if (s - start > MAX_IDENTIFIER_LEN) {
        printf("[Token Error] Number exceeded maximum length of 4 digits");
        token = (Token){.type = TOKEN_ERROR, .line = Line};
      }

      *end = s;
      return token;
    } else {
      char c = *(s++);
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
      default: {
        fprintf(stderr, "[Token Error] Could not parse token '%c'.", c);
        token = (Token){.type = TOKEN_ERROR};
        break;
      }
      }

      *end = s;
      return token;
    }
  }

  *end = s;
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
