#pragma warning(disable:4996)

#define YY_DECL int flexImpl()
#define ERROR_TOKEN_TYPE -1231231231

struct TokenData {
	int tokenType;
	char typeName[20];
	char value[50];
};

void init(const char* fileName);

int doLexScan();

int yylex();

struct TokenData getNextToken();