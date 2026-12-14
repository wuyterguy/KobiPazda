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
    int frame_size;                 // vizivayemaya funkciya v konce svoego assemblernogo koda sdvient EX tak chtobi otshistit svoi localniye peremennie kotoriye budet schitat compilator

    Function_cell_t* functions_head = NULL;
};

#define Stack_type_t Name_tab_t*
#define STACK_TYPE_SPECIFIER "%p"
#define POISON NULL

#include "Stack.c"

typedef enum {GEN_NORMAL = 0, GEN_MEMORY_ERROR = 1} Gen_err_t;

struct Gen_ctx_t {
    Tree_t*   parse_tree;
    Stack_t*  name_tab_stk;
    int       next_function_number;
    Gen_err_t error;
};

#define GEN_CTX_ASSERT assert(gen_ctx != NULL); assert(gen_ctx->parse_tree != NULL); assert(gen_ctx->frame_stk != NULL);

#define CUR_TAB name_tab_stk->data[name_tab_stk->size - 1]


void GenerateCode(Tree_t* parse_tree) {
    assert(parse_tree != NULL);

    STACK_INIT(name_tab_stk, DEFAULT_NESTING_DEPTH);
    if (name_tab_stk == NULL)
        return GEN_MEMORY_ERROR;

    Name_tab_t global_tab = {L"main", NULL, 0, NULL};

    StackPush(name_tab_stk, &global_tab);

    Gen_ctx_t gen_ctx = {parse_tree, name_tab_stk, 1, GEN_NORMAL};

    PUSH %d   //%START_SEGMENT
    SET BX
    PUSH BX
    SET EX

    GenAct(&gen_ctx, parse_tree->root);

    StackDestroy(name_tab_stk);

    return GEN_NORMAL;
}

Act
    if !NULL // not assert
        act


void CallGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    GEN_CTX_ASSERT; assert(node != NULL); assert(node->left_branch != NULL);

    int called_func_number = 0;
    int called_func_params_count = 0;
    called_func_level  = GetFrameLevel(gen_ctx->name_tab_stk, left_branch->value.name,
                                       &called_func_number, &called_func_params_count);

    if (called_func_level < 0)
        print oshibka: undefined reference

    calling_func_level = gen_ctx->name_tab_stk->size;

    SetStaticLink(calling_func_level, called_func_level);

    int called_func_args_count = SetArgs(node->right_branch);

    if (called_func_args_count != called_func_params_count)
        oshibka ne to kolichestvo argumentov

    BX += name_tab_stk->data[name_tab_stk->size - 1]->frame_size; // calling funk param count

    CALL called_func_number:

    BX -= name_tab_stk->data[name_tab_stk->size - 1]->frame_size;
    EX -= called_func_args_count;
}

int GetFrameLevel(Stack_t* name_tab_stk, wchar_t* function_name,
                  int* p_called_func_number, int* p_called_func_params_count) {
    assert(name_tab_stk != NULL); assert(function_name != NULL); assert(p_called_func_number != NULL);

    for (int level = 1; level <= name_tab_stk.size; level++) {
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

void SetStaticLink(int calling_func_level, int called_func_level) {
    PUSH BX
    SET [EX]
    for (int i = 0; i < (calling_func_level - called_func_level); i++) {
        PUSH [EX]
        SET PX
        PUSH [PX]
        SET [EX]
    }
    EX++
}

int SetArgs(Tree_node_t* start_arg_node) {
    int called_func_args_count = 0
    for (Tree_node_t* arg_node = start_arg_node; arg_node != NULL;
         arg_node = arg_node->right_branch) {
        Calculate(arg_node->left_branch) // v steke processora budet lejat rezeltat vichisleniya argumenta
        SET[EX]
        EX++
        called_func_args_count++;
    }

    return called_func_args_count;
}


void DefGenCode(Gen_ctx_t* gen_ctx, Tree_node_t* node) {
    GEN_CTX_ASSERT; assert(node != NULL); assert((node->kind == DEF) && (node->value.define != NULL));

    int params_count = 0
    Variable_cell_t* variables_head = GetParams(node->left_branch, &params_count);

    function_number = gen_ctx->next_function_number++;

    AddFunction(CUR_TAB, node->value.define, params_count, function_number);

    Name_tab_t global_tab = {name, frame, params_count, NULL};
    proverit reindetifikaciyu

    StackPush(gen_ctx->name_tab_stk, &global_tab);

    mem_frame_size = params_count

    JUMP skip%d: //%function_number
    function%d: //%function_number

    ActGenCode(node->right_branch);

    RET
    skip%d: //%function_number

    EX -= (frame_size - mem_frame_size)

    Free(tab)

    StackPop(gen_ctx->name_tab_stk);
}

Variable_cell_t* GetParams(Tree_node_t* start_param_node, int* p_params_count) {
    assert(p_params_count != NULL);

    int params_count = 0;
    for (Tree_node_t* param_node = start_param_node; param_node != NULL;
         param_node = param_node->right_branch) {

        params_count++;
    }

    return called_func_args_count;
}

void AddVariable()

void AddFunction(Function_cell_t* functions_head, )



struct Function_cell_t {
    Function_cell_t* next;

    wchar_t* name;
    int params_count;
    int number; // global
};

struct Variable_cell_t {
    Variable_cell_t* next;

    wchar_t* name;
    size_t offset;
};
