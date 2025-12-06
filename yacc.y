%{
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "lex.h"
#include "util.h"
#include "compiler.h"
#pragma warning(disable:4996)


void yyerror(const char *str)
{
    fprintf(stderr, "Error: %s\n", str);
    fprintf(stderr, "Current token position in input\n");
}
 
int yywrap()
{
    return 1;
}

int main()
{
    init("example.lisp"); // окрывает и читает файл в yyin
    if (doLexScan()) return 1; // выполнение лексического анализа и получение в результате массива токенов
    if (yyparse()) return 1;
    
    if (g_ast_root) {
        char* restored = treeToString(g_ast_root);
        printf("\n=== Restored program text ===\n");
        printf("%s\n", restored);
        printf("========================================\n");
        free(restored);
    }
    
    return 0;
}

%}
%union {
    Reg node;
}
%type<node> start s s_sq const const_list params pair_sq pair call_args
%token<node> NUMBER ID OPEN_BRACKET CLOSED_BRACKET CAR CDR QUOTE ATOM ADD MUL SUB DIVE REM LEQ CONS EQUAL LAMBDA COND LET LETREC STRING
%start start
%%

start: s                                            { YYSTYPE temp; temp.node = $1; addChild(&$$, "START", NT_START, 1, &temp); g_ast_root = malloc(sizeof(Reg)); *g_ast_root = $$.node; printTree(0, g_ast_root); }
s: OPEN_BRACKET s_sq CLOSED_BRACKET                 { YYSTYPE temp2; temp2.node = $2; addChild(&$$, "S_SQ", NT_S_SQ, 1, &temp2); }
    | ID                                            { addChild(&$$, "S_ID", NT_S_ID, 1, &$1); }
s_sq: QUOTE const                                   { YYSTYPE t2; t2.node = $2; addChild(&$$, "QUOTE", NT_QUOTE, 1, &t2); }
    | CAR s                                         { YYSTYPE t2; t2.node = $2; addChild(&$$, "CAR", NT_CAR, 1, &t2); } 
    | CDR s                                         { YYSTYPE t2; t2.node = $2; addChild(&$$, "CDR", NT_CDR, 1, &t2); }
    | CONS s s                                      { YYSTYPE t2, t3; t2.node = $2; t3.node = $3; addChild(&$$, "CONS", NT_CONS, 2, &t2, &t3); }
    | ATOM s                                        { YYSTYPE t2; t2.node = $2; addChild(&$$, "ATOM", NT_ATOM, 1, &t2); }
    | EQUAL s s                                     { YYSTYPE t2, t3; t2.node = $2; t3.node = $3; addChild(&$$, "EQUAL", NT_EQUAL, 2, &t2, &t3); }
    | ADD s s                                       { YYSTYPE t2, t3; t2.node = $2; t3.node = $3; addChild(&$$, "ADD", NT_ADD, 2, &t2, &t3); }
    | SUB s s                                       { YYSTYPE t2, t3; t2.node = $2; t3.node = $3; addChild(&$$, "SUB", NT_SUB, 2, &t2, &t3); }
    | MUL s s                                       { YYSTYPE t2, t3; t2.node = $2; t3.node = $3; addChild(&$$, "MUL", NT_MUL, 2, &t2, &t3); }
    | DIVE s s                                      { YYSTYPE t2, t3; t2.node = $2; t3.node = $3; addChild(&$$, "DIVE", NT_DIVE, 2, &t2, &t3); }
    | REM s s                                       { YYSTYPE t2, t3; t2.node = $2; t3.node = $3; addChild(&$$, "REM", NT_REM, 2, &t2, &t3); }
    | LEQ s s                                       { YYSTYPE t2, t3; t2.node = $2; t3.node = $3; addChild(&$$, "LEQ", NT_LEQ, 2, &t2, &t3); }
    | COND s s s                                    { YYSTYPE t2, t3, t4; t2.node = $2; t3.node = $3; t4.node = $4; addChild(&$$, "COND", NT_COND, 3, &t2, &t3, &t4); }
    | LAMBDA OPEN_BRACKET params CLOSED_BRACKET s   { YYSTYPE t3, t5; t3.node = $3; t5.node = $5; addChild(&$$, "LAMBDA", NT_LAMBDA, 2, &t3, &t5); }
    | LET s pair_sq                                 { YYSTYPE t2, t3; t2.node = $2; t3.node = $3; addChild(&$$, "LET", NT_LET, 2, &t2, &t3); }
    | LETREC s pair_sq                              { addChild(&$$, "LETREC", NT_LETREC, 2, &$2, &$3); }
    | s call_args                                   { addChild(&$$, "CALL", NT_CALL, 2, &$1, &$2); }
call_args: call_args s                              { addChild(&$$, "CALL_ARGS_NODE", NT_CALL_ARGS_NODE, 2, &$1, &$2); }
    |                                               { addChild(&$$, "CALL_ARGS_END", NT_CALL_ARGS_END, 0, 0); }
const: STRING                                       { addChild(&$$, "CONST_STRING", NT_CONST_STRING, 1, &$1); }
    | ID                                            { addChild(&$$, "CONST_STRING", NT_CONST_STRING, 1, &$1); }
    | NUMBER                                        { addChild(&$$, "CONST_NUMBER", NT_CONST_NUMBER, 1, &$1); }
    | OPEN_BRACKET const_list CLOSED_BRACKET        { addChild(&$$, "CONST_LIST", NT_CONST_LIST, 1, &$2); }
const_list: const_list const                        { addChild(&$$, "CONST_LIST_NODE", NT_CONST_LIST_NODE, 2, &$1, &$2); }
    |                                               { addChild(&$$, "CONST_LIST_END", NT_CONST_LIST_END, 0, 0); }
params: ID params                                   { addChild(&$$, "PARAMS_NODE", NT_PARAMS_NODE, 2, &$1, &$2); }
    |                                               { addChild(&$$, "PARAMS_END", NT_PARAMS_END, 0, 0); }
pair_sq: pair_sq OPEN_BRACKET pair CLOSED_BRACKET   { addChild(&$$, "PAIRS_NODE", NT_PAIRS_NODE, 2, &$1, &$3); }
    |                                               { addChild(&$$, "PAIRS_END", NT_PAIRS_END, 0, 0); }
pair: ID s                                          { addChild(&$$, "PAIR", NT_PAIR, 2, &$1, &$2); }