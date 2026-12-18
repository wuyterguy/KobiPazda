/*
|  :-: val
<x :-: val
»  :-: val
>x :-: val
«  :-: val
¬  :-: val
#  :-: V F
N  :-: val+
V  :-: val+
F  :-: ⟨
O  :-: val
C  :-: ⟨
R  :-: val ˇ
⟨  :-: val | '⟩'
⟩  :-: val+
[  :-: beg
]  :-: beg
ˇ  :-: beg

val  :-: F V N # ¬ « <x » >x ⟨
val+ :-: O ⟩ | ˇ
beg  :-: val C R ] ˇ
*/


typedef enum {LEX_NORMAL = 0, LEX_ANALYZE_ERROR = 1, LEX_MEMORY_ERROR = 2} Lex_err_t;

struct Lex_ctx_t {
    wchar_t*      code;
    wchar_t*      in_code_ptr;
    Tree_node_t** token_array;
    size_t        token_index;
    Tree_t*       parse_tree;
    int           line;
    Lex_err_t     error;
};

#define MAX_NAME_SIZE 100
#define MAX_OPERATION_SIZE 20

#undef CUR_SYM
#undef INC_SYM
#undef INC_TOKEN

#define ASSERT_LEX_CTX assert(lex_ctx != NULL); assert(lex_ctx->code != NULL); assert(lex_ctx->in_code_ptr != NULL); assert(lex_ctx->token_array != NULL); assert(lex_ctx->parse_tree != NULL);
#define CUR_SYM (*lex_ctx->in_code_ptr)
#define INC_SYM (*lex_ctx->in_code_ptr++)
#define INC_TOKEN lex_ctx->token_array[lex_ctx->token_index++]  // FIXME cath overflow

#define LexicalAnalyzerError fwprintf(stderr, L"lexical analyzer: mismatch of expectations at state <%hs>\n", __func__);\
                             PrintLocation(lex_ctx->code, lex_ctx->in_code_ptr, lex_ctx->line);

Lex_err_t LexicalAnalyzer(wchar_t* code, Tree_t* parse_tree, Tree_node_t* token_array[]);

static void StateBeg(Lex_ctx_t* lex_ctx);
static void StateBeforeVal(Lex_ctx_t* lex_ctx);
static void StateAfterVal(Lex_ctx_t* lex_ctx);
static void GetName(Lex_ctx_t* lex_ctx);
static wchar_t* ReadName(Lex_ctx_t* lex_ctx);
static void GetFunction(Lex_ctx_t* lex_ctx, wchar_t* name, wchar_t* in_code_ptr, int line);
static void GetVariable(Lex_ctx_t* lex_ctx, wchar_t* name, wchar_t* in_code_ptr, int line);
static void GetOperation(Lex_ctx_t* lex_ctx);
static void GetControl(Lex_ctx_t* lex_ctx);
static void GetRet(Lex_ctx_t* lex_ctx);
static void GetInit(Lex_ctx_t* lex_ctx);
static void GetOut(Lex_ctx_t* lex_ctx);
static void GetNo(Lex_ctx_t* lex_ctx);
static void GetPoi(Lex_ctx_t* lex_ctx);
static void GetIn(Lex_ctx_t* lex_ctx);
static void GetDem(Lex_ctx_t* lex_ctx);
static void GetLTB(Lex_ctx_t* lex_ctx);
static void GetRTB(Lex_ctx_t* lex_ctx);
static void GetComma(Lex_ctx_t* lex_ctx);
static void GetLQB(Lex_ctx_t* lex_ctx);
static void GetRQB(Lex_ctx_t* lex_ctx);
static void GetEnd(Lex_ctx_t* lex_ctx);
static void GetNumber(Lex_ctx_t* lex_ctx);
static size_t SkipSpaces(Lex_ctx_t* lex_ctx);


#undef  DCL_TREE
#undef  IN_CODE_PTR
#undef  LINE
#define DCL_TREE    lex_ctx.parse_tree
#define IN_CODE_PTR lex_ctx.in_code_ptr
#define LINE        lex_ctx.line

Lex_err_t LexicalAnalyzer(wchar_t* code, Tree_t* parse_tree, Tree_node_t* token_array[]) {
    assert(code != NULL); assert(parse_tree != NULL); assert(token_array != NULL);

    Lex_ctx_t lex_ctx = {code, code, token_array, 0, parse_tree, 1, LEX_NORMAL};

    while ((lex_ctx.error == LEX_NORMAL) && (*lex_ctx.in_code_ptr != L'\0'))
        StateBeg(&lex_ctx);

    token_array[lex_ctx.token_index] = _SYN(TER);

    return lex_ctx.error;
}


#undef  DCL_TREE
#undef  IN_CODE_PTR
#undef  LINE
#define DCL_TREE    lex_ctx->parse_tree
#define IN_CODE_PTR lex_ctx->in_code_ptr
#define LINE        lex_ctx->line

static void StateBeg(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    SkipSpaces(lex_ctx);

    switch (CUR_SYM) {
        case L'\0':
            return;
            break;
        case L'|':
        case L'\\':
            GetControl(lex_ctx);
            break;
        case L'ㄗ':
            GetRet(lex_ctx);
            break;
        case L']':
            GetRQB(lex_ctx);
            break;
        case L'ˇ':
            GetEnd(lex_ctx);
            break;
        default:
            StateBeforeVal(lex_ctx);
            break;
    }
}

static void StateBeforeVal(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    SkipSpaces(lex_ctx);

    if (iswalpha(CUR_SYM) || (CUR_SYM == L'_'))
        GetName(lex_ctx);
    else if (iswdigit(CUR_SYM) || (CUR_SYM == L'-'))
        GetNumber(lex_ctx);
    else {
        switch (CUR_SYM) {
            case L'\0':
                return;
                break;
            case L'#':
                GetInit(lex_ctx);
                break;
            case L'¬':
                GetNo(lex_ctx);
                break;
            case L'«':
                GetOut(lex_ctx);
                break;
            case L'<':
                GetPoi(lex_ctx);
                break;
            case L'»':
                GetIn(lex_ctx);
                break;
            case L'>':
                GetDem(lex_ctx);
                break;
            case L'⟨':
                GetLTB(lex_ctx);
                break;
            default:
                LexicalAnalyzerError;
                lex_ctx->error = LEX_ANALYZE_ERROR;
                break;
        }
    }
}

static void StateAfterVal(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    SkipSpaces(lex_ctx);

    switch (CUR_SYM) {
        case L'\0':
            return;
            break;
        case L'⟩':
            GetRTB(lex_ctx);
            break;
        case L'ˇ':
            GetEnd(lex_ctx);
            break;
        case L'|':
            GetComma(lex_ctx);
            break;
        default:
            GetOperation(lex_ctx);
            break;
    }
}

static void GetName(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    wchar_t* mem_in_code_ptr = IN_CODE_PTR;
    int mem_line = LINE;

    wchar_t* name = ReadName(lex_ctx);
    if (name == NULL) {
        fwprintf(stderr, L"lexical analyzer: failed to allocate memory at state <%s>\n", __func__);
        lex_ctx->error = LEX_MEMORY_ERROR;
        return;
    }

    if (name[0] == L'\0') {
        LexicalAnalyzerError;
        lex_ctx->error = LEX_ANALYZE_ERROR;
        return;
    }

    SkipSpaces(lex_ctx);

    if (CUR_SYM == L'⟨')
        GetFunction(lex_ctx, name, mem_in_code_ptr, mem_line);
    else
        GetVariable(lex_ctx, name, mem_in_code_ptr, mem_line);
}

static wchar_t* ReadName(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    wchar_t* name = (wchar_t*)calloc(MAX_NAME_SIZE, sizeof(wchar_t));
    if (name == NULL)
        return NULL;

    wchar_t* in_name_ptr = name;

    while ((iswalnum(CUR_SYM) || (CUR_SYM == L'_')) && ((in_name_ptr - name) < (MAX_NAME_SIZE - 1))) {
        *in_name_ptr++ = CUR_SYM;

        INC_SYM;
    }

    *in_name_ptr = L'\0';

    return name;
}

static void GetFunction(Lex_ctx_t* lex_ctx, wchar_t* name, wchar_t* in_code_ptr, int line) {
    ASSERT_LEX_CTX; assert(name != NULL); assert(in_code_ptr != NULL);

    INC_TOKEN = _NAME(name, in_code_ptr, line);

    GetLTB(lex_ctx);
}

static void GetVariable(Lex_ctx_t* lex_ctx, wchar_t* name, wchar_t* in_code_ptr, int line) {
    ASSERT_LEX_CTX; assert(name != NULL); assert(in_code_ptr != NULL);

    INC_TOKEN = _NAME(name, in_code_ptr, line);

    StateAfterVal(lex_ctx);
}

static void GetOperation(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    switch (CUR_SYM) {
        case L'+': INC_TOKEN = _OP(ADD); INC_SYM; StateBeforeVal(lex_ctx); break;
        case L'-': INC_TOKEN = _OP(SUB); INC_SYM; StateBeforeVal(lex_ctx); break;
        case L'×': INC_TOKEN = _OP(MUL); INC_SYM; StateBeforeVal(lex_ctx); break;
        case L'/': INC_TOKEN = _OP(DIV); INC_SYM; StateBeforeVal(lex_ctx); break;
        case L'^': INC_TOKEN = _OP(POW); INC_SYM; StateBeforeVal(lex_ctx); break;
        case L'←': INC_TOKEN = _OP(ASL); INC_SYM; StateBeforeVal(lex_ctx); break;
        case L'→': INC_TOKEN = _OP(ASR); INC_SYM; StateBeforeVal(lex_ctx); break;
        case L'∧': INC_TOKEN = _OP(AND); INC_SYM; StateBeforeVal(lex_ctx); break;
        case L'∨': INC_TOKEN = _OP(OR); INC_SYM; StateBeforeVal(lex_ctx); break;
        case L'=': INC_TOKEN = _OP(EQ); INC_SYM; StateBeforeVal(lex_ctx); break;
        case L'<':
            INC_SYM;

            if (CUR_SYM == L'=') {
                INC_SYM;

                INC_TOKEN = _OP(EBE);
            }
            else
                INC_TOKEN = _OP(BEL);

            StateBeforeVal(lex_ctx);
            break;
        case L'>':
            INC_SYM;

            if (CUR_SYM == L'=') {
                INC_SYM;

                INC_TOKEN = _OP(EAB);
            }
            else
                INC_TOKEN = _OP(ABO);

            StateBeforeVal(lex_ctx);
            break;
        default:
            LexicalAnalyzerError;
            lex_ctx->error = LEX_ANALYZE_ERROR;
            break;
    }
}

static void GetControl(Lex_ctx_t* lex_ctx) { // STUB
    ASSERT_LEX_CTX;

    bool is_if = true;
    bool is_while = true;

    size_t in_keyword_index = 0;

    while ((is_if || is_while) && (CUR_SYM != L'\0')) {
        if (is_if && (IF_DESIGNATION[in_keyword_index] == L'\0')) {
            is_while = false;
            break;
        }

        if (is_while && (WHILE_DESIGNATION[in_keyword_index] == L'\0')) {
            is_if = false;
            break;
        }

        if (is_if && (CUR_SYM != IF_DESIGNATION[in_keyword_index]))
            is_if = false;

        if (is_while && (CUR_SYM != WHILE_DESIGNATION[in_keyword_index]))
            is_while = false;

        INC_SYM;
        in_keyword_index++;
    }

    if (is_if)
        INC_TOKEN = _OP(IF);
    else if (is_while)
        INC_TOKEN = _OP(WHILE);
    else {
        LexicalAnalyzerError;
        lex_ctx->error = LEX_ANALYZE_ERROR;
        return;
    }

    SkipSpaces(lex_ctx);
    if (CUR_SYM == L'⟨')
        GetLTB(lex_ctx);
    else {
        LexicalAnalyzerError;
        lex_ctx->error = LEX_ANALYZE_ERROR;
    }
}

static void GetRet(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    bool is_if = true;
    bool is_while = true;

    size_t in_keyword_index = 0;

    for (; RET_DESIGNATION[in_keyword_index] == CUR_SYM; INC_SYM, in_keyword_index++);

    if (RET_DESIGNATION[in_keyword_index] != L'\0') {
        LexicalAnalyzerError;
        lex_ctx->error = LEX_ANALYZE_ERROR;
        return;
    }

    INC_TOKEN = _OP(RET);

    SkipSpaces(lex_ctx);

    if (CUR_SYM == L'ˇ')
        GetEnd(lex_ctx);
    else
        StateBeforeVal(lex_ctx);
}

static void GetInit(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _OP(INIT);

    INC_SYM;

    SkipSpaces(lex_ctx);

    GetName(lex_ctx);
}

static void GetNo(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _OP(NO);

    INC_SYM;

    StateBeforeVal(lex_ctx);
}

static void GetOut(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _OP(OUT);

    INC_SYM;

    StateBeforeVal(lex_ctx);
}

static void GetPoi(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _OP(POI);

    INC_SYM;

    StateBeforeVal(lex_ctx);
}

static void GetIn(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _OP(IN);

    INC_SYM;

    StateBeforeVal(lex_ctx);
}

static void GetDem(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _OP(DEM);

    INC_SYM;

    StateBeforeVal(lex_ctx);
}

static void GetLTB(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _SYN(LTB);

    INC_SYM;

    SkipSpaces(lex_ctx);

    if (CUR_SYM == L'⟩')
        GetRTB(lex_ctx);
    else
        StateBeforeVal(lex_ctx);
}

static void GetRTB(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _SYN(RTB);

    INC_SYM;

    SkipSpaces(lex_ctx);

    if (CUR_SYM == L'[')
        GetLQB(lex_ctx);
    else
        StateAfterVal(lex_ctx);
}

static void GetComma(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _SYN(COM);

    INC_SYM;

    StateBeforeVal(lex_ctx);
}

static void GetLQB(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _SYN(LQB);

    INC_SYM;

    return;
}

static void GetRQB(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _SYN(RQB);

    INC_SYM;

    return;
}

static void GetEnd(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    INC_TOKEN = _SYN(END);

    INC_SYM;

    return;
}

static void GetNumber(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    double sign = 1;

    if (CUR_SYM == '-') {
        sign = -1;
        INC_SYM;
    }

    wchar_t* mem_ptr = lex_ctx->in_code_ptr;
    double number = 0;

    while (iswdigit(CUR_SYM)) {
        number = number * 10 + (CUR_SYM - L'0');

        INC_SYM;
    }

    if (CUR_SYM == L'.') {
        INC_SYM;

        double point = 0.1;

        while (iswdigit(CUR_SYM)) {
            number += point * (CUR_SYM - L'0');

            point /= 10;
            INC_SYM;
        }
    }

    if (mem_ptr == lex_ctx->in_code_ptr) {
        LexicalAnalyzerError;
        lex_ctx->error = LEX_ANALYZE_ERROR;
        return;
    }

    INC_TOKEN = _NUM(sign * number);

    StateAfterVal(lex_ctx);
}

static size_t SkipSpaces(Lex_ctx_t* lex_ctx) {
    ASSERT_LEX_CTX;

    size_t result = 0;
    for(; iswspace(CUR_SYM); INC_SYM) {
        if (CUR_SYM == L'\n')
            lex_ctx->line++;

        result++;
    }

    return result;
}
