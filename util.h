#pragma once

#include "ast.h"
#include "yacc.tab.h"

extern Reg* g_ast_root;

void addChild(void* parent, char* typeName, int typeCode, int count, void* child, ...);

void printTree(int depth, Reg* root);

char* treeToString(Reg* root);

int getChildrenCount(Reg* parent);

Reg* getChild(Reg* parent, int index);