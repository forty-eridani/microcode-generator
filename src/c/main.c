#include "Token.h"

#include <stdlib.h>
#include <stdio.h>

int main() {
	char* str = "if I can't talk # Here is a sneaky comment, \nhere are my tokens;";

	Tokenizer tokenizer = CreateTokenizer(str);
	Token token;

	while ((token = GetToken(&tokenizer)).type != TOKEN_EOF) {
		PrintToken(token);
	}
}
