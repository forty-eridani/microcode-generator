#ifndef TOKEN_H_
#define TOKEN_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum {
  // Pairs
  TOKEN_OPEN_BRACE = 1,
  TOKEN_CLOSE_BRACE,
  TOKEN_OPEN_PAREN,
  TOKEN_CLOSE_PAREN,

  // Single character
  TOKEN_SEMICOLON,
  TOKEN_COLON,
  TOKEN_EQUAL,

  // Values
  TOKEN_IDENTIFIER,
  TOKEN_NUMBER,

  // Keywords
  TOKEN_CONFIG,
  TOKEN_ROUTINES,
  TOKEN_OP,
  TOKEN_IF,
  TOKEN_ON,
  TOKEN_OFF,

  // Config values
  TOKEN_ADDRESS_LEN,
  TOKEN_OUTPUT_WIDTH,
  TOKEN_OP_LEN,
  TOKEN_INPUTS,
  TOKEN_SIGNALS,
  TOKEN_ITER_LEN,

  // End/Error token
  TOKEN_EOF,
  TOKEN_ERROR,
} TokenType;

typedef struct {
  TokenType type;
  uint16_t line; // Line number
  union {
    uint8_t num;
    uint8_t id; // For the table of identifiers
    bool boolean;
  } data;
} Token;

typedef struct {
  const char *location;
  uint8_t len;
} Identifier;

// Start is the start of the string, and will be set to point to the first
// character of the string to be processed
Token GetToken(char *start, char **end);

// Prints the token to stdout
void PrintToken(Token token);

// Gets the identifier address from the token. Returns null if token is not an
// identifier
const char *GetTokenString(Token token);

#endif
