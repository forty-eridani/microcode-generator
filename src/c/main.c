#include "token.h"

int main() {
	char* str = "if I can't talk, here are my tokens;";
	char* it = str;

	Token token = {.type = TOKEN_IDENTIFIER};

	while ((token = GetToken(str, &it)).type != TOKEN_EOF) {
		PrintToken(token);
		str = it;
	}
}
