/*
gen:: =   block '$'
block:: = {def | ctrl | inst}*

def:: =   '#' name head body
    head:: =  '⟨'[par]'⟩'
        par:: = name {'|' name}*
    body:: = '['block']'

ctrl:: =  ("if" | "while") head body
    head:: = '⟨'expr'⟩'
    body:: = '['block']'

inst:: =  ["ret"] [expr] 'ˇ'
expr:: =   and {'∧' and}*
and:: =   cmp {'∨' cmp}*
cmp:: =   asg {('<' | '> | '<=' | '>=' | '=') asg}*
asg:: =   add [("->" | "<-") asg]                    // right associative   [] meaning 0 or 1
add:: =   mul {('+' | '-') mul}*
mul:: =   pow {('×' | '/') pow}*
pow:: =   pref {'^' pref}*
pref:: =  ('>' | OUT)* br
br:: =    ('('expr')') | val
val:: =   func | var | num
func:: =  name '⟨' (expr {'|' expr}*) '⟩'
var:: =   in | ('<' in)
in::  =   init | ('»' init)
init:: =   name | ('#' name)

name:: =  NAME
num:: =   NUM
*/

// FIXME pri vhode v block sozdaetsa novaya oblast vidimosti, pri poyavlenii ] oblast vidimosti prekrashaet sushestvovat

typedef enum {SYN_NORMAL = 0, SYN_ANALYZE_ERROR = 1, SYN_MEMORY_ERROR = 2} Syn_err_t;

struct Syn_ctx_t {
    wchar_t*      code;
    Tree_node_t** token_array;
    size_t        token_index;
    Tree_t*       parse_tree;
    Syn_err_t     error;
};

#undef INC_TOKEN

#define SYN_CTX_ASSERT assert(syn_ctx != NULL); assert(syn_ctx->code != NULL); assert(syn_ctx->token_array != NULL); assert(syn_ctx->parse_tree != NULL);
#define CUR_TOKEN  syn_ctx->token_array[syn_ctx->token_index]
#define NEXT_TOKEN syn_ctx->token_array[syn_ctx->token_index + 1]
#define SUBS_TOKEN syn_ctx->token_array[syn_ctx->token_index + 2]
#define INC_TOKEN  syn_ctx->token_array[syn_ctx->token_index++]  // FIXME cath overflow

#define IS_TER   ((CUR_TOKEN->kind == SYN) && (CUR_TOKEN->value.syn_unit == TER))
#define IS_COM   ((CUR_TOKEN->kind == SYN) && (CUR_TOKEN->value.syn_unit == COM))
#define IS_LTB   ((CUR_TOKEN->kind == SYN) && (CUR_TOKEN->value.syn_unit == LTB))
#define IS_RTB   ((CUR_TOKEN->kind == SYN) && (CUR_TOKEN->value.syn_unit == RTB))
#define IS_LQB   ((CUR_TOKEN->kind == SYN) && (CUR_TOKEN->value.syn_unit == LQB))
#define IS_RQB   ((CUR_TOKEN->kind == SYN) && (CUR_TOKEN->value.syn_unit == RQB))
#define IS_END   ((CUR_TOKEN->kind == SYN) && (CUR_TOKEN->value.syn_unit == END))

#define IS_OR    ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == OR))
#define IS_AND   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == AND))
#define IS_BEL   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == BEL))
#define IS_ABO   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == ABO))
#define IS_EBE   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == EBE))
#define IS_EAB   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == EAB))
#define IS_EQ    ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == EQ))
#define IS_ASL   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == ASL))
#define IS_ASR   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == ASR))
#define IS_ADD   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == ADD))
#define IS_SUB   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == SUB))
#define IS_MUL   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == MUL))
#define IS_DIV   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == DIV))
#define IS_POW   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == POW))
#define IS_DEM   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == DEM))
#define IS_POI   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == POI))
#define IS_INIT  ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == INIT))
#define IS_IN    ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == IN))
#define IS_OUT    ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == OUT))

#define IS_IF    ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == IF))
#define IS_WHILE ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == WHILE))
#define IS_RET   ((CUR_TOKEN->kind == OP) && (CUR_TOKEN->value.operation == RET))

#define IS_NUM   (CUR_TOKEN->kind == NUM)
#define IS_NAME  (CUR_TOKEN->kind == NAME)
#define IS_VAR   IS_NAME
#define IS_FUNC  ((IS_NAME) && ((NEXT_TOKEN->kind == SYN) && (NEXT_TOKEN->value.syn_unit == LTB)))
#define IS_DEF   (IS_INIT && (NEXT_TOKEN->kind == NAME) && ((SUBS_TOKEN->kind == SYN) && (SUBS_TOKEN->value.syn_unit == LTB)))

#define SyntacticalAnalyzerError(expected) fwprintf(stderr, L"syntactical analyzer: syntax error at state <%hs> - expected %ls\n", __func__, expected);\
                                           PrintLocation(syn_ctx->code, CUR_TOKEN->in_code_ptr, CUR_TOKEN->line);

#define CHECK(condition)                         \
    if (!(condition)) {                          \
        SyntacticalAnalyzerError(L"" #condition);\
        syn_ctx->error = SYN_ANALYZE_ERROR;      \
        abort();                                 \
        /*return NULL;*/                         \
    }

Syn_err_t SyntacticAnalyzer(wchar_t* code, Tree_t* parse_tree, Tree_node_t* token_array[]);

static Tree_node_t* GetGen(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetBlock(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetDef(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetDefHead(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetPar(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetCtrl(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetCtrlHead(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetBody(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetInst(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetExpr(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetAnd(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetCmp(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetAsg(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetAdd(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetMul(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetPow(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetPref(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetBr(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetVal(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetFunc(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetCallHead(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetArg(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetVar(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetIn(Syn_ctx_t* syn_ctx);
static Tree_node_t* GetInit(Syn_ctx_t* syn_ctx);


Syn_err_t SyntacticAnalyzer(wchar_t* code, Tree_t* parse_tree, Tree_node_t* token_array[]) {
    assert(code != NULL); assert(parse_tree != NULL); assert(token_array != NULL);

    Syn_ctx_t syn_ctx = {code, token_array, 0, parse_tree, SYN_NORMAL};

    (void)GetGen(&syn_ctx);

    return syn_ctx.error;
}


#undef  DCL_TREE
#undef  IN_CODE_PTR
#undef  LINE
#define DCL_TREE    syn_ctx->parse_tree
#define IN_CODE_PTR CUR_TOKEN->in_code_ptr
#define LINE        CUR_TOKEN->line

static Tree_node_t* GetGen(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    Tree_node_t* root = GetBlock(syn_ctx);

    syn_ctx->parse_tree->root = root;

    CHECK(IS_TER);
    INC_TOKEN;

    return root;
}

static Tree_node_t* GetBlock(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    if (!(IS_RQB || IS_TER)) {
        Tree_node_t* action_node = NULL;

        if (IS_DEF)
            action_node = GetDef(syn_ctx);
        else if (IS_IF || IS_WHILE)
            action_node = GetCtrl(syn_ctx);
        else
            action_node = GetInst(syn_ctx);

        return _ACT(action_node, GetBlock(syn_ctx));
    }
    else
        return NULL;
}

static Tree_node_t* GetDef(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    CHECK(IS_INIT);
    INC_TOKEN;

    CHECK(IS_NAME);
    wchar_t* function_name = CUR_TOKEN->value.name;
    INC_TOKEN;

    Tree_node_t* head_node = GetDefHead(syn_ctx);
    Tree_node_t* body_node = GetBody(syn_ctx);
    return _DEF(function_name, head_node, body_node); // FIXME mojet prosto izmenit kind u tokena s imenem ctobi v token arr ochishat tolko syntax uzli
}

static Tree_node_t* GetDefHead(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    CHECK(IS_LTB);
    INC_TOKEN;

    Tree_node_t* head_node = NULL;

    if (IS_NAME)
        head_node = GetPar(syn_ctx);

    CHECK(IS_RTB);
    INC_TOKEN;

    return head_node;
}

static Tree_node_t* GetPar(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    CHECK(IS_NAME);
    Tree_node_t* param_node = INC_TOKEN;

    if (IS_COM) {
        INC_TOKEN;
        return _PAR(param_node, GetPar(syn_ctx)); // NOTE neopredeleno kuda budet ukazivat in_code_ptr izza poradka vichisleniya
    }
    else
        return _PAR(param_node, NULL);
}

static Tree_node_t* GetCtrl(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    CHECK(IS_IF || IS_WHILE);
    Tree_node_t* control_node = INC_TOKEN;

    Tree_node_t* head_node = GetCtrlHead(syn_ctx);
    Tree_node_t* body_node = GetBody(syn_ctx);
    return Tie(control_node, head_node, body_node);
}

static Tree_node_t* GetCtrlHead(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    CHECK(IS_LTB);
    INC_TOKEN;

    Tree_node_t* head_node = GetExpr(syn_ctx);

    CHECK(IS_RTB);
    INC_TOKEN;

    return head_node;
}

static Tree_node_t* GetBody(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    CHECK(IS_LQB);
    INC_TOKEN;

    Tree_node_t* body_node = GetBlock(syn_ctx);

    CHECK(IS_RQB);
    INC_TOKEN;

    return body_node;
}

static Tree_node_t* GetInst(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    Tree_node_t* inst_node = NULL;

    if (IS_END)
        ;
    else if (IS_RET) {
        Tree_node_t* ret_node = INC_TOKEN;

        if (IS_END)
            inst_node = Tie(ret_node, NULL, NULL);
        else
            inst_node = Tie(ret_node, NULL, GetExpr(syn_ctx));
    }
    else
        inst_node = GetExpr(syn_ctx);


    CHECK(IS_END);
    INC_TOKEN;

    return inst_node;
}

static Tree_node_t* GetExpr(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    Tree_node_t* node = GetAnd(syn_ctx);

    while (IS_OR) {
        Tree_node_t* or_node = INC_TOKEN;

        node = Tie(or_node, node, GetAnd(syn_ctx));
    }

    return node;
}

static Tree_node_t* GetAnd(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    Tree_node_t* node = GetCmp(syn_ctx);

    while (IS_AND) {
        Tree_node_t* and_node = INC_TOKEN;

        node = Tie(and_node, node, GetCmp(syn_ctx));
    }

    return node;
}

static Tree_node_t* GetCmp(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    Tree_node_t* node = GetAsg(syn_ctx);

    while (IS_BEL || IS_ABO || IS_EBE || IS_EAB || IS_EQ) {
        Tree_node_t* cmp_node = INC_TOKEN;

        node = Tie(cmp_node, node, GetAsg(syn_ctx));
    }

    return node;
}

static Tree_node_t* GetAsg(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    Tree_node_t* node = GetAdd(syn_ctx);

    if (IS_ASL || IS_ASR) {
        Tree_node_t* asg_node = INC_TOKEN;

        node = Tie(asg_node, node, GetAsg(syn_ctx));
    }

    return node;
}

static Tree_node_t* GetAdd(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    Tree_node_t* node = GetMul(syn_ctx);

    while (IS_ADD || IS_SUB) {
        Tree_node_t* add_node = INC_TOKEN;

        node = Tie(add_node, node, GetMul(syn_ctx));
    }

    return node;
}

static Tree_node_t* GetMul(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    Tree_node_t* node = GetPow(syn_ctx);

    while (IS_MUL || IS_DIV) {
        Tree_node_t* mul_node = INC_TOKEN;

        node = Tie(mul_node, node, GetPow(syn_ctx));
    }

    return node;
}

static Tree_node_t* GetPow(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    Tree_node_t* node = GetPref(syn_ctx);

    while (IS_POW) {
        Tree_node_t* pow_node = INC_TOKEN;

        node = Tie(pow_node, node, GetPref(syn_ctx));
    }

    return node;
}

static Tree_node_t* GetPref(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    if (IS_OUT || IS_DEM) {
        Tree_node_t* pref_node = INC_TOKEN;

        return Tie(pref_node, NULL, GetPref(syn_ctx));
    }
    else
        return GetBr(syn_ctx);
}

static Tree_node_t* GetBr(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    if (IS_LTB) {
        INC_TOKEN;

        Tree_node_t* expr_node = GetExpr(syn_ctx);

        CHECK(IS_RTB);
        INC_TOKEN;

        return expr_node;
    }
    else
        return GetVal(syn_ctx);
}

static Tree_node_t* GetVal(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    if (IS_FUNC)
        return GetFunc(syn_ctx);
    else if (IS_NUM)
        return INC_TOKEN;
    else
        return GetVar(syn_ctx);
}

static Tree_node_t* GetFunc(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    CHECK(IS_NAME);
    Tree_node_t* function_node = INC_TOKEN;

    return _CALL(function_node, GetCallHead(syn_ctx));
}

static Tree_node_t* GetCallHead(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    CHECK(IS_LTB);
    INC_TOKEN;

    Tree_node_t* head_node = NULL;

    if (!IS_RTB)
        head_node = GetArg(syn_ctx);

    CHECK(IS_RTB);
    INC_TOKEN;

    return head_node;
}

static Tree_node_t* GetArg(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    Tree_node_t* arg_node = GetExpr(syn_ctx);

    if (IS_COM) {
        INC_TOKEN;
        return _ARG(arg_node, GetArg(syn_ctx));
    }
    else
        return _ARG(arg_node, NULL);
}

static Tree_node_t* GetVar(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    if (IS_POI) {
        Tree_node_t* poi_node = INC_TOKEN;

        return Tie(poi_node, NULL, GetIn(syn_ctx));
    }
    else
        return GetIn(syn_ctx);
}

static Tree_node_t* GetIn(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    if (IS_IN) {
        Tree_node_t* in_node = INC_TOKEN;

        return Tie(in_node, NULL, GetInit(syn_ctx));
    }
    else
        return GetInit(syn_ctx);
}

static Tree_node_t* GetInit(Syn_ctx_t* syn_ctx) {
    SYN_CTX_ASSERT;

    if (IS_INIT) {
        Tree_node_t* init_node = INC_TOKEN;

        CHECK(IS_NAME);
        return Tie(init_node, NULL, INC_TOKEN);
    }
    else {
        CHECK(IS_NAME);
        return INC_TOKEN;
    }
}
