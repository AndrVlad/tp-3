%{
#include <stdio.h>
#include <malloc.h>
#include <string.h>
#include "yacc.tab.h"
#include "lex.h"
#pragma warning(disable:4996)
#define processTerm(NAME, LIT_NAME) strcpy(tokenTypeName, LIT_NAME);return NAME;

char tokenTypeName[20];
int hasError = 0;

%}
DIGIT [0-9]
INTEGER "-"?{DIGIT}+
ALPHA [_a-zA-Z]
ALPHA_DIGIT {ALPHA}|{DIGIT}
IDENTIFIER {ALPHA}{ALPHA_DIGIT}*
%%
"QUOTE" { processTerm(QUOTE, "QUOTE");}
"CAR" { processTerm(CAR, "CAR"); }
"CDR" { processTerm(CDR, "CDR"); }
"CONS" { processTerm(CONS, "CONS"); }
"ATOM" { processTerm(ATOM, "ATOM"); }
"EQUAL" { processTerm(EQUAL, "EQUAL"); }
"ADD" { processTerm(ADD, "ADD"); }
"SUB" { processTerm(SUB, "SUB"); }
"MUL" { processTerm(MUL, "MUL"); }
"DIVE" { processTerm(DIVE, "DIVE"); }
"REM" { processTerm(REM, "REM"); }
"LEQ" { processTerm(LEQ, "LEQ"); }
"COND" { processTerm(COND, "COND"); }
"LAMBDA" { processTerm(LAMBDA, "LAMBDA"); }
"LET" { processTerm(LET, "LET"); }
"LETREC" { processTerm(LETREC, "LETREC"); }
{INTEGER} { processTerm(NUMBER, "NUMBER"); }
{IDENTIFIER} { processTerm(ID, "ID"); }
"(" { processTerm(OPEN_BRACKET, "OPEN_BRACKET"); }
")" { processTerm(CLOSED_BRACKET, "CLOSED_BRACKET"); }
{ALPHA_DIGIT}+ { processTerm(STRING, "STRING"); }
[ \t\n\r]+  { /* Игнорируем пробелы и переносы строк */ }
. { hasError = 1;return ERROR_TOKEN_TYPE; }
%%

struct TokenData getNextToken()
{
	int tokenType = flexImpl(); // читает символ из yyin и возвращает числовой код токена, сравнивая символ с правилом выше
	struct TokenData result;
	if (hasError == 1) {
		result.tokenType = ERROR_TOKEN_TYPE;
	}
	result.tokenType = tokenType; // сохраняем числовой код токена
	strcpy(result.value, yytext); // сохранение текста токена
	strcpy(result.typeName, tokenTypeName); // сохранение типа токена
	return result;
}

void init(const char* fileName)
{
	yyin = fopen(fileName, "r");
}