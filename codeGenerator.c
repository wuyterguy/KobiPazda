#define MAX_PARAMS_COUNT 20
#define MAX_FUNC_SIZE 128
#define DEFAULT_NESTING_DEPTH 10
#define START_SEGMENT 100

struct Variable_cell_t {
    Variable_cell_t* next;

    wchar_t* name;
    int offset;
};

struct Function_cell_t {
    Function_cell_t* next;

    wchar_t* name;
    int params_count;
    int number; // global
};

struct Name_tab_t {
    const wchar_t* function_name;

    Variable_cell_t* variables_head = NULL; // paranetri funkcii frayma hranatsa sdes je
    int mem_frame_size;
    int frame_size;                 // vizivayemaya funkciya v konce svoego assemblernogo koda sdvient EX tak chtobi otshistit svoi localniye peremennie kotoriye budet schitat compilator

    Function_cell_t* functions_head = NULL;
};

#define Stack_type_t Name_tab_t*
#define STACK_TYPE_SPECIFIER "%p"
#define POISON NULL

#include "Stack.c"

typedef enum {GEN_NORMAL = 0, GEN_MEMORY_ERROR = 1, GEN_UNDEF_REFERENCE_ERROR = 2,
              GEN_ARGS_COUNT_ERROR = 3, GEN_REDEFINE_ERROR = 4,
              GEN_UNKNOWN_OP_ERROR = 5, GEN_INCORRECT_EXPR_ERROR = 6,
              GEN_DECLARE_ERROR = 7, GEN_LVALUE_ERROR = 8}       Gen_err_t;
typedef enum {ERROR_VALUE = -1, R_VALUE = 0, L_VALUE = 1}        Operand_type_t;

struct Gen_ctx_t {
    FILE*     asm_file;
    wchar_t*  code;
    Tree_t*   parse_tree;
    Stack_t*  name_tab_stk;
    int       next_function_number;
    int       next_if_number;
    int       next_while_number;
    int       tabs_count;
    Gen_err_t error;
};

#undef IS_NUM
#undef IS_NAME
#undef IS_ACT
#undef IS_DEF
#undef IS_IF
#undef IS_WHILE
#undef IS_RET
#undef IS_INIT
#undef IS_IN
#undef IS_POI
#undef IS_OUT
#undef IS_DEM
#undef IS_NO
#undef IS_ASL
#undef IS_ASR

#define ASSERT_GEN_CTX assert(gen_ctx != NULL); assert(gen_ctx->code != NULL); assert(gen_ctx->parse_tree != NULL); assert(gen_ctx->name_tab_stk != NULL);
#define CUR_NAME_TAB gen_ctx->name_tab_stk->data[gen_ctx->name_tab_stk->size - 1]

#define PLUS_TAB gen_ctx->tabs_count++;
#define MINUS_TAB gen_ctx->tabs_count--;
#define TAB for (int _i = 0; _i < gen_ctx->tabs_count; _i++, fprintf(gen_ctx->asm_file, "\t"));

#define IS_NUM(node)   ((node != NULL) && (node->kind == NUM))
#define IS_OP(node)    ((node != NULL) && (node->kind == OP))
#define IS_NAME(node)  ((node != NULL) && (node->kind == NAME) && (node->value.name != NULL))
#define IS_UN(node)    (IS_OP(node) && (node->left_branch == NULL) && (node->right_branch != NULL))
#define IS_BIN(node)   (IS_OP(node) && (node->left_branch != NULL) && (node->right_branch != NULL))

#define IS_INIT(node)  (IS_OP(node) && (node->value.operation == INIT) && (node->left_branch == NULL) && IS_NAME(node->right_branch))
#define IS_NO(node)    (IS_UN(node) && (node->value.operation == NO))
#define IS_IN(node)    (IS_UN(node) && (node->value.operation == IN))
#define IS_POI(node)   (IS_UN(node) && (node->value.operation == POI))
#define IS_OUT(node)   (IS_UN(node) && (node->value.operation == OUT))
#define IS_DEM(node)   (IS_UN(node) && (node->value.operation == DEM))
#define IS_ASL(node)   (IS_BIN(node) && (node->value.operation == ASL))
#define IS_ASR(node)   (IS_BIN(node) && (node->value.operation == ASR))

#define IS_ACT(node)   (IS_OP(node) && (node->value.operation == ACT))
#define IS_DEF(node)   ((node != NULL) && (node->kind == DEF) && (node->value.define != NULL))
#define IS_ACT(node)   (IS_OP(node) && (node->value.operation == ACT))
#define IS_IF(node)    (IS_OP(node) && (node->value.operation == IF) && (node->left_branch != NULL))
#define IS_WHILE(node) (IS_OP(node) && (node->value.operation == WHILE) && (node->left_branch != NULL))
#define IS_RET(node)   (IS_OP(node) && (node->value.operation == RET))
#define IS_CALL(node)  (IS_OP(node) && (node->value.operation == CALL) && IS_NAME(node->left_branch))
#define IS_ARG(node)   (IS_OP(node) && (node->value.operation == ARG) && (node->left_branch != NULL))
#define IS_PAR(node)   (IS_OP(node) && (node->value.operation == PAR) && IS_NAME(node->left_branch))

#define CodeGeneratorError(message, object) fwprintf(stderr, L"code generator: %hs - %ls\n", message, object);\
                                            PrintLocation(gen_ctx->code, NODE->in_code_ptr, NODE->line);

struct Operation_calc_t {
    Operation_number_t operation_number;
    Operand_type_t (*OpCalcExpr)(Gen_ctx_t*, Tree_node_t*);
};

Operand_type_t InitCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t InCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t PoiCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t OutCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t DemCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t NoCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t CallCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t AslCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t AsrCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t AddCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t SubCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t MulCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t DivCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t PowCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t BelCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t AboCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t EbeCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t EabCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t EqCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t AndCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t OrCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);

Operation_calc_t OperationsCalc[] = {
    {ADD,  &AddCalcExpr},//B
    {SUB,  &SubCalcExpr},//B
    {MUL,  &MulCalcExpr},//B
    {DIV,  &DivCalcExpr},//B
    {POW,  &PowCalcExpr},//B
    {ASL,  &AslCalcExpr}, //OK
    {ASR,  &AsrCalcExpr}, //OK
    {BEL,  &BelCalcExpr},//B
    {ABO,  &AboCalcExpr},//B
    {EBE,  &EbeCalcExpr},//B
    {EAB,  &EabCalcExpr},//B
    {EQ,   &EqCalcExpr},//B
    {AND,  &AndCalcExpr},//B
    {OR,   &OrCalcExpr},//B
    {DEM,  &DemCalcExpr},  //OK
    {POI,  &PoiCalcExpr},  //OK
    {INIT, &InitCalcExpr}, //OK
    {IN,   &InCalcExpr},   //OK
    {OUT,  &OutCalcExpr},  //OK
    {NO,   &NoCalcExpr}, //OK
    {CALL, &CallCalcExpr}, //OK
};

Gen_err_t GenerateCode(FILE* asm_file, wchar_t* code, Tree_t* parse_tree);

void ActGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node);

void CallGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node);
void PushStaticLink(Gen_ctx_t* gen_ctx, int calling_func_level, int called_func_level);
int  PushArgs(Gen_ctx_t* gen_ctx, Tree_node_t* start_arg_node);
void SetFrame(Gen_ctx_t* gen_ctx, int called_func_args_count);
void DoCall(Gen_ctx_t* gen_ctx, Name_tab_t* tab, int called_func_number, int called_func_args_count);

void DefGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Variable_cell_t* GetParams(Gen_ctx_t* gen_ctx, Tree_node_t* start_param_node, int* p_params_count);
void MakeFuncCode(Gen_ctx_t* gen_ctx, Tree_node_t* def_node, int function_number);

void IfGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node);

void WhileGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node);

void RetGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node);

void ExpressionGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t CalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t CalcNumber(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t CalcVariable(Gen_ctx_t* gen_ctx, Tree_node_t* node);
Operand_type_t BinOpCalcDem(Gen_ctx_t* gen_ctx, Tree_node_t* node, const char* command_designation);

void FreeLocals(Gen_ctx_t* gen_ctx, int locals_variables_count);
void RollBackFrame(Gen_ctx_t* gen_ctx, int locals_variables_count);
void FreeNameTab(Name_tab_t* tab);
int  GetVarFrameLevel(Stack_t* name_tab_stk, wchar_t* variable_name, int* p_var_offset);
int  GetFuncFrameLevel(Stack_t* name_tab_stk, wchar_t* function_name, int* p_func_number, int* p_func_params_count);
void AddVariable(Name_tab_t* tab, wchar_t* variable_name);
void AddFunction(Name_tab_t* tab, wchar_t* function_name, int params_count, int function_number);
Variable_cell_t* InitVariable(Variable_cell_t* next, wchar_t* variable_name, int offset);
Function_cell_t* InitFunction(Function_cell_t* next, wchar_t* function_name, int params_count, int function_number);
void CutVariable(Name_tab_t* tab);
void CutFunction(Name_tab_t* tab);
bool IsVarDefined(Stack_t* name_tab_stk, wchar_t* variable_name);
bool IsFuncDefined(Stack_t* name_tab_stk, wchar_t* function_name);


Gen_err_t GenerateCode(FILE* asm_file, wchar_t* code, Tree_t* parse_tree) {
    assert(asm_file != NULL); assert(code != NULL); assert(parse_tree != NULL);

    STACK_INIT(name_tab_stk, DEFAULT_NESTING_DEPTH);
    if (name_tab_stk == NULL)
        return GEN_MEMORY_ERROR;

    Name_tab_t global_tab = {L"global space", NULL, 0, 0, NULL};

    StackPush(name_tab_stk, &global_tab);

    Gen_ctx_t gen_ctx = {asm_file, code, parse_tree, name_tab_stk, 1, 1, 1, 0, GEN_NORMAL};

    fprintf(gen_ctx.asm_file, "PUSH %d\t# set frame at correct segment\n", START_SEGMENT);
    fprintf(gen_ctx.asm_file, "SET BX\n");
    fprintf(gen_ctx.asm_file, "PUSH BX\n");
    fprintf(gen_ctx.asm_file, "PUSH 1\n");
    fprintf(gen_ctx.asm_file, "ADD\n");
    fprintf(gen_ctx.asm_file, "SET EX\n\n");

    ActGenCode(&gen_ctx, parse_tree->root);

    fprintf(gen_ctx.asm_file, "HLT\n");

    FreeNameTab(&global_tab);

    StackDestroy(name_tab_stk);

    return gen_ctx.error;
}


#undef NODE
#define NODE node

void ActGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX;

    if (node != NULL) {
        assert(node->kind == OP); assert(node->value.operation == ACT);

        if (IS_DEF(node->left_branch))
            DefGenCode(gen_ctx, node->left_branch);
        else if (IS_IF(node->left_branch))
            IfGenCode(gen_ctx, node->left_branch);
        else if (IS_WHILE(node->left_branch))
            WhileGenCode(gen_ctx, node->left_branch);
        else if (IS_RET(node->left_branch))
            RetGenCode(gen_ctx, node->left_branch);
        else if (node->left_branch != NULL)
            ExpressionGenCode(gen_ctx, node->left_branch);
        else {
            TAB; fprintf(gen_ctx->asm_file, "# empty instruction\n");
        }

        ActGenCode(gen_ctx, node->right_branch);
    }
}


void CallGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_CALL(node));

    int called_func_number = 0;
    int called_func_params_count = 0;
    int called_func_level  = GetFuncFrameLevel(gen_ctx->name_tab_stk, node->left_branch->value.name,
                                               &called_func_number, &called_func_params_count);

    if (called_func_level < 0) {
        CodeGeneratorError("undefined reference", node->left_branch->value.name);
        gen_ctx->error = GEN_UNDEF_REFERENCE_ERROR;
        return;
    }

    int calling_func_level = gen_ctx->name_tab_stk->size;

    PushStaticLink(gen_ctx, calling_func_level, called_func_level);
    int called_func_args_count = PushArgs(gen_ctx, node->right_branch);
    SetFrame(gen_ctx, called_func_args_count);

    if (called_func_args_count != called_func_params_count) {
        CodeGeneratorError("incorrect arguments count", node->left_branch->value.name);
        gen_ctx->error = GEN_ARGS_COUNT_ERROR;
        return;
    }

    DoCall(gen_ctx, CUR_NAME_TAB, called_func_number, called_func_args_count);
}

void PushStaticLink(Gen_ctx_t* gen_ctx, int calling_func_level, int called_func_level) {
    ASSERT_GEN_CTX;

    TAB; fprintf(gen_ctx->asm_file, "PUSH BX\t# set current static link\n");
    TAB; fprintf(gen_ctx->asm_file, "SET [EX]\n\n");

    for (int i = 0; i < (calling_func_level - called_func_level); i++) {
        TAB; fprintf(gen_ctx->asm_file, "PUSH [EX]\t# static link descent\n\n");
        TAB; fprintf(gen_ctx->asm_file, "SET PX\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH [PX]\n");
        TAB; fprintf(gen_ctx->asm_file, "SET [EX]\n\n");
    }

    TAB; fprintf(gen_ctx->asm_file, "PUSH [EX]\t# save result link at stack\n\n");
}

int PushArgs(Gen_ctx_t* gen_ctx, Tree_node_t* start_arg_node) {
    ASSERT_GEN_CTX;

    int called_func_args_count = 0;
    for (Tree_node_t* arg_node = start_arg_node; arg_node != NULL;
         arg_node = arg_node->right_branch) {
        assert(IS_ARG(arg_node));

        TAB; fprintf(gen_ctx->asm_file, "# argument %d\n", called_func_args_count + 1);
        ExpressionGenCode(gen_ctx, arg_node->left_branch); //vse agrumenti zapusheni no lejat v obratnom poradke

        called_func_args_count++;
    }

    return called_func_args_count;
}

void SetFrame(Gen_ctx_t* gen_ctx, int called_func_args_count) {
    ASSERT_GEN_CTX;

    for (int offset = called_func_args_count; offset >= 0; offset--) {
        TAB; fprintf(gen_ctx->asm_file, "SET [EX+%d]\t# passing arguments from stack in required order\n", offset);
    }
}

void DoCall(Gen_ctx_t* gen_ctx, Name_tab_t* tab, int called_func_number, int called_func_args_count) {
    ASSERT_GEN_CTX; assert(tab != NULL);

    TAB; fprintf(gen_ctx->asm_file, "PUSH BX\t# leave calling func frame\n"); // BX += (calling funk param count + 1(static_link))
    TAB; fprintf(gen_ctx->asm_file, "PUSH %d\n", tab->frame_size + 1);
    TAB; fprintf(gen_ctx->asm_file, "ADD\n");
    TAB; fprintf(gen_ctx->asm_file, "SET BX\n\n");

    TAB; fprintf(gen_ctx->asm_file, "PUSH EX\t# setting the end of called func frame\n"); // EX += (called func args count + 1(static_link))
    TAB; fprintf(gen_ctx->asm_file, "PUSH %d\n", called_func_args_count + 1);
    TAB; fprintf(gen_ctx->asm_file, "ADD\n");
    TAB; fprintf(gen_ctx->asm_file, "SET EX\n\n");

    TAB; fprintf(gen_ctx->asm_file, "CALL :func_%d\n", called_func_number);

    TAB; fprintf(gen_ctx->asm_file, "PUSH BX\t# back to calling func frame\n"); // BX -= (calling funk param count + 1(static_link))
    TAB; fprintf(gen_ctx->asm_file, "PUSH %d\n", tab->frame_size + 1);
    TAB; fprintf(gen_ctx->asm_file, "SUB\n");
    TAB; fprintf(gen_ctx->asm_file, "SET BX\n\n");

    TAB; fprintf(gen_ctx->asm_file, "PUSH EX\t# setting the end of calling func frame\n"); // EX -= (called func args count + 1(static_link))
    TAB; fprintf(gen_ctx->asm_file, "PUSH %d\n", called_func_args_count + 1);
    TAB; fprintf(gen_ctx->asm_file, "SUB\n");
    TAB; fprintf(gen_ctx->asm_file, "SET EX\n\n");
}


void DefGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_DEF(node));

    if (IsFuncDefined(gen_ctx->name_tab_stk, node->value.define)) {
        CodeGeneratorError("re-identification of function", node->value.define);
        gen_ctx->error = GEN_REDEFINE_ERROR;
        return;
    }

    int params_count = 0;
    Variable_cell_t* variables_head = GetParams(gen_ctx, node->left_branch, &params_count);

    int function_number = gen_ctx->next_function_number++;

    AddFunction(CUR_NAME_TAB, node->value.define, params_count, function_number);

    Name_tab_t new_tab = {node->value.define, variables_head, params_count, params_count, NULL};

    StackPush(gen_ctx->name_tab_stk, &new_tab);

    MakeFuncCode(gen_ctx, node, function_number);

    FreeNameTab(CUR_NAME_TAB);

    StackPop(gen_ctx->name_tab_stk);
}

#undef NODE
#define NODE param_node->left_branch

Variable_cell_t* GetParams(Gen_ctx_t* gen_ctx, Tree_node_t* start_param_node, int* p_params_count) {
    ASSERT_GEN_CTX; assert(p_params_count != NULL);

    Variable_cell_t* variables_head = NULL;

    int params_count = 0;
    for (Tree_node_t* param_node = start_param_node; param_node != NULL;
         param_node = param_node->right_branch) {
        assert(IS_PAR(param_node));

        if (IsVarDefined(gen_ctx->name_tab_stk, param_node->left_branch->value.name)) {
            CodeGeneratorError("re-identification in parameters of variable", param_node->left_branch->value.name);
            gen_ctx->error = GEN_REDEFINE_ERROR;
            return variables_head;
        }
        for (Variable_cell_t* i_variable_cell = variables_head; i_variable_cell != NULL; i_variable_cell = i_variable_cell->next) {
            if (wcscmp(param_node->left_branch->value.name, i_variable_cell->name) == 0) {
                CodeGeneratorError("re-identification in parameters of parameter", param_node->left_branch->value.name);
                gen_ctx->error = GEN_REDEFINE_ERROR;
                return variables_head;
            }
        }

        Variable_cell_t* new_variables_head =
                         InitVariable(variables_head, param_node->left_branch->value.name, params_count + 1);
        if (new_variables_head == NULL) {
            PrintErrorMessage("failed to allocate memory", new_variables_head);
            *p_params_count = params_count;
            return variables_head;
        }
        variables_head = new_variables_head;

        params_count++;
    }

    *p_params_count = params_count;
    return variables_head;
}

#undef NODE
#define NODE node

void MakeFuncCode(Gen_ctx_t* gen_ctx, Tree_node_t* def_node, int function_number) {
    ASSERT_GEN_CTX; assert(IS_DEF(def_node));

    TAB; fprintf(gen_ctx->asm_file, "JUMP :skip_%d\n", function_number);
    TAB; fprintf(gen_ctx->asm_file, ":func_%d\t# %ls\n\n", function_number, def_node->value.name);

    PLUS_TAB;
    ActGenCode(gen_ctx, def_node->right_branch);
    MINUS_TAB;

    TAB; fprintf(gen_ctx->asm_file, "# normal termination, free parameters of %ls\n", CUR_NAME_TAB->function_name);
    RollBackFrame(gen_ctx, CUR_NAME_TAB->frame_size - CUR_NAME_TAB->mem_frame_size);

    TAB; fprintf(gen_ctx->asm_file, "PUSH 0\t# normal termination\n");
    TAB; fprintf(gen_ctx->asm_file, "SET VX\n");
    TAB; fprintf(gen_ctx->asm_file, "RET\n");
    TAB; fprintf(gen_ctx->asm_file, ":skip_%d\n\n", function_number);
}


void IfGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_IF(node));

    int if_number = gen_ctx->next_if_number++;

    int mem_frame_size = CUR_NAME_TAB->frame_size;

    TAB; fprintf(gen_ctx->asm_file, "# if condition\n");
    ExpressionGenCode(gen_ctx, node->left_branch);
    TAB; fprintf(gen_ctx->asm_file, "PUSH 0\n");
    TAB; fprintf(gen_ctx->asm_file, "JNE :if_%d\n", if_number);
    TAB; fprintf(gen_ctx->asm_file, "JUMP :end_if_%d\n\n", if_number);

    TAB; fprintf(gen_ctx->asm_file, ":if_%d\n\n", if_number);

    PLUS_TAB;
    ActGenCode(gen_ctx, node->right_branch);
    MINUS_TAB;

    FreeLocals(gen_ctx, CUR_NAME_TAB->frame_size - mem_frame_size);

    TAB; fprintf(gen_ctx->asm_file, ":end_if_%d\n\n", if_number);
}


void WhileGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_WHILE(node));

    int while_number = gen_ctx->next_while_number++;

    int mem_frame_size = CUR_NAME_TAB->frame_size;

    TAB; fprintf(gen_ctx->asm_file, ":cycle_while_%d\n", while_number);
    TAB; fprintf(gen_ctx->asm_file, "# while condition\n");
    ExpressionGenCode(gen_ctx, node->left_branch);
    TAB; fprintf(gen_ctx->asm_file, "PUSH 0\n");
    TAB; fprintf(gen_ctx->asm_file, "JNE :while_%d\n", while_number);
    TAB; fprintf(gen_ctx->asm_file, "JUMP :end_while_%d\n\n", while_number);

    TAB; fprintf(gen_ctx->asm_file, ":while_%d\n\n", while_number);

    PLUS_TAB;
    ActGenCode(gen_ctx, node->right_branch);
    MINUS_TAB;

    FreeLocals(gen_ctx, CUR_NAME_TAB->frame_size - mem_frame_size);

    TAB; fprintf(gen_ctx->asm_file, "JUMP :cycle_while_%d\n\n", while_number);

    TAB; fprintf(gen_ctx->asm_file, ":end_while_%d\n\n", while_number);
}


void RetGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_RET(node));

    if (node->right_branch != NULL) {
        ExpressionGenCode(gen_ctx, node->right_branch);

        TAB; fprintf(gen_ctx->asm_file, "# free parameters of %ls\n", CUR_NAME_TAB->function_name);
        RollBackFrame(gen_ctx, CUR_NAME_TAB->frame_size - CUR_NAME_TAB->mem_frame_size);

        TAB; fprintf(gen_ctx->asm_file, "SET RX\t# set returned value\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH 1\n");
        TAB; fprintf(gen_ctx->asm_file, "SET VX\n");
    }
    else {
        TAB; fprintf(gen_ctx->asm_file, "# free parameters of %ls\n", CUR_NAME_TAB->function_name);
        RollBackFrame(gen_ctx, CUR_NAME_TAB->frame_size - CUR_NAME_TAB->mem_frame_size);

        TAB; fprintf(gen_ctx->asm_file, "PUSH 0\t# return void\n");
        TAB; fprintf(gen_ctx->asm_file, "SET VX\n");
    }

    TAB; fprintf(gen_ctx->asm_file, "RET\n\n");
}


void ExpressionGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(node != NULL);

    if (CalcExpr(gen_ctx, node) == L_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "SET AX\t# take lvalue value\n\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH [AX]\n");
    }

    if (IS_ACT(node->parent)) {
        TAB; fprintf(gen_ctx->asm_file, "SET DX\t# clearing stack\n\n");
    }
}

Operand_type_t CalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    if (IS_NUM(node))
        return CalcNumber(gen_ctx, node);
    else if (IS_NAME(node))
        return CalcVariable(gen_ctx, node);
    else if (IS_OP(node)) {
        for (int op_index = 0; op_index < (sizeof(OperationsCalc) / sizeof(Operation_calc_t));
            op_index++) {
            if (OperationsCalc[op_index].operation_number == node->value.operation)
                return OperationsCalc[op_index].OpCalcExpr(gen_ctx, node);
        }

        wchar_t w_func[MAX_FUNC_SIZE];
        mbstowcs(w_func, __func__, MAX_FUNC_SIZE);
        CodeGeneratorError("unknow operation", w_func);
        gen_ctx->error = GEN_UNKNOWN_OP_ERROR;
        return ERROR_VALUE;
    }
    else {
        wchar_t w_func[MAX_FUNC_SIZE];
        mbstowcs(w_func, __func__, MAX_FUNC_SIZE);
        CodeGeneratorError("incorrect expression", w_func);
        gen_ctx->error = GEN_INCORRECT_EXPR_ERROR;
        return ERROR_VALUE;
    }
}

Operand_type_t CalcNumber(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_NUM(node));

    TAB; fprintf(gen_ctx->asm_file, "PUSH %lf\t# number\n\n", node->value.number);

    return R_VALUE;
}

Operand_type_t CalcVariable(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_NAME(node));

    int offset = 0;
    int var_level = GetVarFrameLevel(gen_ctx->name_tab_stk, node->value.name, &offset);
    if (var_level < 0) {
        CodeGeneratorError("was not declareted in this scope", node->value.name);
        gen_ctx->error = GEN_DECLARE_ERROR;
        return ERROR_VALUE;
    }

    int cur_level = gen_ctx->name_tab_stk->size;

    TAB; fprintf(gen_ctx->asm_file, "PUSH BX\t# variable, get current static link\n");

    for (int i = 0; i < (cur_level - var_level); i++) {
        TAB; fprintf(gen_ctx->asm_file, "SET AX\t# static link decent\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH [AX]\n");
    }

    TAB; fprintf(gen_ctx->asm_file, "PUSH %d\t# offset\n", offset);
    TAB; fprintf(gen_ctx->asm_file, "ADD\n\n");

    return L_VALUE;
}

Operand_type_t InitCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_INIT(node));

    if (IsVarDefined(gen_ctx->name_tab_stk, node->right_branch->value.name)) {
        CodeGeneratorError("re-identification of variable", node->right_branch->value.name);
        gen_ctx->error = GEN_REDEFINE_ERROR;
        return ERROR_VALUE;
    }

    AddVariable(CUR_NAME_TAB, node->right_branch->value.name);
    TAB; fprintf(gen_ctx->asm_file, "PUSH EX\t# init, frame expansion by local variable\n");
    TAB; fprintf(gen_ctx->asm_file, "PUSH 1\n");
    TAB; fprintf(gen_ctx->asm_file, "ADD\n");
    TAB; fprintf(gen_ctx->asm_file, "SET EX\n\n");

    TAB; fprintf(gen_ctx->asm_file, "PUSH BX\t# new local variable address\n");
    TAB; fprintf(gen_ctx->asm_file, "PUSH %d\n", CUR_NAME_TAB->frame_size);
    TAB; fprintf(gen_ctx->asm_file, "ADD\n\n");

    return L_VALUE;
}

Operand_type_t InCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_IN(node));

    if (CalcExpr(gen_ctx, node->right_branch) == L_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "SET AX\t# in\n");
        TAB; fprintf(gen_ctx->asm_file, "IN\n");
        TAB; fprintf(gen_ctx->asm_file, "SET [AX]\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH AX\n\n");

        return L_VALUE;
    }
    else {
        wchar_t w_func[MAX_FUNC_SIZE];
        mbstowcs(w_func, __func__, MAX_FUNC_SIZE);
        CodeGeneratorError("in require lvalue as operand", w_func);
        gen_ctx->error = GEN_LVALUE_ERROR;
        return ERROR_VALUE;
    }
}

Operand_type_t PoiCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_POI(node));

    if (CalcExpr(gen_ctx, node->right_branch) == L_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "# POI\n\n");

        return R_VALUE;
    }
    else {
        wchar_t w_func[MAX_FUNC_SIZE];
        mbstowcs(w_func, __func__, MAX_FUNC_SIZE);
        CodeGeneratorError("getting aggress operator require lvalue as operand", w_func);
        gen_ctx->error = GEN_LVALUE_ERROR;
        return ERROR_VALUE;
    }
}

Operand_type_t OutCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_OUT(node));

    Operand_type_t operand_type = CalcExpr(gen_ctx, node->right_branch);
    if (operand_type == L_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "SET AX\t# out lvalue\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH [AX]\n");
        TAB; fprintf(gen_ctx->asm_file, "OUT\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH AX\n\n");
    }
    else if (operand_type == R_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "SET MX\t# out rvalue\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH MX\n");
        TAB; fprintf(gen_ctx->asm_file, "OUT\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH MX\n\n");
    }

    return operand_type;
}

Operand_type_t DemCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_DEM(node));

    Operand_type_t operand_type = CalcExpr(gen_ctx, node->right_branch);
    if (operand_type == L_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "SET AX\t# take lvalue value\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH [AX]\n\n");

        TAB; fprintf(gen_ctx->asm_file, "# DEM\n\n");

        return L_VALUE;
    }
    else if (operand_type == R_VALUE) { // FIXME mojno otdat perviye 100 yacheek pod svobodnoye polzovaniye i proverat v runtime chto pri razimenovivanii ispolzuetsa adress ottuda
        TAB; fprintf(gen_ctx->asm_file, "# DEM\n\n");

        return L_VALUE;
    }
    else
        return ERROR_VALUE;
}

Operand_type_t NoCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_NO(node));

    Operand_type_t operand_type = CalcExpr(gen_ctx, node->right_branch);
    if (operand_type == L_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "SET AX\t# take lvalue value\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH [AX]\n\n");
    }
    else if (operand_type == R_VALUE)
        ;
    else
        return ERROR_VALUE;

    TAB; fprintf(gen_ctx->asm_file, "NO\n\n");

    return R_VALUE;
}

Operand_type_t CallCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_CALL(node));

    CallGenCode(gen_ctx, node);
    TAB; fprintf(gen_ctx->asm_file, "PUSH RX\n"); // FIXME sdelat proverku VX != 0 v runtime

    return R_VALUE;
}

Operand_type_t AslCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_ASL(node));

    if (CalcExpr(gen_ctx, node->left_branch) == L_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "SET MX\t# asl mem left operand address\n\n");

        Operand_type_t right_operand_type = CalcExpr(gen_ctx, node->right_branch);
        if (right_operand_type == L_VALUE) {
            TAB; fprintf(gen_ctx->asm_file, "SET AX\t# take lvalue value\n");
            TAB; fprintf(gen_ctx->asm_file, "PUSH [AX]\n");
        }
        else if (right_operand_type == R_VALUE)
            ;
        else
            return ERROR_VALUE;

        TAB; fprintf(gen_ctx->asm_file, "SET [MX]\t# asl assignment\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH MX\n\n");

        return L_VALUE;
    }
    else {
        wchar_t w_func[MAX_FUNC_SIZE];
        mbstowcs(w_func, __func__, MAX_FUNC_SIZE);
        CodeGeneratorError("to left assignment operator require lvalue as left operand", w_func);
        gen_ctx->error = GEN_LVALUE_ERROR;
        return ERROR_VALUE;
    }
}

Operand_type_t AsrCalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_ASR(node));

    if (CalcExpr(gen_ctx, node->right_branch) == L_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "SET MX\t# asr mem right operand address\n\n");

        Operand_type_t left_operand_type = CalcExpr(gen_ctx, node->left_branch);
        if (left_operand_type == L_VALUE) {
            TAB; fprintf(gen_ctx->asm_file, "SET AX\t# take lvalue value\n");
            TAB; fprintf(gen_ctx->asm_file, "PUSH [AX]\n");
        }
        else if (left_operand_type == R_VALUE)
            ;
        else
            return ERROR_VALUE;

        TAB; fprintf(gen_ctx->asm_file, "SET [MX]\t# asr assignment\n");
        TAB; fprintf(gen_ctx->asm_file, "PUSH MX\n\n");

        return L_VALUE;
    }
    else {
        wchar_t w_func[MAX_FUNC_SIZE];
        mbstowcs(w_func, __func__, MAX_FUNC_SIZE);
        CodeGeneratorError("to right assignment operator require lvalue as right operand", w_func);
        gen_ctx->error = GEN_LVALUE_ERROR;
        return ERROR_VALUE;
    }
}

#define OP_CALC_EXPR(func_prefix, operation_number, command)                                \
Operand_type_t func_prefix ## CalcExpr(Gen_ctx_t* gen_ctx, Tree_node_t* node) {             \
    ASSERT_GEN_CTX; assert(IS_BIN(node)); assert(node->value.operation == operation_number);\
                                                                                            \
    return BinOpCalcDem(gen_ctx, node, #command);                                           \
}

OP_CALC_EXPR(Add, ADD, ADD)
OP_CALC_EXPR(Sub, SUB, SUB)
OP_CALC_EXPR(Mul, MUL, MUL)
OP_CALC_EXPR(Div, DIV, DIV)
OP_CALC_EXPR(Pow, POW, POW)
OP_CALC_EXPR(Bel, BEL, BEL)
OP_CALC_EXPR(Abo, ABO, ABO)
OP_CALC_EXPR(Ebe, EBE, EBE)
OP_CALC_EXPR(Eab, EAB, EAB)
OP_CALC_EXPR(Eq,  EQ,  EQ)
OP_CALC_EXPR(And, AND, AND)
OP_CALC_EXPR(Or,  OR,  OR)

Operand_type_t BinOpCalcDem(Gen_ctx_t* gen_ctx, Tree_node_t* node, const char* command_designation) {
    ASSERT_GEN_CTX; assert(IS_BIN(node)); assert(command_designation != NULL);

    Operand_type_t left_operand_type = CalcExpr(gen_ctx, node->left_branch);
    if (left_operand_type == L_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "SET AX\t# %s left operand take lvalue value\n", command_designation);
        TAB; fprintf(gen_ctx->asm_file, "PUSH [AX]\n\n");
    }
    else if (left_operand_type == R_VALUE)
        ;
    else
        return ERROR_VALUE;

    Operand_type_t right_operand_type = CalcExpr(gen_ctx, node->right_branch);
    if (right_operand_type == L_VALUE) {
        TAB; fprintf(gen_ctx->asm_file, "SET AX\t# %s right operand take lvalue value\n", command_designation);
        TAB; fprintf(gen_ctx->asm_file, "PUSH [AX]\n\n");
    }
    else if (right_operand_type == R_VALUE)
        ;
    else
        return ERROR_VALUE;

    TAB; fprintf(gen_ctx->asm_file, "%s\t# bin operation\n\n", command_designation);

    return R_VALUE;
}


void FreeLocals(Gen_ctx_t* gen_ctx, int locals_variables_count) { //EX -= (CUR_NAME_TAB->frame_size - mem_frame_size) // free local variables
    ASSERT_GEN_CTX;

    TAB; fprintf(gen_ctx->asm_file, "# free locals\n");
    RollBackFrame(gen_ctx, locals_variables_count);

    for (int i = 0; i < (locals_variables_count); i++)
        CutVariable(CUR_NAME_TAB);

    CUR_NAME_TAB->frame_size = CUR_NAME_TAB->frame_size - locals_variables_count;
}

void RollBackFrame(Gen_ctx_t* gen_ctx, int locals_variables_count) {
    ASSERT_GEN_CTX;

    TAB; fprintf(gen_ctx->asm_file, "PUSH EX\n");
    TAB; fprintf(gen_ctx->asm_file, "PUSH %d\n", locals_variables_count);
    TAB; fprintf(gen_ctx->asm_file, "SUB\n");
    TAB; fprintf(gen_ctx->asm_file, "SET EX\n\n");
}

void FreeNameTab(Name_tab_t* tab) {
    assert(tab != NULL);

    for (Variable_cell_t* i_variable_cell = tab->variables_head;
         i_variable_cell != NULL; ) {
        Variable_cell_t* mem_next = i_variable_cell->next;

        free(i_variable_cell);

        i_variable_cell = mem_next;
    }

    for (Function_cell_t* i_function_cell = tab->functions_head;
         i_function_cell != NULL; ) {
        Function_cell_t* mem_next = i_function_cell->next;

        free(i_function_cell);

        i_function_cell = mem_next;
    }
}

int GetVarFrameLevel(Stack_t* name_tab_stk, wchar_t* variable_name, int* p_var_offset) {
    assert(name_tab_stk != NULL); assert(variable_name != NULL); assert(p_var_offset != NULL);

    for (int level = 1; level <= name_tab_stk->size; level++) {
        for (Variable_cell_t* i_variable_cell = name_tab_stk->data[level - 1]->variables_head;
             i_variable_cell != NULL; i_variable_cell = i_variable_cell->next) {
            if (wcscmp(variable_name, i_variable_cell->name) == 0) {
                *p_var_offset = i_variable_cell->offset;
                return level;
            }
        }
    }

    *p_var_offset = -1;
    return -1;
}

int GetFuncFrameLevel(Stack_t* name_tab_stk, wchar_t* function_name,
                  int* p_func_number, int* p_func_params_count) {
    assert(name_tab_stk != NULL); assert(function_name != NULL); assert(p_func_number != NULL); assert(p_func_params_count != NULL);

    for (int level = 1; level <= name_tab_stk->size; level++) {
        for (Function_cell_t* i_function_cell = name_tab_stk->data[level - 1]->functions_head;
             i_function_cell != NULL; i_function_cell = i_function_cell->next) {
            if (wcscmp(function_name, i_function_cell->name) == 0) {
                *p_func_number = i_function_cell->number;
                *p_func_params_count = i_function_cell->params_count;
                return level;
            }
        }
    }

    *p_func_number = -1;
    *p_func_params_count = -1;
    return -1;
}

void AddVariable(Name_tab_t* tab, wchar_t* variable_name) {
    assert(tab != NULL); assert(variable_name != NULL);

    Variable_cell_t* new_variables_head =
                     InitVariable(tab->variables_head, variable_name, tab->frame_size + 1);
    if (new_variables_head == NULL) {
        PrintErrorMessage("failed to allocate memory", new_variables_head);
        return;
    }

    tab->variables_head = new_variables_head;

    tab->frame_size++;
}

void AddFunction(Name_tab_t* tab, wchar_t* function_name, int params_count, int function_number) {
    assert(tab != NULL); assert(function_name != NULL);

    Function_cell_t* new_functions_head =
                     InitFunction(tab->functions_head, function_name, params_count, function_number);
    if (new_functions_head == NULL) {
        PrintErrorMessage("failed to allocate memory", new_functions_head);
        return;
    }

    tab->functions_head = new_functions_head;
}

Variable_cell_t* InitVariable(Variable_cell_t* next, wchar_t* variable_name, int offset) {
    assert(variable_name != NULL);

    Variable_cell_t* new_variable = (Variable_cell_t*)malloc(sizeof(Variable_cell_t));
    if (new_variable == NULL)
        return NULL;

    *new_variable = {next, variable_name, offset};

    return new_variable;
}

Function_cell_t* InitFunction(Function_cell_t* next, wchar_t* function_name, int params_count, int function_number) {
    assert(function_name != NULL);

    Function_cell_t* new_function = (Function_cell_t*)malloc(sizeof(Function_cell_t));
    if (new_function == NULL)
        return NULL;

    *new_function = {next, function_name, params_count, function_number};

    return new_function;
}

void CutVariable(Name_tab_t* tab) {
    assert(tab != NULL);

    if (tab->variables_head != NULL) {
        Variable_cell_t* mem_next = tab->variables_head->next;

        free(tab->variables_head);

        tab->variables_head = mem_next;
    }
}

void CutFunction(Name_tab_t* tab) {
    assert(tab != NULL);

    if (tab->functions_head != NULL) {
        Function_cell_t* mem_next = tab->functions_head->next;

        free(tab->functions_head);

        tab->functions_head = mem_next;
    }
}

bool IsVarDefined(Stack_t* name_tab_stk, wchar_t* variable_name) {
    assert(name_tab_stk != NULL); assert(variable_name != NULL);

    for (int level = 1; level <= name_tab_stk->size; level++) {
        for (Variable_cell_t* i_variable_cell = name_tab_stk->data[level - 1]->variables_head;
             i_variable_cell != NULL; i_variable_cell = i_variable_cell->next) {
            if (wcscmp(variable_name, i_variable_cell->name) == 0)
                return true;
        }
    }

    return false;
}

bool IsFuncDefined(Stack_t* name_tab_stk, wchar_t* function_name) {
    assert(name_tab_stk != NULL); assert(function_name != NULL);

    for (int level = 1; level <= name_tab_stk->size; level++) {
        for (Function_cell_t* i_function_cell = name_tab_stk->data[level - 1]->functions_head;
             i_function_cell != NULL; i_function_cell = i_function_cell->next) {
            if (wcscmp(function_name, i_function_cell->name) == 0)
                return true;
        }
    }

    return false;
}
