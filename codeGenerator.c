#define MAX_PARAMS_COUNT 20
#define DEFAULT_NESTING_DEPTH 10
#define START_SEGMENT 0

struct Variable_cell_t {
    Variable_cell_t* next;

    wchar_t* name;
    size_t offset;
};

struct Function_cell_t {
    Function_cell_t* next;

    wchar_t* name;
    int params_count;
    int number; // global
};

struct Name_tab_t {
    wchar_t* function_name;

    Variable_cell_t* variables_head = NULL; // paranetri funkcii frayma hranatsa sdes je
    int mem_frame_size;
    int frame_size;                 // vizivayemaya funkciya v konce svoego assemblernogo koda sdvient EX tak chtobi otshistit svoi localniye peremennie kotoriye budet schitat compilator

    Function_cell_t* functions_head = NULL;
};

#define Stack_type_t Name_tab_t*
#define STACK_TYPE_SPECIFIER "%p"
#define POISON NULL

#include "Stack.c"

static FILE* Asm_file = NULL;
#define ASM_FILE_NAME "assembler_code.txt"

typedef enum {GEN_NORMAL = 0, GEN_MEMORY_ERROR = 1, GEN_UNDEF_REFERENCE_ERROR = 2,
              GEN_ARGS_COUNT_ERROR = 3, GEN_REDEFINE_ERROR = 4} Gen_err_t;

struct Gen_ctx_t {
    wchar_t*  code
    Tree_t*   parse_tree;
    Stack_t*  name_tab_stk;
    int       next_function_number;
    int       next_if_number;
    int       next_while_number;
    int       tabs_count;
    Gen_err_t error;
};

#define ASSERT_GEN_CTX assert(gen_ctx != NULL); assert(gen_ctx->code != NULL); assert(gen_ctx->parse_tree != NULL); assert(gen_ctx->frame_stk != NULL);
#define CUR_NAME_TAB gen_ctx->name_tab_stk->data[gen_ctx->name_tab_stk->size - 1]

//EX -= (CUR_NAME_TAB->frame_size - mem_frame_size) // free local variables
#define FREE_LOCALS TAB; fprintf(Asm_file, "PUSH EX\n");                                                          \
                    TAB; fprintf(Asm_file, "PUSH %d\n", CUR_NAME_TAB->frame_size - CUR_NAME_TAB->mem_frame_size); \
                    TAB; fprintf(Asm_file, "SUB\n");                                                              \
                    TAB; fprintf(Asm_file, "SET EX\n\n");

#define PLUS_TAB gen_ctx->tabs_count++;
#define MINUS_TAB gen_ctx->tabs_count--;
#define TAB for (int _i = 0; _i < gen_ctx->tabs_count; _i++, fprintf(Asm_file, "\t"));

#define IS_NAME(node)  ((node != NULL) && (node->kind == NAME) && (node->value.name != NULL))

#define IS_DEF(node)   ((node != NULL) && (node->kind == DEF) && (node->value.define != NULL))
#define IS_IF(node)    ((node != NULL) && (node->kind == OP) && (node->value.operation == IF) && (node->left_branch != NULL))
#define IS_WHILE(node) ((node != NULL) && (node->kind == OP) && (node->value.operation == WHILE) && (node->left_branch != NULL))
#define IS_RET(node)   ((node != NULL) && (node->kind == OP) && (node->value.operation == RET))
#define IS_CALL(node)  ((node != NULL) && (node->kind == OP) && (node->value.operation == CALL) && IS_NAME(node->left_branch))
#define IS_ARG(node)   ((node != NULL) && (node->kind == OP) && (node->value.operation == ARG) && (node->left_branch != NULL))
#define IS_PAR(node)   ((node != NULL) && (node->kind == OP) && (node->value.operation == PAR) && IS_NAME(node->left_branch))

#define CodeGeneratorError(expected) fwprintf(stderr, L"cod generator: %hs - %hs\n", message, object);\
                                     PrintLocation(gen_ctx->code, node->in_code_ptr, node->line);


Gen_err_t GenerateCode(wchar_t* code, Tree_t* parse_tree) {
    assert(parse_tree != NULL);

    Asm_file = fopen(ASM_FILE_NAME, "w");
    if (Asm_file == NULL)
        fwprintf(stderr, L"failed to open with \"w\" permission %s", ASM_FILE_NAME);

    STACK_INIT(name_tab_stk, DEFAULT_NESTING_DEPTH);
    if (name_tab_stk == NULL)
        return GEN_MEMORY_ERROR;

    Name_tab_t global_tab = {L"main", NULL, 0, 0, NULL};

    StackPush(name_tab_stk, &global_tab);

    Gen_ctx_t gen_ctx = {code, parse_tree, name_tab_stk, 1, 1, 1, 0, GEN_NORMAL};

    fprintf(Asm_file, "PUSH %d\n", START_SEGMENT);
    fprintf(Asm_file, "SET BX\n");
    fprintf(Asm_file, "PUSH BX\n");
    fprintf(Asm_file, "SET EX\n\n");

    GenAct(&gen_ctx, parse_tree->root);

    fprintf(Asm_file, "HLT\n");

    StackDestroy(name_tab_stk);

    return GEN_NORMAL;
}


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

        ActGenCode(gen_ctx, node->right_branch);
    }
    else
        fprintf(Asm_file, "\n");
}


void CallGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_CALL(node));

    int called_func_number = 0;
    int called_func_params_count = 0;
    int called_func_level  = GetFrameLevel(gen_ctx->name_tab_stk, node->left_branch->value.name,
                                           &called_func_number, &called_func_params_count);

    if (called_func_level < 0) {
        CodeGeneratorError("undefined reference", left_branch->value.name);
        gen_ctx->error = GEN_UNDEF_REFERENCE_ERROR;
        return;
    }

    int calling_func_level = gen_ctx->name_tab_stk->size;

    PushStaticLink(calling_func_level, called_func_level);
    int called_func_args_count = PushArgs(gen_ctx, node->right_branch);
    SetFrame(called_func_args_count);

    if (called_func_args_count != called_func_params_count) {
        CodeGeneratorError("incorrect arguments count", left_branch->value.name);
        gen_ctx->error = GEN_ARGS_COUNT_ERROR;
        return;
    }

    DoCall(CUR_NAME_TAB, called_func_number, called_func_args_count);
}

int GetFrameLevel(Stack_t* name_tab_stk, wchar_t* function_name,
                  int* p_called_func_number, int* p_called_func_params_count) {
    assert(name_tab_stk != NULL); assert(function_name != NULL); assert(p_called_func_number != NULL);

    for (int level = 1; level <= name_tab_stk->size; level++) {
        for (Function_cell_t* i_function_cell = name_tab_stk->data[level - 1]->functions_head;
             i_function_cell != NULL; i_function_cell = i_function_cell->next) {
            if (wcscmp(function_name, i_function_cell->name) == 0) {
                *p_called_func_number = i_function_cell->number;
                *p_called_func_params_count = i_function_cell->params_count;
                return level;
            }
        }
    }

    *p_called_func_number = -1;
    *p_called_func_params_count = -1;
    return -1;
}

void PushStaticLink(int calling_func_level, int called_func_level) {
    TAB; fprintf(Asm_file, "PUSH BX\n");
    TAB; fprintf(Asm_file, "SET [EX]\n\n");

    for (int i = 0; i < (calling_func_level - called_func_level); i++) {
        TAB; fprintf(Asm_file, "PUSH [EX]\n");
        TAB; fprintf(Asm_file, "SET PX\n");
        TAB; fprintf(Asm_file, "PUSH [PX]\n");
        TAB; fprintf(Asm_file, "SET [EX]\n\n");
    }

    TAB; fprintf(Asm_file, "PUSH [EX]\n");
}

int PushArgs(Gen_ctx_t* gen_ctx, Tree_node_t* start_arg_node) {
    ASSERT_GEN_CTX;

    int called_func_args_count = 0;
    for (Tree_node_t* arg_node = start_arg_node; arg_node != NULL;
         arg_node = arg_node->right_branch) {
        assert(IS_ARG(arg_node));

        ExpressionGenCode(gen_ctx, arg_node->left_branch); //vse agrumenti zapusheni no lejat v obratnom poradke

        called_func_args_count++;
    }

    return called_func_args_count;
}

void SetFrame(int called_func_args_count) {
    for (int offset = called_func_args_count; offset >= 0; offset--)
        TAB; fprintf(Asm_file, "SET [EX + %d]\n", offset);
}

void DoCall(Name_tab_t* tab, int called_func_number, int called_func_args_count) {
    assert(tab != NULL);

    TAB; fprintf(Asm_file, "PUSH BX\n"); // BX += (calling funk param count + 1(static_link))
    TAB; fprintf(Asm_file, "PUSH %d\n", tab->frame_size + 1);
    TAB; fprintf(Asm_file, "ADD\n");
    TAB; fprintf(Asm_file, "SET BX\n\n");

    TAB; fprintf(Asm_file, "PUSH EX\n"); // EX += (called func args count + 1(static_link))
    TAB; fprintf(Asm_file, "PUSH %d\n", called_func_args_count + 1);
    TAB; fprintf(Asm_file, "ADD\n");
    TAB; fprintf(Asm_file, "SET EX\n\n");

    TAB; fprintf(Asm_file, "CALL func_%d:", called_func_number);

    TAB; fprintf(Asm_file, "PUSH BX\n"); // BX -= (calling funk param count + 1(static_link))
    TAB; fprintf(Asm_file, "PUSH %d\n", tab->frame_size + 1);
    TAB; fprintf(Asm_file, "SUB\n");
    TAB; fprintf(Asm_file, "SET BX\n\n");

    TAB; fprintf(Asm_file, "PUSH EX\n"); // EX -= (called func args count + 1(static_link))
    TAB; fprintf(Asm_file, "PUSH %d\n", called_func_args_count + 1);
    TAB; fprintf(Asm_file, "SUB\n");
    TAB; fprintf(Asm_file, "SET EX\n\n");
}


void DefGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_DEF(node));

    if (IsFuncDef(gen_ctx->name_tab_stk, node->value.define)) {
        CodeGeneratorError("re-identification of function", node->value.define);
        gen_ctx->error = GEN_REDEFINE_ERROR;
        return;
    }

    int params_count = 0;
    Variable_cell_t* variables_head = GetParams(node->left_branch, &params_count);

    int function_number = gen_ctx->next_function_number++;

    AddFunction(CUR_NAME_TAB, node->value.define, params_count, function_number);

    Name_tab_t new_tab = {node->value.define, variables_head, params_count, params_count, NULL};

    StackPush(gen_ctx->name_tab_stk, &new_tab);

    MakeFuncCode(gen_ctx, node, function_number);

    FreeNameTab(CUR_NAME_TAB);

    StackPop(gen_ctx->name_tab_stk);
}

Variable_cell_t* GetParams(Tree_node_t* start_param_node, int* p_params_count) {
    assert(p_params_count != NULL);

    Variable_cell_t* variables_head = NULL;

    int params_count = 0;
    for (Tree_node_t* param_node = start_param_node; param_node != NULL;
         param_node = param_node->right_branch) {
        assert(IS_PAR(param_node));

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

void MakeFuncCode(Gen_ctx_t* gen_ctx, Tree_node_t* def_node, int function_number) {
    ASSERT_GEN_CTX; assert(IS_DEF(def_node));

    TAB; fprintf(Asm_file, "JUMP skip_%d:\n", function_number);
    TAB; fprintf(Asm_file, "func_%d:\n\n", function_number);

    PLUS_TAB;
    ActGenCode(gen_ctx, def_node->right_branch);
    MINUS_TAB;

    FREE_LOCALS;

    TAB; fprintf(Asm_file, "PUSH 0\n");
    TAB; fprintf(Asm_file, "SET VX\n");
    TAB; fprintf(Asm_file, "RET\n");
    TAB; fprintf(Asm_file, "skip_%d:\n\n", function_number);
}


void IfGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_IF(node));

    int if_number = gen_ctx->next_if_number++;

    ExpressionGetCode(gen_ctx, node->left_branch);
    TAB; fprintf(Asm_file, "PUSH 0\n");
    TAB; fprintf(Asm_file, "JNE if_%d:\n", if_number);
    TAB; fprintf(Asm_file, "JUMP end_if_%d:\n\n", if_number);

    TAB; fprintf(Asm_file, "if_%d:\n\n", if_number);

    PLUS_TAB;
    ActGenCode(gen_ctx, node->right_branch);
    MINUS_TAB;

    TAB; fprintf(Asm_file, "end_if_%d:\n\n", if_number);
}


void WhileGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_WHILE(node));

    int while_number = gen_ctx->next_while_number++;

    TAB; fprintf(Asm_file, "cycle_while_%d:\n", while_number);
    ExpressionGetCode(gen_ctx, node->left_branch);
    TAB; fprintf(Asm_file, "PUSH 0\n");
    TAB; fprintf(Asm_file, "JNE while_%d:\n", while_number);
    TAB; fprintf(Asm_file, "JUMP end_while_%d:\n\n", while_number);

    TAB; fprintf(Asm_file, "while_%d:\n\n", while_number);

    PLUS_TAB;
    ActGenCode(gen_ctx, node->right_branch);
    MINUS_TAB;

    TAB; fprintf(Asm_file, "JUMP cycle_while_%d:\n\n", while_number);

    TAB; fprintf(Asm_file, "end_while_%d:\n\n", while_number);
}


void RetGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    ASSERT_GEN_CTX; assert(IS_RET(node));

    if (node->right_branch != NULL) {
        ExpressionGetCode(gen_ctx, node->right_branch);
        TAB; fprintf(Asm_file, "\n");

        FREE_LOCALS;

        TAB; fprintf(Asm_file, "SET RX\n");
        TAB; fprintf(Asm_file, "PUSH 1\n");
        TAB; fprintf(Asm_file, "SET VX\n");
    }
    else {
        FREE_LOCALS;

        TAB; fprintf(Asm_file, "PUSH 0\n");
        TAB; fprintf(Asm_file, "SET VX\n");
    }

    TAB; fprintf(Asm_file, "RET\n");
}







void FreeNameTab(Name_tab_t* tab) {
    assert(tab != NULL);

    for (int level = 1; level <= name_tab_stk->size; level++) {
        for (Variable_cell_t* i_variable_cell = name_tab_stk->data[level - 1]->variables_head;
             i_variable_cell != NULL) {
            Variable_cell_t* mem_next = i_variable_cell->next;

            free(i_variable_cell);

            i_variable_cell = mem_next;
        }

        for (Function_cell_t* i_function_cell = name_tab_stk->data[level - 1]->functions_head;
             i_function_cell != NULL) {
            Function_cell_t* mem_next = i_function_cell->next;

            free(i_function_cell);

            i_function_cell = mem_next;
        }
    }
}

void AddVariable(Name_tab_t* tab, wchar_t* variable_name, int offset) {
    assert(tab != NULL); assert(variable_name != NULL);

    Variable_cell_t* new_variables_head =
                     InitVariable(tab->variables_head, variable_name, offset);
    if (new_variables_head == NULL) {
        PrintErrorMessage("failed to allocate memory", new_variables_head);
        return;
    }
    tab->variables_head = new_variables_head;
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
        Variable_cell_t* mem_next = tab->functions_head->next;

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
