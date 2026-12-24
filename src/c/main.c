#include "ConfigParser.h"

#include <stdio.h>
#include <string.h>

int main() {
  char *str = "{ address_len = 4; output_width = 1; op_len = 3; inputs = "
              "interupt:3; signals = doo:3 iter_len = 3; } ";

  Parser p = CreateParser(str);
  Config config = ParseConfig(&p);

  PrintConfig(config);

  //  Parser p = CreateParser(str);
  //  Token token = Peek(&p);
  //
  //  int i = 0;
  //  while (token.type != TOKEN_EOF) {
  //    if (i % 4 != 0) {
  //      Iterate(&p, SYNC_SEMICOLON, &token);
  //    } else {
  //      Consume(&p, TOKEN_SEMICOLON, SYNC_SEMICOLON, &token);
  //    }
  //
  //    PrintToken(token);
  // i++;
  //  }

  // Tokenizer tkr = CreateTokenizer(str);
  // Token tkn;
  //
  // while ((tkn = GetToken(&tkr)).type != TOKEN_EOF) {
  // 	PrintToken(tkn);
  // }
}
