#include <iostream>
#include <stack>
#include <string>
#include <vector>
#include <map>
#include <regex>
extern "C" {
#include "compiler.h"
#include "yacc.tab.h"
#include "util.h"
}
#pragma warning(disable:4996)

using namespace std;

enum class Type {
	NUMBER, BOOL, STRING, LIST, FUNCTION, NIL, UNDEFINED
};

vector<vector<string>> ctx = { { "A", "Y" } };

pair<int, int> getSymbol(string name) {
	for (int i = 0; i < ctx.size(); i++) {
		vector<string> frameSymbols = ctx[i];
		for (int j = 0; j < frameSymbols.size(); j++) {
			if (frameSymbols[j] == name) {
				return pair<int, int>(i, j);
			}
		}
		
	}
	throw runtime_error("������ " + name + " �� ������");
}

void setSymbol(string name) {
	if (ctx.size() == 0) {
		throw runtime_error("�������� ����");
	}
	for (int j = 0; j < ctx[0].size(); j++) {
		if (ctx[0][j] == name) {
			throw runtime_error("������ ��� ���� � ������� ����� ���������");
		}
	}
	ctx[0].push_back(name);
}

void pushFrame() {
	ctx.insert(ctx.begin(), vector<string>());
}

void popFrame() {
	if (ctx.size() == 0) {
		throw runtime_error("��� ����� � ����� ���������");
	}
	ctx.erase(ctx.begin());
}

string compile_S(Reg* n);
string compile_QUOTE(Reg* n);

static string atomString(Reg* n) {
	if (!n || n->tag1 != TAG_ATOM) {
		return "";
	}
	return n->data.at;
}

string compile_S_ID(Reg* n) {
	string name = atomString(n);
	pair<int, int> p = getSymbol(name);
	return "LD ( " + to_string(p.first) + " " + to_string(p.second) + " )\n";
}

string compile_CONST_NUMBER(Reg* n) {
	return atomString(n);
}

string compile_CONST_STRING(Reg* n) {
	return atomString(n);
}

string compile_CONST_LIST(Reg* n) {
	if (!n) {
		return "";
	}
	if (n->typeReg == NT_CONST_LIST_END) {
		return "";
	}
	if (n->typeReg == NT_CONST_LIST_NODE) {
		Reg* childList = getChild(n, 0);
		Reg* valueNode = getChild(n, 1);
		string result = compile_CONST_LIST(childList);
		if (!result.empty()) {
			result += " ";
		}
		result += compile_QUOTE(valueNode);
		return result;
	}
	throw runtime_error("��������� ��� ���� CONST_LIST_END ��� CONST_LIST_NODE � compile_CONST_LIST");
}

string compile_QUOTE(Reg* n) {
	Reg* child = getChild(n, 0);
	if (!child) {
		return "";
	}
	if (n->typeReg == NT_CONST_NUMBER) {
		return compile_CONST_NUMBER(child);
	}
	if (n->typeReg == NT_CONST_STRING) {
		return compile_CONST_STRING(child);
	}
	if (n->typeReg == NT_CONST_LIST) {
		return "(" + compile_CONST_LIST(child) + " )";
	}
	throw runtime_error("��������� ��� ���� CONST_NUMBER, CONST_STRING, CONST_LIST � compile_QUOTE");
}

string compile_S(Reg* n);

string compile_CAR(Reg* n) {
	return compile_S(n) + "CAR\n";
}

string compile_CDR(Reg* n) {
	return compile_S(n) + "CDR\n";
}

string compile_ATOM(Reg* n) {
	return compile_S(n) + "ATOM\n";
}

string compile_CONS(Reg* n1, Reg* n2) {
	return compile_S(n2) + compile_S(n1) + "CONS\n";
}

string compile_EQUAL(Reg* n1, Reg* n2) {
	return compile_S(n1) + compile_S(n2) + "EQ\n";
}

string compile_ADD(Reg* n1, Reg* n2) {
	return compile_S(n1) + compile_S(n2) + "ADD\n";
}

string compile_SUB(Reg* n1, Reg* n2) {
	return compile_S(n1) + compile_S(n2) + "SUB\n";
}

string compile_MUL(Reg* n1, Reg* n2) {
	return compile_S(n1) + compile_S(n2) + "MUL\n";
}

string compile_DIVE(Reg* n1, Reg* n2) {
	return compile_S(n1) + compile_S(n2) + "DIVE\n";
}

string compile_REM(Reg* n1, Reg* n2) {
	return compile_S(n1) + compile_S(n2) + "REM\n";
}

string compile_LEQ(Reg* n1, Reg* n2) {
	return compile_S(n1) + compile_S(n2) + "LEQ\n";
}

vector<string> compile_PARAMS(Reg* n) {
	if (!n) {
		return vector<string>();
	}
	if (n->typeReg == NT_PARAMS_END) {
		return vector<string>();
	}
	if (n->typeReg == NT_PARAMS_NODE) {
		Reg* idNode = getChild(n, 0);
		Reg* rest = getChild(n, 1);
		vector<string> args = compile_PARAMS(rest);
		args.insert(args.begin(), atomString(idNode));
		return args;
	}
	throw runtime_error("��������� ��� ���� PARAMS_END � PARAMS_NODE � compile_PARAMS");
}

string compile_LAMBDA(Reg* paramsNode, Reg* bodyNode) {
	vector<string> params = compile_PARAMS(paramsNode);
	pushFrame();
	for (const string& param : params) {
		if (!param.empty()) {
			setSymbol(param);
		}
	}
	string result = "LDF (\n" + compile_S(bodyNode) + "RTN )\n";
	popFrame();
	return result;
}

pair<string, string> compile_PAIR(Reg* n) {
	Reg* idNode = getChild(n, 0);
	Reg* exprNode = getChild(n, 1);
	return pair<string, string>(atomString(idNode), compile_S(exprNode));
}

vector<pair<string, string>> compile_PAIR_SQ(Reg* n) {
	if (!n || n->typeReg == NT_PAIRS_END) {
		return vector<pair<string, string>>();
	}
	if (n->typeReg == NT_PAIRS_NODE) {
		Reg* rest = getChild(n, 0);
		Reg* pairNode = getChild(n, 1);
		vector<pair<string, string>> params = compile_PAIR_SQ(rest);
		params.push_back(compile_PAIR(pairNode));
		return params;
	}
	throw runtime_error("��������� ��� ���� PAIRS_END � PAIRS_NODE � compile_PAIR_SQ");
}

string compile_LET(Reg* bodyNode, Reg* pairsNode) {
	vector<pair<string, string>> params = compile_PAIR_SQ(pairsNode);
	pushFrame();
	for (const auto& param : params) {
		if (!param.first.empty()) {
			setSymbol(param.first);
		}
	}
	string result = "LDC NIL\n";
	for (int i = static_cast<int>(params.size()) - 1; i >= 0; --i) {
		result += params[i].second + "CONS\n";
	}
	result += "LDF (\n";
	result += compile_S(bodyNode);
	result += "RTN )\nAP\n";
	popFrame();
	return result;
}

pair<string, Reg*> parse_PAIR(Reg* n) {
	Reg* idNode = getChild(n, 0);
	Reg* exprNode = getChild(n, 1);
	return pair<string, Reg*>(atomString(idNode), exprNode);
}

vector<pair<string, Reg*>> parse_PAIR_SQ(Reg* n) {
	if (!n || n->typeReg == NT_PAIRS_END) {
		return vector<pair<string, Reg*>>();
	}
	if (n->typeReg == NT_PAIRS_NODE) {
		Reg* rest = getChild(n, 0);
		Reg* pairNode = getChild(n, 1);
		vector<pair<string, Reg*>> params = parse_PAIR_SQ(rest);
		params.push_back(parse_PAIR(pairNode));
		return params;
	}
	throw runtime_error("��������� ��� ���� PAIRS_END � PAIRS_NODE � parse_PAIR_SQ");
}

string compile_LETREC(Reg* bodyNode, Reg* pairsNode) {
	vector<pair<string, Reg*>> params = parse_PAIR_SQ(pairsNode);
	pushFrame();
	for (const auto& param : params) {
		if (!param.first.empty()) {
			setSymbol(param.first);
		}
	}
	string result = "DUM LDC NIL\n";
	for (int i = static_cast<int>(params.size()) - 1; i >= 0; --i) {
		result += compile_S(params[i].second) + "CONS\n";
	}
	result += "LDF (\n";
	result += compile_S(bodyNode);
	result += "RTN )\nRAP\n";
	popFrame();
	return result;
}

vector<string> compile_CALL_ARGS(Reg* n) {
	if (!n || n->typeReg == NT_CALL_ARGS_END) {
		return vector<string>();
	}
	if (n->typeReg == NT_CALL_ARGS_NODE) {
		Reg* rest = getChild(n, 0);
		Reg* argNode = getChild(n, 1);
		vector<string> args = compile_CALL_ARGS(rest);
		args.push_back(compile_S(argNode));
		return args;
	}
	throw runtime_error("��������� ��� ���� CALL_ARGS_END � CALL_ARGS_NODE � compile_CALL_ARGS");
}

string compile_CALL(Reg* funcNode, Reg* argsNode) {
	string func = compile_S(funcNode);
	vector<string> args = compile_CALL_ARGS(argsNode);
	string result = "LDC NIL\n";
	for (int i = static_cast<int>(args.size()) - 1; i >= 0; --i) {
		result += args[i] + "CONS\n";
	}
	result += func + "AP\n";
	return result;
}

string compile_COND(Reg* n1, Reg* n2, Reg* n3) {
	string o1 = compile_S(n1);
	string o2 = compile_S(n2);
	string o3 = compile_S(n3);
	return o1 + "SEL (\n" + o2 + "JOIN ) (\n" + o3 + "JOIN )\n";
}

string compile_S_SQ(Reg* n) {
	if (!n) {
		throw runtime_error("Empty node in compile_S_SQ");
	}
	Reg* child1 = getChild(n, 0);
	if (n->typeReg == NT_QUOTE) {
		return "LDC " + compile_QUOTE(child1) + "\n";
	}
	if (n->typeReg == NT_CAR) {
		return compile_CAR(child1);
	}
	if (n->typeReg == NT_CDR) {
		return compile_CDR(child1);
	}
	if (n->typeReg == NT_ATOM) {
		return compile_ATOM(child1);
	}
	Reg* child2 = getChild(n, 1);
	if (n->typeReg == NT_CONS) {
		return compile_CONS(child1, child2);
	}
	if (n->typeReg == NT_EQUAL) {
		return compile_EQUAL(child1, child2);
	}
	if (n->typeReg == NT_ADD) {
		return compile_ADD(child1, child2);
	}
	if (n->typeReg == NT_SUB) {
		return compile_SUB(child1, child2);
	}
	if (n->typeReg == NT_MUL) {
		return compile_MUL(child1, child2);
	}
	if (n->typeReg == NT_DIVE) {
		return compile_DIVE(child1, child2);
	}
	if (n->typeReg == NT_REM) {
		return compile_REM(child1, child2);
	}
	if (n->typeReg == NT_LEQ) {
		return compile_LEQ(child1, child2);
	}
	if (n->typeReg == NT_LAMBDA) {
		return compile_LAMBDA(child1, child2);
	}
	if (n->typeReg == NT_LET) {
		return compile_LET(child1, child2);
	}
	if (n->typeReg == NT_LETREC) {
		return compile_LETREC(child1, child2);
	}
	if (n->typeReg == NT_CALL) {
		return compile_CALL(child1, child2);
	}
	Reg* child3 = getChild(n, 2);
	if (n->typeReg == NT_COND) {
		return compile_COND(child1, child2, child3);
	}
	throw runtime_error("��������� ��� ���� QUOTE, CAR, CDR, ATOM, CONS, EQUAL, ADD, SUB, MUL, DIVE, REM, LEQ, LAMBDA, LET, LETREC, CALL, COND � compile_S_SQ");
}

string compile_S(Reg* n) {
	if (!n) {
		throw runtime_error("NULL node passed to compile_S");
	}
	Reg* child = getChild(n, 0);
	if (n->typeReg == NT_S_ID) {
		return compile_S_ID(child);
	}
	if (n->typeReg == NT_S_SQ) {
		return compile_S_SQ(child);
	}
	throw runtime_error("��������� ��� ���� S_ID � S_SQ � compile_S");
}

void compileAndWriteResult(void* expr, const char* fileName)
{
	setlocale(LC_ALL, "Rus");
	FILE* f = fopen(fileName, "w");
	Reg* root = (Reg*)expr;
	if (!root || root->typeReg != NT_START) {
		cout << "������! �������� ���� ������ ����� ������������ ���" << endl;
		return;
	}
	Reg* child = getChild(root, 0);
	try {
		fprintf(f, "%s", (compile_S(child) + "STOP\n").c_str());
	}
	catch (runtime_error e) {
		cout << "������ ���������� ���������: " << e.what() << endl;
	}
}

