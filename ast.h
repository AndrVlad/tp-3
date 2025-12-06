#pragma once

typedef enum {
    NT_START,
    NT_S_SQ,
    NT_S_ID,
    NT_QUOTE,
    NT_CAR,
    NT_CDR,
    NT_CONS,
    NT_ATOM,
    NT_EQUAL,
    NT_ADD,
    NT_SUB,
    NT_MUL,
    NT_DIVE,
    NT_REM,
    NT_LEQ,
    NT_COND,
    NT_LAMBDA,
    NT_LET,
    NT_LETREC,
    NT_CALL,
    NT_CALL_ARGS_NODE,
    NT_CALL_ARGS_END,
    NT_CONST_STRING,
    NT_CONST_NUMBER,
    NT_CONST_LIST,
    NT_CONST_LIST_NODE,
    NT_CONST_LIST_END,
    NT_PARAMS_NODE,
    NT_PARAMS_END,
    NT_PAIRS_NODE,
    NT_PAIRS_END,
    NT_PAIR,
    NT_TOKEN_GENERIC,
    NT_INTERNAL_CHILD_LIST,
    NT_INTERNAL_NIL
} NodeType;

typedef char AtomLen[20];

typedef enum {
    TAG_CONS,
    TAG_ATOM
} Tag;

typedef struct Reg Reg;
typedef struct ConsCell ConsCell;

struct Reg {
    NodeType typeReg;
    Tag tag1;
    union {
        ConsCell* cs;
        AtomLen at;
    } data;
};

struct ConsCell {
    Reg cells[2];
};

