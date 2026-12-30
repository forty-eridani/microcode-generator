#ifndef TOKEN_H_
#define TOKEN_H_

#include <stdbool.h>
#include <stdint.h>

#define MAX_IDENTIFIERS UINT8_MAX
#define MAX_IDENTIFIER_LEN UINT8_MAX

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

  // For signaling when using tokens, can never really be used
  TOKEN_SENTINEL,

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

typedef struct {
  const char *source;
  char *cur;

  int line;
  Identifier identifierTable[MAX_IDENTIFIERS];
  unsigned int nextIdentifierIndex;
} Tokenizer;

Tokenizer CreateTokenizer(char *source);

// Start is the start of the string, and will be set to point to the first
// character of the string to be processed
Token GetToken(Tokenizer *tokenizer);

// Prints the token to stdout
void PrintToken(Tokenizer* tokenizer, Token token);

// Gets the identifier from the id of an identifier token. Returns an empty
// identifier if there is no token at the given index
Identifier GetIdentifierStringFromId(Tokenizer *tokenizer, uint8_t id);

// Gets the identifier from a token. Returns an empty identifier if
// token is not an identifier or if the index inside of the token is out of
// bounds.
Identifier GetIdentifierStringFromToken(Tokenizer *tokenizer, Token token);

// Returns the token as a string
const char *GetTokenString(TokenType type);

// Places the identifier string into a buffer
bool CopyIdentifierString(char *dest, Identifier identifier);

#endif
