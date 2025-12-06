#include "lex.h"
#include "yacc.tab.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

struct TokenData* arr;
int tokenNumber = 0;

int doLexScan()
{
	arr = malloc(sizeof(struct TokenData));
	do {
		struct TokenData data = getNextToken(); // возвращает заполненную структуру с данными токена
												
		if (!data.tokenType) { // выход из лексического анализатора если достигли конца строки
			break;
		}
		if (data.tokenType == ERROR_TOKEN_TYPE) {
			printf("Lexical analyze error\n");
			return 1;
		}
		arr[tokenNumber] = data; // добавление структуры токена в массив
		tokenNumber++;
		arr = realloc(arr, (tokenNumber + 1) * sizeof(struct TokenData));
	} while (1); // цикл выполняется до тех пор, пока не будет разобрана вся строка

	printf("Tokens: ["); // вывод заполненного массива
	for (int i = 0; i < tokenNumber; i++) 
	{
		struct TokenData data = arr[i];
		printf("{%s", data.typeName);
		if (!strcmp(data.typeName, "NUMBER")) {
			printf(": %s", data.value);
		}
		printf("}");
		if (i != tokenNumber - 1) {
			printf(", ");
		}
	}
	printf("]\n");
	return 0;
}

int offset = 0;

int yylex()
{
	if (offset >= tokenNumber) {
		return 0; // EOF
	}
	struct TokenData data = arr[offset++];
	yylval.node.typeReg = NT_TOKEN_GENERIC;
	yylval.node.tag1 = TAG_ATOM;
	memset(yylval.node.data.at, 0, sizeof(yylval.node.data.at));
	strncpy(yylval.node.data.at, data.value, sizeof(yylval.node.data.at) - 1);
	return data.tokenType;
}