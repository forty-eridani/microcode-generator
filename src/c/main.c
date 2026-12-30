#include "RoutinesParser.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void printBinary(uint32_t value, size_t bitsToPrint) {
  char buf[33] = {'\0'};
  for (int i = 0; i < bitsToPrint; i++) {
    buf[bitsToPrint - i - 1] = (value >> i) % 2 == 0 ? '0' : '1';
  }

  printf("0b%s", buf);
}

int main() {
  char *str =
      "{ address_len = 8; output_width = 8; op_len = 2; inputs = interupt:3; "
      "signals = we:0; iter_len = 3; } { op 0 { we:off; we:on; } }";

  Parser p = CreateParser(str);
  Config config = ParseConfig(&p);

  PrintConfig(config);
  printf("Empty inputs: ");
  printBinary(config.emtpyInputs, 8);
  printf("\n");

  HexData data = GetHexData(&p, config);

  //  for (int i = 0; i < 256; i++) {
  //    printf("Address: ");
  //    printBinary(i, 8);
  //    printf(", Signal: ");
  //    printBinary(data.bytes[i], 8);
  // printf("\n");
  //  }

  FreeHexData(&data);

  // Parser p = CreateParser(str);
  // Token token = Peek(&p);
  //
  // int i = 0;
  // while (token.type != TOKEN_EOF) {
  //   if (i % 4 != 0) {
  //     Iterate(&p, SYNC_SEMICOLON, &token);
  //   } else {
  //     Consume(&p, TOKEN_SEMICOLON, SYNC_SEMICOLON, &token);
  //   }
  //
  //   PrintToken(token);
  //   i++;
  // }

  // Tokenizer tkr = CreateTokenizer(str);
  // Token tkn;
  //
  // while ((tkn = GetToken(&tkr)).type != TOKEN_EOF) {
  // 	PrintToken(tkn);
  // }
}
