#include "util.h"
#include "yacc.tab.h"
#include "lex.h"
#include "compiler.h"
#include <stdio.h>
#include <malloc.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#pragma warning(disable:4996)

Reg* g_ast_root = NULL;

typedef struct TableInfo {
	char name[100];
	int columnCount;
	char** columns;
} TableInfo;

static Reg* unwrapValue(void* value) {
	if (!value) {
		return NULL;
	}
	return &(((YYSTYPE*)value)->node);
}

static Reg makeNilReg() {
	Reg nil;
	nil.typeReg = NT_INTERNAL_NIL;
	nil.tag1 = TAG_ATOM;
	memset(nil.data.at, 0, sizeof(nil.data.at));
	return nil;
}

static ConsCell* buildConsChain(Reg** children, int count, int index) {
	if (index >= count) {
		return NULL;
	}

	ConsCell* cell = malloc(sizeof(ConsCell));
	cell->cells[0] = *children[index];

	if (index == count - 1) {
		cell->cells[1] = makeNilReg();
	} else {
		cell->cells[1].typeReg = NT_INTERNAL_CHILD_LIST;
		cell->cells[1].tag1 = TAG_CONS;
		cell->cells[1].data.cs = buildConsChain(children, count, index + 1);
	}

	return cell;
}

void addChild(void* p, char* typeName, int typeCode, int count, void* c, ...)
{
	(void)typeName;

	Reg* parent = unwrapValue(p);
	if (!parent) {
		return;
	}

	parent->typeReg = (NodeType)typeCode;

	if (count <= 0) {
		parent->tag1 = TAG_ATOM;
		memset(parent->data.at, 0, sizeof(parent->data.at));
		return;
	}

	va_list args;
	va_start(args, c);

	Reg** childArray = malloc(sizeof(Reg*) * count);
	childArray[0] = unwrapValue(c);
	for (int i = 1; i < count; i++) {
		void* next = va_arg(args, void*);
		childArray[i] = unwrapValue(next);
	}
	va_end(args);

	parent->tag1 = TAG_CONS;
	parent->data.cs = buildConsChain(childArray, count, 0);

	free(childArray);
}

static const char* nodeTypeName(NodeType type) {
	switch (type) {
	case NT_START: return "NT_START";
	case NT_S_SQ: return "NT_S_SQ";
	case NT_S_ID: return "NT_S_ID";
	case NT_QUOTE: return "NT_QUOTE";
	case NT_CAR: return "NT_CAR";
	case NT_CDR: return "NT_CDR";
	case NT_CONS: return "NT_CONS";
	case NT_ATOM: return "NT_ATOM";
	case NT_EQUAL: return "NT_EQUAL";
	case NT_ADD: return "NT_ADD";
	case NT_SUB: return "NT_SUB";
	case NT_MUL: return "NT_MUL";
	case NT_DIVE: return "NT_DIVE";
	case NT_REM: return "NT_REM";
	case NT_LEQ: return "NT_LEQ";
	case NT_COND: return "NT_COND";
	case NT_LAMBDA: return "NT_LAMBDA";
	case NT_LET: return "NT_LET";
	case NT_LETREC: return "NT_LETREC";
	case NT_CALL: return "NT_CALL";
	case NT_CALL_ARGS_NODE: return "NT_CALL_ARGS_NODE";
	case NT_CALL_ARGS_END: return "NT_CALL_ARGS_END";
	case NT_CONST_STRING: return "NT_CONST_STRING";
	case NT_CONST_NUMBER: return "NT_CONST_NUMBER";
	case NT_CONST_LIST: return "NT_CONST_LIST";
	case NT_CONST_LIST_NODE: return "NT_CONST_LIST_NODE";
	case NT_CONST_LIST_END: return "NT_CONST_LIST_END";
	case NT_PARAMS_NODE: return "NT_PARAMS_NODE";
	case NT_PARAMS_END: return "NT_PARAMS_END";
	case NT_PAIRS_NODE: return "NT_PAIRS_NODE";
	case NT_PAIRS_END: return "NT_PAIRS_END";
	case NT_PAIR: return "NT_PAIR";
	case NT_TOKEN_GENERIC: return "NT_TOKEN_GENERIC";
	case NT_INTERNAL_CHILD_LIST: return "NT_INTERNAL_CHILD_LIST";
	case NT_INTERNAL_NIL: return "NT_INTERNAL_NIL";
	default: return "NT_UNKNOWN";
	}
}

void printTree(int depth, Reg* root)
{
	if (!root) {
		return;
	}

	for (int i = 0; i < depth; i++) {
		printf("\t");
	}

	if (root->tag1 == TAG_ATOM) {
		printf("%s -> %s\n", nodeTypeName(root->typeReg), root->data.at);
		return;
	}

	printf("%s -> (LIST)\n", nodeTypeName(root->typeReg));
	ConsCell* cell = root->data.cs;
	while (cell) {
		printTree(depth + 1, &cell->cells[0]);
		Reg* next = &cell->cells[1];
		if (next->tag1 != TAG_CONS) {
			break;
		}
		cell = next->data.cs;
	}
}

int getChildrenCount(Reg* parent) {
	if (!parent || parent->tag1 != TAG_CONS || !parent->data.cs) {
		return 0;
	}

	int count = 0;
	ConsCell* cell = parent->data.cs;
	while (cell) {
		count++;
		Reg* next = &cell->cells[1];
		if (next->tag1 != TAG_CONS) {
			break;
		}
		cell = next->data.cs;
	}
	return count;
}

Reg* getChild(Reg* parent, int index) {
	if (!parent || parent->tag1 != TAG_CONS || !parent->data.cs) {
		return NULL;
	}

	ConsCell* cell = parent->data.cs;
	int current = 0;
	while (cell) {
		if (current == index) {
			return &cell->cells[0];
		}
		Reg* next = &cell->cells[1];
		if (next->tag1 != TAG_CONS) {
			break;
		}
		cell = next->data.cs;
		current++;
	}
	return NULL;
}

static char* appendString(char* dest, const char* src) {
	if (!dest) {
		dest = malloc(strlen(src) + 1);
		strcpy(dest, src);
		return dest;
	}
	int newLen = strlen(dest) + strlen(src) + 1;
	dest = realloc(dest, newLen);
	strcat(dest, src);
	return dest;
}

static char* copyAtomValue(Reg* node) {
	if (!node || node->tag1 != TAG_ATOM) {
		return strdup("");
	}
	return strdup(node->data.at);
}

static char* treeToStringRecursive(Reg* root) {
	if (!root) {
		return strdup("");
	}

	char* result = NULL;

	switch (root->typeReg) {
	case NT_START: {
		Reg* child = getChild(root, 0);
		return child ? treeToStringRecursive(child) : strdup("");
	}
	case NT_S_ID: {
		Reg* child = getChild(root, 0);
		return copyAtomValue(child);
	}
	case NT_S_SQ: {
		Reg* child = getChild(root, 0);
		return child ? treeToStringRecursive(child) : strdup("");
	}
	case NT_CONST_NUMBER:
	case NT_CONST_STRING: {
		Reg* child = getChild(root, 0);
		return copyAtomValue(child);
	}
	case NT_CONST_LIST: {
		Reg* child = getChild(root, 0);
		if (!child) return strdup("()");
		char* listContent = treeToStringRecursive(child);
		result = appendString(result, "(");
		if (listContent) {
			result = appendString(result, listContent);
			free(listContent);
		}
		result = appendString(result, ")");
		return result;
	}
	case NT_CONST_LIST_NODE: {
		Reg* child1 = getChild(root, 0);
		Reg* child2 = getChild(root, 1);
		char* part1 = treeToStringRecursive(child1);
		char* part2 = treeToStringRecursive(child2);
		result = part1 ? part1 : strdup("");
		if (part2 && strlen(part2) > 0) {
			result = appendString(result, " ");
			result = appendString(result, part2);
		}
		if (part2) free(part2);
		return result;
	}
	case NT_CONST_LIST_END:
		return strdup("");
	case NT_QUOTE:
	case NT_CAR:
	case NT_CDR:
	case NT_ATOM: {
		const char* keyword = NULL;
		if (root->typeReg == NT_QUOTE) keyword = "(QUOTE ";
		if (root->typeReg == NT_CAR) keyword = "(CAR ";
		if (root->typeReg == NT_CDR) keyword = "(CDR ";
		if (root->typeReg == NT_ATOM) keyword = "(ATOM ";
		Reg* child = getChild(root, 0);
		char* content = child ? treeToStringRecursive(child) : strdup("");
		result = appendString(result, keyword ? keyword : "(");
		if (content) {
			result = appendString(result, content);
			free(content);
		}
		result = appendString(result, ")");
		return result;
	}
	case NT_CONS:
	case NT_EQUAL:
	case NT_ADD:
	case NT_SUB:
	case NT_MUL:
	case NT_DIVE:
	case NT_REM:
	case NT_LEQ: {
		const char* keyword = NULL;
		switch (root->typeReg) {
		case NT_CONS: keyword = "(CONS "; break;
		case NT_EQUAL: keyword = "(EQUAL "; break;
		case NT_ADD: keyword = "(ADD "; break;
		case NT_SUB: keyword = "(SUB "; break;
		case NT_MUL: keyword = "(MUL "; break;
		case NT_DIVE: keyword = "(DIVE "; break;
		case NT_REM: keyword = "(REM "; break;
		case NT_LEQ: keyword = "(LEQ "; break;
		default: break;
		}
		Reg* child1 = getChild(root, 0);
		Reg* child2 = getChild(root, 1);
		char* part1 = treeToStringRecursive(child1);
		char* part2 = treeToStringRecursive(child2);
		result = appendString(result, keyword ? keyword : "(");
		if (part1) {
			result = appendString(result, part1);
			free(part1);
		}
		result = appendString(result, " ");
		if (part2) {
			result = appendString(result, part2);
			free(part2);
		}
		result = appendString(result, ")");
		return result;
	}
	case NT_COND: {
		Reg* child1 = getChild(root, 0);
		Reg* child2 = getChild(root, 1);
		Reg* child3 = getChild(root, 2);
		char* part1 = treeToStringRecursive(child1);
		char* part2 = treeToStringRecursive(child2);
		char* part3 = treeToStringRecursive(child3);
		result = appendString(result, "(COND ");
		if (part1) {
			result = appendString(result, part1);
			free(part1);
		}
		result = appendString(result, " ");
		if (part2) {
			result = appendString(result, part2);
			free(part2);
		}
		result = appendString(result, " ");
		if (part3) {
			result = appendString(result, part3);
			free(part3);
		}
		result = appendString(result, ")");
		return result;
	}
	case NT_LAMBDA: {
		Reg* paramsNode = getChild(root, 0);
		Reg* bodyNode = getChild(root, 1);
		char* params = treeToStringRecursive(paramsNode);
		char* body = treeToStringRecursive(bodyNode);
		result = appendString(result, "(LAMBDA (");
		if (params) {
			result = appendString(result, params);
			free(params);
		}
		result = appendString(result, ") ");
		if (body) {
			result = appendString(result, body);
			free(body);
		}
		result = appendString(result, ")");
		return result;
	}
	case NT_PARAMS_NODE: {
		Reg* idNode = getChild(root, 0);
		Reg* paramsNode = getChild(root, 1);
		char* id = copyAtomValue(idNode);
		char* params = treeToStringRecursive(paramsNode);
		result = id;
		if (params && strlen(params) > 0) {
			result = appendString(result, " ");
			result = appendString(result, params);
		}
		if (params) free(params);
		return result;
	}
	case NT_PARAMS_END:
		return strdup("");
	case NT_LET:
	case NT_LETREC: {
		Reg* bodyNode = getChild(root, 0);
		Reg* pairsNode = getChild(root, 1);
		char* body = treeToStringRecursive(bodyNode);
		char* pairs = treeToStringRecursive(pairsNode);
		if (root->typeReg == NT_LET) {
			result = appendString(result, "(LET ");
		} else {
			result = appendString(result, "(LETREC ");
		}
		if (body) {
			result = appendString(result, body);
			free(body);
		}
		if (pairs && strlen(pairs) > 0) {
			result = appendString(result, " ");
			result = appendString(result, pairs);
		}
		if (pairs) free(pairs);
		result = appendString(result, ")");
		return result;
	}
	case NT_PAIRS_NODE: {
		Reg* pairsNode = getChild(root, 0);
		Reg* pairNode = getChild(root, 1);
		char* pairs = treeToStringRecursive(pairsNode);
		char* pair = treeToStringRecursive(pairNode);
		result = pairs ? pairs : strdup("");
		if (pair) {
			if (strlen(result) > 0) {
				result = appendString(result, " ");
			}
			result = appendString(result, pair);
			free(pair);
		}
		return result;
	}
	case NT_PAIRS_END:
		return strdup("");
	case NT_PAIR: {
		Reg* idNode = getChild(root, 0);
		Reg* exprNode = getChild(root, 1);
		char* id = copyAtomValue(idNode);
		char* expr = treeToStringRecursive(exprNode);
		result = appendString(result, "(");
		if (id) {
			result = appendString(result, id);
			free(id);
		}
		result = appendString(result, " ");
		if (expr) {
			result = appendString(result, expr);
			free(expr);
		}
		result = appendString(result, ")");
		return result;
	}
	case NT_CALL: {
		Reg* funcNode = getChild(root, 0);
		Reg* argsNode = getChild(root, 1);
		char* func = treeToStringRecursive(funcNode);
		char* args = treeToStringRecursive(argsNode);
		result = appendString(result, "(");
		if (func) {
			result = appendString(result, func);
			free(func);
		}
		if (args && strlen(args) > 0) {
			result = appendString(result, " ");
			result = appendString(result, args);
		}
		if (args) free(args);
		result = appendString(result, ")");
		return result;
	}
	case NT_CALL_ARGS_NODE: {
		Reg* argsNode = getChild(root, 0);
		Reg* argNode = getChild(root, 1);
		char* args = treeToStringRecursive(argsNode);
		char* arg = treeToStringRecursive(argNode);
		result = args ? args : strdup("");
		if (arg) {
			if (strlen(result) > 0) {
				result = appendString(result, " ");
			}
			result = appendString(result, arg);
			free(arg);
		}
		return result;
	}
	case NT_CALL_ARGS_END:
		return strdup("");
	default:
		return strdup("");
	}
}

char* treeToString(Reg* root) {
	char* result = treeToStringRecursive(root);
	return result ? result : strdup("");
}
