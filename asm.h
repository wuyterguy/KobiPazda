#include "version.h"

#include <string.h> //NOTE 2nd .h

#define MAX_LEXEME_SIZE 100

struct Operation_t { // NOTE enum, beautiful
    unsigned short operation_number;
    const char operation_name[MAX_LEXEME_SIZE];
    int arguments_count;
};

struct Register_t {
    REGISTER_NUMBER_t register_number;
    const char register_name[MAX_LEXEME_SIZE];
};

Operation_t Operations[] = {
    {HLT /*-2*/, "HLT", 0},

    {ADD  /*1*/, "ADD",  0},
    {SUB  /*2*/, "SUB",  0},
    {MUL  /*3*/, "MUL",  0},
    {DIV  /*4*/, "DIV",  0},
    {POW  /*5*/, "POW",  0},
    {SQRT /*6*/, "SQRT", 0},

    {PUSH /*10*/, "PUSH", 1},

    {SET  /*14*/, "SET",  1},

    {BEL  /*20*/, "BEL", 0},
    {ABO  /*21*/, "ABO",   0},
    {EBE  /*22*/, "EBE",  0},
    {EAB  /*23*/, "EAB",   0},
    {EQ   /*24*/, "EQ",  0},
    {AND  /*25*/, "AND",   0},
    {OR   /*26*/, "OR",  0},

    {JUMP /*30*/, "JUMP", 1},
    {JA   /*31*/, "JA",   1},
    {JAE  /*32*/, "JAE",  1},
    {JB   /*33*/, "JB",   1},
    {JBE  /*34*/, "JBE",  1},
    {JE   /*35*/, "JE",   1},
    {JNE  /*36*/, "JNE",  1},

    {CALL /*40*/, "CALL", 1},
    {RET  /*41*/, "RET",  0},

    {IN   /*50*/, "IN",   0},
    {OUT  /*51*/, "OUT",  0},
    {NO   /*52*/, "NO",  0},

    {PNT  /*60*/, "PNT",  1}
};

Register_t Registers[] = {{1, "AX"},
                          {2, "BX"},
                          {3, "MX"},
                          {4, "DX"},
                          {5, "EX"},
                          {6, "FX"},
                          {7, "PX"},
                          {8, "VX"},
                          {9, "RX"}};
