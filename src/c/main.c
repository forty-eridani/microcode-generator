#include "ConfigParser.h"
#include "RoutinesParser.h"

int main() {
  char *str =
      " { address_len = 4; output_width = 1; op_len = 3; inputs = interupt:3 "
      "reg_we:2; signals = pc_we:0; iter_len = 3 } \n { op 1 { pc_we:0; } }";

  Parser p = CreateParser(str);
  Config cfg = ParseConfig(&p);

  PrintConfig(cfg);

  HexData data = GetHexData(&p, cfg);
  FreeHexData(&data);

  // Tokenizer tkr = CreateTokenizer(str);
  // Token tkn;
  //
  // while ((tkn = GetToken(&tkr)).type != TOKEN_EOF) {
  // 	PrintToken(tkn);
  // }
}
