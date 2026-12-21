#include "ConfigParser.h"

#include <stdlib.h>
#include <stdio.h>

int main() {
	char* str = " { address_len = 4; output_width = 1; op_len = 3; inputs = interupt:3; signals = pc_we:0; iter_len = 3 }";

	Parser p = CreateParser(str);
	Config cfg = ParseConfig(&p);

	PrintConfig(cfg);
	
	// Tokenizer tkr = CreateTokenizer(str);
	// Token tkn;
	//
	// while ((tkn = GetToken(&tkr)).type != TOKEN_EOF) {
	// 	PrintToken(tkn);
	// }
}
