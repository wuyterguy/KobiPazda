#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <ctype.h>

#define UNUSEING_COMMAND_NUMBER 67
#define ACCURACY 1000
#define SIGNATURE 0x201A4104F41AB0D1ull


typedef enum {
    HLT  = 0,

    ADD  = 1,
    SUB  = 2,
    MUL  = 3,
    DIV  = 4,
    POW = 5,
    SQRT = 6,

    PUSH = 10,

    SET  = 14,

    BEL  = 20,
    ABO  = 21,
    EBE  = 22,
    EAB  = 23,
    EQ   = 24,
    AND  = 25,
    OR   = 26,

    JUMP = 30,
    JA   = 31,
    JAE  = 32,
    JB   = 33,
    JBE  = 34,
    JE   = 35,
    JNE  = 36,

    CALL = 40,
    RET  = 41,

    IN   = 50,
    OUT  = 51,

    NO   = 52,

    PNT  = 60
} Comm_num_t;

enum {
    M_MODE = 0b001u,
    R_MODE = 0b010u,
    C_MODE = 0b100u
};

typedef unsigned long long int SIGNATURE_t;

typedef long long int DL_t;

#define REGISTER_NUMBER_t char
#define RAM_INDEX_t       ssize_t
#define DIGIT_t           DL_t
#define LABEL_t           DL_t
#define OFFSET_t          short int

union Arg_byte_code_t {
    REGISTER_NUMBER_t register_number;
    RAM_INDEX_t       ram_index;
    DIGIT_t           digit;
    LABEL_t           label;
    OFFSET_t          offset;
};

struct Whole_mode_t {
    unsigned short mode : 3;
    unsigned short number : 13;
};

struct Split_mode_t {
    unsigned short m_mode : 1;
    unsigned short r_mode : 1;
    unsigned short c_mode : 1;
    unsigned short number : 13;
};

union Comm_byte_code_t {
    Whole_mode_t whole;
    Split_mode_t split;
};
