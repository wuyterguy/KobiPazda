#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>
#include <string.h>

#define DEBUG

#ifdef DEBUG
    #define ONDEB(...) __VA_ARGS__
#else
    #define ONDEB(...)
#endif

static FILE* Tree_log_file = stdout;
#define TREE_LOG_FILE_NAME "tree_log.txt"
static FILE* Tree_graphviz_file = NULL;
#define TREE_GRAPHVIZ_FILE_NAME "tree_graphviz.dot"
static FILE* Tree_html_log_file = NULL;
#define TREE_HTML_LOG_FILE_NAME "tree_log.html"

static int Log_counter = 1; // STUB

#define DEFAULT_THICKNESS 2.0
#define ERROR_THICKNESS   4.0

#define BACK_COLOR       "#34252c"
#define FRAME_COLOR      "#ca80a2"
#define BACKLIGHT_COLOR  "#591837"
#define DARK_COLOR       "#260a18"
#define INFO_COLOR       "#06a07c"

#define LINE_LEFT_COLOR  "#0f9b92"
#define LINE_RIGHT_COLOR "#0f9b92"
#define LINE_ERROR_COLOR "#e5183e"

#define NUM_LINE_COLOR   "#033012"
#define NUM_FILL_COLOR   "#20a719"
#define NUM_FONT_COLOR   "#340236"

#define ACT_LINE_COLOR   "#513e01"
#define ACT_FILL_COLOR   "#c5845b"
#define ACT_FONT_COLOR   "#371f7e"

#define PAR_LINE_COLOR   "#050518"
#define PAR_FILL_COLOR   "#3a198e"
#define PAR_FONT_COLOR   "#dbe79e"

#define ARG_LINE_COLOR   "#161102"
#define ARG_FILL_COLOR   "#6167dc"
#define ARG_FONT_COLOR   "#daa000"

#define CTRL_LINE_COLOR  "#1b0719"
#define CTRL_FILL_COLOR  "#e7c04a"
#define CTRL_FONT_COLOR  "#4d0c59"

#define OP_LINE_COLOR    "#340236"
#define OP_FILL_COLOR    "#b43673"
#define OP_FONT_COLOR    "#033012" // TODO font size

#define SYN_LINE_COLOR   "#340236"
#define SYN_FILL_COLOR   "#dd95b8"
#define SYN_FONT_COLOR   "#31122e"

#define VAR_LINE_COLOR   "#280525"
#define VAR_FILL_COLOR   "#c3db58"
#define VAR_FONT_COLOR   "#521970"

#define DEF_LINE_COLOR   "#634c00"
#define DEF_FILL_COLOR   "#af4c0e"
#define DEF_FONT_COLOR   "#dbe79e"

#undef IN
#undef OUT
#undef NO

#define NIL "#" // STUB

typedef enum {TREE_NORMAL     = 0b00000000, TREE_ROOT_ERROR = 0b00000001,
              TREE_SIZE_ERROR = 0b00000010, TREE_LINK_ERROR = 0b10000000}        Tree_err_t;
typedef enum {TREE_SUCCESS = 0, TREE_FATAL_ERROR = 1, TREE_INCORRECT_INPUT = -2} Tree_report_t;
typedef enum {START_LOG_NORMAL = 0, START_LOG_OPEN_ERROR = 1}                    Start_log_err_t;
typedef enum {NODE_IN = 0, NODE_OUT = 1}                                         Node_status_t;
typedef enum {ROOT = 0, LEFT = 1, RIGHT = 2, LEAF = 3}                           Walk_div_t;
typedef enum {NONE = -1, NUM = 0, OP = 1, SYN = 2, NAME = 3, DEF = 4}            Node_kind_t;

typedef enum {ADD = 1, SUB = 2, MUL = 3, DIV = 4, POW = 5, POI = 6, DEM = 7, ASL = 8, ASR = 9,
              BEL = 10, ABO = 11, EBE = 12, EAB = 13, EQ = 14, AND = 15, OR = 16,
              IF = 17, WHILE = 18, RET = 19, INIT = 20, IN = 21, OUT = 22, NO = 23,
              ACT = 24, PAR = 25, CALL = 26, ARG = 27}                           Operation_number_t;
typedef enum {TER = 0, LTB = 1, RTB = 2, LQB = 3, RQB = 4, END = 5, COM = 6}     Syn_unit_number_t;

struct Op_designation_t {Operation_number_t operation_number; const char* operation_designation;};
struct Syn_designation_t {Syn_unit_number_t syn_unit_number; const char* syn_unit_designation;};

static Op_designation_t Op_designation[] = { // It is for dump //FIXME zadat ih vse macrosami iz otdelnogo faila
    {ADD,  "+"},
    {SUB,  "-"},
    {MUL,  "*"},
    {DIV,  "/"},
    {POW,  "^"},
    {POI,  "poi"},
    {DEM,  "dem"},
    {ASL,  "&lt;-"},
    {ASR,  "-&gt;"},
    {BEL,  "&lt;"},
    {ABO,  "&gt;"},
    {EBE,  "&lt;="},
    {EAB,  "&gt;="},
    {EQ,   "="},
    {AND,  "and"},
    {OR,   "or"},
    {INIT, "#"},
    {IN,   "in"},
    {OUT,  "out"},
    {NO ,  "no"},

    {IF,    "if"},
    {WHILE, "while"},
    {RET,   "ret"},

    {ACT,  "action"},
    {PAR,  "param"},
    {CALL, "call"},
    {ARG,  "argument"}
};

static Syn_designation_t Syn_designation[] = {
    {TER, "$"},
    {COM, "|"},
    {LTB, "⟨"},
    {RTB, "⟩"},
    {LQB, "["},
    {RQB, "]"},
    {END, "ˇ"}
};

union Tree_type_t {
    double number;
    Operation_number_t operation;
    Syn_unit_number_t syn_unit;
    wchar_t* name;
    wchar_t* define;
};

#define TREE_TYPE_SPECIFIER "%d" // ANCHOR

#define MAX_STRING_NODE_VALUE_SIZE 200

typedef enum {QUIET = 0, LOUD = 1} Volume_t;

#define TREE_DUMP_FOLDER_PREFIX "Dump"  // REVIEW folder fol folders
#define BACKGROUND_IMAGE_NAME "ArimaKana.png"

#define INCORRECT_INDEX -1

#define MAX_FILE_NAME_SIZE 100
#define MAX_TIME_SUFFIX_SIZE 100
#define MAX_FOLDER_NAME_SIZE 100
#define MAX_MESSAGE_SIZE 200
#define MAX_COMMAND_SIZE 200

struct Tree_node_t {
    Node_kind_t  kind;
    Tree_type_t  value;
    int operation_rank = 0;

    wchar_t* in_code_ptr;
    int line;

    Tree_node_t* parent;
    Tree_node_t* left_branch;
    Tree_node_t* right_branch;
};

struct Tree_t {
    Tree_node_t* root;

    ssize_t size;

    int graphic_dump_number;

    char dump_folder_name[MAX_FOLDER_NAME_SIZE] = {};

    Tree_err_t error;
    Tree_report_t last_function_TREE_SUCCESS;
};

#define PrintErrorMessage(message, object)                                                         \
    fwprintf(stderr, L"%hs: %hs(): %hs - %hs, line %d\n", __FILE__, __func__, message, #object, __LINE__);

#define TREE_VERIFY(tree, volume) TREE_NORMAL//TreeVerify(tree, volume, __func__, __LINE__)

Tree_t* TreeInit(void);

Tree_report_t TreeDestroy(Tree_t* tree);

Tree_report_t TreeDelBranch(Tree_t* tree, Tree_node_t* node);
void TreeRecursiveFree(Tree_t* tree, Tree_node_t* current_node);
void TreeFreeNode(Tree_t* tree, Tree_node_t* node);

Tree_report_t TreeAddRoot(Tree_t* tree, Node_kind_t node_kind, Tree_type_t value);

Tree_report_t TreeAddLeftBranch(Tree_t* tree, Tree_node_t* parent_node,
                                Node_kind_t node_kind, Tree_type_t value);

Tree_report_t TreeAddRightBranch(Tree_t* tree, Tree_node_t* parent_node,
                                 Node_kind_t node_kind, Tree_type_t value);

Tree_report_t TreeAddBranch(Tree_t* tree, Tree_node_t* parent_node,
                            Node_kind_t node_kind, Tree_type_t value, Tree_node_t** branch);

Node_status_t TreeCheckNode(Tree_t* tree, Tree_node_t* node);
Node_status_t TreeRecursiveCheckNode(Tree_t* tree, Tree_node_t* current_node, Tree_node_t* sought_node,
                                     bool* p_stop_recurse, ssize_t* p_checked_nodes_number);

Tree_node_t* TreeAllocNode(Tree_t* tree, Tree_node_t node_initer);

Tree_err_t TreeVerify(Tree_t* tree, Volume_t volume,
                      const char* calling_function_name, int from_line);

Tree_err_t TreeDiagnoseError(Tree_t* tree, Volume_t volume,
                             const char* calling_function_name, int from_line);

Tree_err_t TreeCheckLinkError(Tree_t* tree);
Tree_err_t TreeRecursiveCheckLinkError(Tree_t* tree, Tree_node_t* current_node,
                                       bool* p_stop_recurse, ssize_t* p_checked_nodes_number);

void TreeGraphicDump(Tree_t* tree, const char* message = NULL);

Start_log_err_t TreeStartLogging(Tree_t* tree);

void TreeCreateInformationTable(Tree_t* tree);

void TreeHtmlPrintErrors(Tree_t* tree);

void TreeCreateGraphic(Tree_t* tree);

void TreeCreatePng(Tree_t* tree);

void TreeCreateNodes(Tree_t* tree);

void TreeCreateNode(Tree_t* tree, Tree_node_t* node);
void RecursiveTreeCreateNodes(Tree_t* tree, Tree_node_t* current_node);

const char* GetOpDesignation(Operation_number_t operation_number);
const char* GetSynDesignation(Syn_unit_number_t operation_number);

void TreeCreateLinks(Tree_t* tree);
void RecursiveCreatLinks(Tree_t* tree, Tree_node_t* current_node);

void TreeCreateLink(Tree_t* tree, Tree_node_t* from_node, Tree_node_t* to_node, Walk_div_t div);


Tree_t* TreeInit(void) { // TODO message for dump folder name
    Tree_t* tree = (Tree_t*)malloc(sizeof(Tree_t));
    if (tree == NULL) {
        PrintErrorMessage ("Failed to allocate memory", tree);
        return NULL;
    }

    ONDEB(
        Tree_log_file = fopen(TREE_LOG_FILE_NAME, "w");
        if (Tree_log_file == NULL) {
            printf ("Cant open %s with \"w\" permission\n", TREE_LOG_FILE_NAME);
            free(tree);
            return NULL;
        }
    )

    tree->root = NULL;

    tree->size = 0;

    tree->graphic_dump_number = 1;

    tree->error = TREE_NORMAL;
    tree->last_function_TREE_SUCCESS = TREE_SUCCESS;

    return tree;
}


Tree_report_t TreeDestroy(Tree_t* tree) {
    assert(tree != NULL);

    if (TREE_VERIFY(tree, LOUD) != TREE_NORMAL)
        return tree->last_function_TREE_SUCCESS = TREE_FATAL_ERROR;

    TreeDelBranch(tree, tree->root);

    if (tree->graphic_dump_number > 1)
        fclose(Tree_html_log_file);

    free(tree);

    return TREE_SUCCESS;
}


Tree_report_t TreeDelBranch(Tree_t* tree, Tree_node_t* node) {
    assert(tree != NULL);

    if (node != tree->root) {
        if (node->parent->left_branch == node)
            node->parent->left_branch = NULL;
        else if (node->parent->right_branch == node)
            node->parent->right_branch = NULL;
        else {
            printf ("from %s(), line %d: Fatal error - parent node don't have %p among child nodes\n",
               __func__, __LINE__, node);
            return tree->last_function_TREE_SUCCESS = TREE_FATAL_ERROR;
        }
    }
    else
        tree->root = NULL;

    TreeRecursiveFree(tree, node);

    if (TREE_VERIFY(tree, LOUD) != TREE_NORMAL)
        return tree->last_function_TREE_SUCCESS = TREE_FATAL_ERROR;

    return tree->last_function_TREE_SUCCESS = TREE_SUCCESS;
}

void TreeRecursiveFree(Tree_t* tree, Tree_node_t* current_node) {
    assert(tree != NULL);

    if (current_node != NULL) {
        TreeRecursiveFree(tree, current_node->left_branch); // REVIEW set to zero left or right for parent
        TreeRecursiveFree(tree, current_node->right_branch);

        TreeFreeNode(tree, current_node);
    }
}

void TreeFreeNode(Tree_t* tree, Tree_node_t* node) {
    assert(tree != NULL); assert(node != NULL);

    if (node->kind == NAME) // NOTE
        free(node->value.name);

    free(node);
    tree->size--;
}


Tree_report_t TreeAddRoot(Tree_t* tree, Node_kind_t node_kind, Tree_type_t value) {
    assert(tree != NULL);

    if (tree->root != NULL) {
        printf ("note from %s(), line %d: root already exists with value " TREE_TYPE_SPECIFIER ", Add was cancelled\n",
               __func__, __LINE__, tree->root->value);
        return TREE_SUCCESS;
    }

    if (TREE_VERIFY(tree, LOUD) != TREE_NORMAL)
        return tree->last_function_TREE_SUCCESS = TREE_FATAL_ERROR;

    tree->root = TreeAllocNode(tree, {node_kind, value, 0, NULL, 0, NULL, NULL, NULL});
    if (tree->root == NULL)
        return TREE_FATAL_ERROR;

    if (TREE_VERIFY(tree, LOUD) != TREE_NORMAL)
        return tree->last_function_TREE_SUCCESS = TREE_FATAL_ERROR;

    return tree->last_function_TREE_SUCCESS = TREE_SUCCESS;
}


Tree_report_t TreeAddLeftBranch(Tree_t* tree, Tree_node_t* parent_node,
                                Node_kind_t node_kind, Tree_type_t value) {
    assert(tree != NULL); assert(parent_node != NULL);

    return TreeAddBranch(tree, parent_node, node_kind, value, &parent_node->left_branch);
}


Tree_report_t TreeAddRightBranch(Tree_t* tree, Tree_node_t* parent_node,
                                 Node_kind_t node_kind, Tree_type_t value) {
    assert(tree != NULL); assert(parent_node != NULL);

    return TreeAddBranch(tree, parent_node, node_kind, value, &parent_node->right_branch);
}


Tree_report_t TreeAddBranch(Tree_t* tree, Tree_node_t* parent_node,
                            Node_kind_t node_kind, Tree_type_t value, Tree_node_t** branch) {
    assert(tree != NULL); assert(parent_node != NULL); assert(branch != NULL);

    if (*branch != NULL) {
        printf ("note from %s(), line %d: branch already exists with value " TREE_TYPE_SPECIFIER ", Add was cancelled\n",
               __func__, __LINE__, (*branch)->value);
        return TREE_SUCCESS; // TODO rewriting
    }

    if (TREE_VERIFY(tree, LOUD) != TREE_NORMAL)
        return tree->last_function_TREE_SUCCESS = TREE_FATAL_ERROR;

    ONDEB(
        if (TreeCheckNode(tree, parent_node) == NODE_OUT) {
            printf ("note from %s(), line %d: node %p with value " TREE_TYPE_SPECIFIER " is out of tree, %s was cancelled\n",
                   __func__, __LINE__, parent_node, parent_node->value, __func__);
            return TREE_INCORRECT_INPUT;
        }
    )

    Tree_node_t* new_node = TreeAllocNode(tree, {node_kind, value, 0, NULL, 0, parent_node, NULL, NULL});
    if (new_node == NULL)
        return TREE_FATAL_ERROR;

    *branch = new_node;

    if (TREE_VERIFY(tree, LOUD) != TREE_NORMAL)
        return tree->last_function_TREE_SUCCESS = TREE_FATAL_ERROR;

    return tree->last_function_TREE_SUCCESS = TREE_SUCCESS;
}


Node_status_t TreeCheckNode(Tree_t* tree, Tree_node_t* node) { // tree must be verified by check cycle error
    assert(tree != NULL);

    bool stop_recurse = false;
    ssize_t checked_nodes_number = 0;

    return TreeRecursiveCheckNode(tree, tree->root, node, &stop_recurse, &checked_nodes_number);
}

Node_status_t TreeRecursiveCheckNode(Tree_t* tree, Tree_node_t* current_node, Tree_node_t* sought_node,
                                     bool* p_stop_recurse, ssize_t* p_checked_nodes_number) {
    assert(tree != NULL);
    if ((current_node != NULL) && (*p_stop_recurse == false) && (*p_checked_nodes_number < tree->size)) {
        (*p_checked_nodes_number)++;

        if (current_node == sought_node) {
            *p_stop_recurse = true;
            return NODE_IN;
        }
        else {
            if ((TreeRecursiveCheckNode(tree, current_node->left_branch, sought_node, p_stop_recurse, p_checked_nodes_number) == NODE_IN) ||
                (TreeRecursiveCheckNode(tree, current_node->right_branch, sought_node, p_stop_recurse, p_checked_nodes_number) == NODE_IN))
                return NODE_IN;
            else
                return NODE_OUT;
        }
    }
    else {
        if (*p_checked_nodes_number >= tree->size)
            *p_stop_recurse = true;

        return NODE_OUT;
    }
}


Tree_node_t* TreeAllocNode(Tree_t* tree, Tree_node_t node_initer) {
    assert(tree != NULL);

    Tree_node_t* new_node = (Tree_node_t*)malloc(sizeof(Tree_node_t));
    if (new_node == NULL) {
        PrintErrorMessage ("Failed to allocate memory", new_node);
        return NULL;
    }

    new_node->kind = node_initer.kind;
    new_node->value = node_initer.value;
    new_node->operation_rank = node_initer.operation_rank;

    new_node->in_code_ptr = node_initer.in_code_ptr;
    new_node->line = node_initer.line;

    new_node->parent = node_initer.parent;
    new_node->left_branch = node_initer.left_branch;
    new_node->right_branch = node_initer.right_branch;

    tree->size++;

    return new_node;
}


Tree_err_t TreeVerify(Tree_t* tree, Volume_t volume,
                      const char* calling_function_name, int from_line) {
    assert(tree != NULL); assert(calling_function_name != NULL);
    ONDEB(assert(Tree_log_file != NULL);)

    (void)TreeDiagnoseError(tree, volume, calling_function_name, from_line);

    ONDEB(
        if (volume == LOUD) {
            char message[MAX_MESSAGE_SIZE];
            snprintf(message, sizeof(message), "Diagnostic from %s(), line %d",
                     calling_function_name, from_line);

            TreeGraphicDump(tree, message);
        }
    )

    return tree->error;
}


Tree_err_t TreeDiagnoseError(Tree_t* tree, Volume_t volume,
                             const char* calling_function_name, int from_line) {
    assert(tree != NULL); assert(calling_function_name != NULL);

    ONDEB(
        if (Tree_log_file == NULL)
            Tree_log_file = stdout;
    )

    tree->error = TREE_NORMAL;

    if ((tree->size > 0) && (tree->root == NULL)) {
        ONDEB(fprintf(Tree_log_file, "Diagnostic from %s(), line %d: Fatal error - there is no root\n", calling_function_name, from_line);)
        tree->error = (Tree_err_t)(tree->error | TREE_ROOT_ERROR);
    }
    if ((tree->root != NULL) && (tree->root->parent != NULL)) {
        ONDEB(fprintf(Tree_log_file, "Diagnostic from %s(), line %d: Fatal error - invalid parent pointer for root\n", calling_function_name, from_line);)
        tree->error = (Tree_err_t)(tree->error | TREE_ROOT_ERROR);
    }
    if (tree->size < 0) {
        ONDEB(fprintf(Tree_log_file, "Diagnostic from %s(), line %d: Fatal error - incorrect size %ld, it must be positive\n", calling_function_name, from_line, tree->size);)
        tree->error = (Tree_err_t)(tree->error | TREE_ROOT_ERROR);
    }

    if (TreeCheckLinkError(tree) == TREE_LINK_ERROR) {
        ONDEB(fprintf(Tree_log_file, "Diagnostic from %s(), line %d: Warning - tree contains cycle\n", calling_function_name, from_line);)
        if (volume == LOUD)
            tree->error = (Tree_err_t)(tree->error | TREE_LINK_ERROR);
    }

    if (tree->error == TREE_NORMAL) {
        ONDEB(fprintf(Tree_log_file, "Diagnostic from %s(), line %d: No fatal damage\n", calling_function_name, from_line);)
    }

    return tree->error;
}

Tree_err_t TreeCheckLinkError(Tree_t* tree) {  // REVIEW link checker
    assert(tree != NULL);

    bool stop_recurse = false;
    ssize_t checked_nodes_number = 0;

    return TreeRecursiveCheckLinkError(tree, tree->root, &stop_recurse, &checked_nodes_number);
}

Tree_err_t TreeRecursiveCheckLinkError(Tree_t* tree, Tree_node_t* current_node,
                                       bool* p_stop_recurse, ssize_t* p_checked_nodes_number) {
    assert(tree != NULL);

    if (current_node == NULL)
        return TREE_NORMAL;

    if ((current_node != NULL) && (*p_stop_recurse == false) && (*p_checked_nodes_number < tree->size)) {
        (*p_checked_nodes_number)++;

        Tree_err_t left_branch_result = TREE_NORMAL;
        Tree_err_t right_branch_result = TREE_NORMAL;

        if (current_node->left_branch != NULL) {
            if (current_node->left_branch->parent != current_node)
                return TREE_LINK_ERROR;

            left_branch_result = TreeRecursiveCheckLinkError(tree, current_node->left_branch, p_stop_recurse, p_checked_nodes_number);
        }

        if (current_node->right_branch != NULL) {
            if (current_node->right_branch->parent != current_node)
                return TREE_LINK_ERROR;


            right_branch_result = TreeRecursiveCheckLinkError(tree, current_node->right_branch, p_stop_recurse, p_checked_nodes_number);
        }

        if ((left_branch_result == TREE_LINK_ERROR) || (right_branch_result == TREE_LINK_ERROR))
            return TREE_LINK_ERROR;
        else
            return TREE_NORMAL;
    }

    if (*p_checked_nodes_number >= tree->size)
        *p_stop_recurse = true;

    return TREE_LINK_ERROR;
}


void TreeGraphicDump(Tree_t* tree, const char* message) {
    assert(tree != NULL);

    if (tree->graphic_dump_number == 1) {
        if (TreeStartLogging(tree) != START_LOG_NORMAL)
            return;
    }
    else {
        if (Tree_html_log_file == NULL) {
            printf ("note from %s(), line %d: %s isn't open, %s was cancelled\n",
                   __func__, __LINE__, TREE_HTML_LOG_FILE_NAME, __func__);
            return;
        }
    }

    if (message == NULL)
        fprintf(Tree_html_log_file, "<h2>dump%d</h2>\n\n", tree->graphic_dump_number);
    else
        fprintf(Tree_html_log_file, "<h2>%s</h2>\n\n", message);

    TreeCreateInformationTable(tree);

    TreeCreateGraphic(tree);

    fprintf(Tree_html_log_file, "<hr>\n\n");

    tree->graphic_dump_number++;
}


Start_log_err_t TreeStartLogging(Tree_t* tree) {
    assert(tree != NULL);

    time_t current_time = time(NULL);
    struct tm* local_time = localtime(&current_time);

    char time_suffix[MAX_TIME_SUFFIX_SIZE] = {};
    strftime(time_suffix, MAX_TIME_SUFFIX_SIZE, "_%H_%M_%S-%d_%m_%Y", local_time);

    char folder_name[MAX_FOLDER_NAME_SIZE] = {};
    snprintf(folder_name, sizeof(folder_name), "%s%s-%d",
             TREE_DUMP_FOLDER_PREFIX, time_suffix, Log_counter);

    Log_counter++;

    strncpy(tree->dump_folder_name, folder_name, MAX_FOLDER_NAME_SIZE);

    char command[MAX_COMMAND_SIZE] = {};
    snprintf(command, sizeof(command), "mkdir \"%s/%s\" 2>nul",
             TREE_DUMP_FOLDER_PREFIX, folder_name);

    system(command);

    char html_log_file_path[MAX_FILE_NAME_SIZE] = {};
    snprintf(html_log_file_path, sizeof(html_log_file_path), "%s/%s/%s",
            TREE_DUMP_FOLDER_PREFIX, folder_name, TREE_HTML_LOG_FILE_NAME);

    Tree_html_log_file = fopen(html_log_file_path, "w");
    if (Tree_html_log_file == NULL) {
        printf ("note from %s(), line %d: can't open %s, %s was cancelled\n",
               __func__, __LINE__, html_log_file_path, __func__);
        return START_LOG_OPEN_ERROR;
    }

    fprintf(Tree_html_log_file,
        "<meta charset=\"UTF-8\">\n\n"
        "<style>\n"
        "\tbody {background-color: %s; font-family: sans-serif; margin: 20px;}\n"
        "\tbody::before {content: \"\"; position: fixed; top: 0; left: 0; width: 100%%; height: 100%%; z-index: -1;\n"
        "\t\t\t\t  background-image: url('../%s'); background-repeat: no-repeat;\n"
		"\t\t\t\t  background-size: cover; background-position: right;}\n"
        "\th1 {text-align: center; color: %s;}\n"
        "\th2 {text-align: center; color: %s;font-size: 20px; margin-top: 20px; margin-bottom: 20px;}\n"
        "\th3 {color: %s; font-size: 18px; margin-top: 40px; margin-bottom: 10px;}\n"
        "\thr {border: none; height: 3px; background-color: %s; margin: 20px 0;}\n"
        "\ttable {border-collapse: collapse; max-width: fit-content;}\n"
        "\ttd {border: 2px solid %s; padding: 10px; text-align: center; font-weight: bold; color: %s}\n"
        "\t.data_table tr:first-child td {background-color: %s; font-size: 14px; font-weight: bold; color: %s;}\n"
        "\t.tree_information_table td:first-child {background-color: %s; font-size: 14px; font-weight: bold; color: %s;}\n"
        "</style>\n\n"
        "<h1>Log</h1>\n\n"
        "<hr>\n\n",
        BACK_COLOR, BACKGROUND_IMAGE_NAME,
        FRAME_COLOR, FRAME_COLOR, FRAME_COLOR, FRAME_COLOR, DARK_COLOR,
        INFO_COLOR, BACKLIGHT_COLOR, FRAME_COLOR, BACKLIGHT_COLOR, FRAME_COLOR);

    return START_LOG_NORMAL;
}


void TreeCreateInformationTable(Tree_t* tree) {
    assert(tree != NULL);

    if (Tree_html_log_file == NULL) {
        printf ("note from %s(), line %d: %s isn't open, %s was cancelled\n",
               __func__, __LINE__, TREE_HTML_LOG_FILE_NAME, __func__);
        return;
    }

    fprintf(Tree_html_log_file,
        "<h3>Information</h3>\n"
        "<table class = \"tree_information_table\">\n"
        "\t<tr><td>root</td><td>%p</td></tr>\n"
        "\t<tr><td>size</td><td>%ld</td></tr>\n",
        tree->root, tree->size);

    fprintf(Tree_html_log_file, "\t<tr><td>errors</td><td>");
    TreeHtmlPrintErrors(tree);
    fprintf(Tree_html_log_file, "</td></tr>\n</table>\n\n");
}


#define TREE_HTML_CHECK_ERROR(errors_code, checking_error)  \
    if (((errors_code) & (checking_error)) != 0) {          \
        fprintf(Tree_html_log_file, #checking_error "<br>");\
    }

void TreeHtmlPrintErrors(Tree_t* tree) {
    assert(tree != NULL);

    if (Tree_html_log_file == NULL) {
        printf ("note from %s(), line %d: %s isn't open, %s was cancelled\n",
               __func__, __LINE__, TREE_HTML_LOG_FILE_NAME, __func__);
        return;
    }

    if (tree->error == TREE_NORMAL) {
        fprintf(Tree_html_log_file, "no error");
        return;
    }

    TREE_HTML_CHECK_ERROR(tree->error, TREE_ROOT_ERROR);
    TREE_HTML_CHECK_ERROR(tree->error, TREE_SIZE_ERROR);
    TREE_HTML_CHECK_ERROR(tree->error, TREE_LINK_ERROR);
}


void TreeCreateGraphic(Tree_t* tree) {
    assert(tree != NULL);

    Tree_graphviz_file = fopen(TREE_GRAPHVIZ_FILE_NAME, "w");
    if (Tree_graphviz_file == NULL) {
        printf ("note from %s(), line %d: %s isn't open, %s was cancelled\n",
               __func__, __LINE__, TREE_GRAPHVIZ_FILE_NAME, __func__);
        return;
    }

    TreeCreatePng(tree);

    fclose(Tree_graphviz_file);
    Tree_graphviz_file = NULL;

    char dump_file_name[MAX_FILE_NAME_SIZE] = {};
    snprintf(dump_file_name, sizeof(dump_file_name), "dump%d.png", tree->graphic_dump_number);

    char command[MAX_COMMAND_SIZE] = {};
    snprintf(command, sizeof(command), "dot -Tpng \"%s\" -o \"%s/%s/%s\"",
             TREE_GRAPHVIZ_FILE_NAME, TREE_DUMP_FOLDER_PREFIX, tree->dump_folder_name, dump_file_name);

    system(command);

    fprintf(Tree_html_log_file, "<h3>Graphic</h3>\n<img src=\"%s\" alt=\"%s\">\n\n",
            dump_file_name, dump_file_name);
}


void TreeCreatePng(Tree_t* tree) {
    assert(tree != NULL);

    if (Tree_graphviz_file == NULL) {
        printf ("note from %s(), line %d: %s isn't open, %s was cancelled\n",
               __func__, __LINE__, TREE_GRAPHVIZ_FILE_NAME, __func__);
        return;
    }

    fprintf(Tree_graphviz_file, "digraph G {\n\n");
    fprintf(Tree_graphviz_file, "bgcolor = \"transparent\"\n");//, BACK_COLOR);
    fprintf(Tree_graphviz_file, "node [shape = none];\n\n");

    TreeCreateNodes(tree);

    TreeCreateLinks(tree);

    fprintf(Tree_graphviz_file, "}\n");
}


void TreeCreateNodes(Tree_t* tree) {
    assert(tree != NULL);

    if (Tree_graphviz_file == NULL) {
        printf ("note from %s(), line %d: %s isn't open, %s was cancelled\n",
               __func__, __LINE__, TREE_GRAPHVIZ_FILE_NAME, __func__);
        return;
    }

    RecursiveTreeCreateNodes(tree, tree->root);
}

void RecursiveTreeCreateNodes(Tree_t* tree, Tree_node_t* current_node) {
    assert(tree != NULL);

    if (current_node != NULL) {
        RecursiveTreeCreateNodes(tree, current_node->left_branch);

        TreeCreateNode(tree, current_node);

        RecursiveTreeCreateNodes(tree, current_node->right_branch);
    }
}


void TreeCreateNode(Tree_t* tree, Tree_node_t* node) {
    assert(tree != NULL); assert(node != NULL);

    if (Tree_graphviz_file == NULL) {
        printf ("note from %s(), line %d: %s isn't open, %s was cancelled\n",
               __func__, __LINE__, TREE_GRAPHVIZ_FILE_NAME, __func__);
        return;
    }

    fprintf(Tree_graphviz_file,
        "node%p [label=<\n"
            "\t<TABLE BORDER = \"1\" CELLBORDER = \"0\" CELLSPACING = \"0\" CELLPADDING=\"4\" STYLE = \"ROUNDED\"\n",
            node);

    if (node->kind == NUM)
        fprintf(Tree_graphviz_file,
            "\tCOLOR = \"%s\"\n"
            "\tBGCOLOR = \"%s\">\n"
            "\t<TR><TD COLSPAN = \"2\"><FONT COLOR = \"%s\">%.2lf</FONT></TD></TR>\n",
            NUM_LINE_COLOR, NUM_FILL_COLOR, NUM_FONT_COLOR, node->value.number);
    else if (node->kind == OP && node->value.operation == ACT)
        fprintf(Tree_graphviz_file,
            "\tCOLOR = \"%s\"\n"
            "\tBGCOLOR = \"%s\">\n"
            "\t<TR><TD COLSPAN = \"2\"><FONT COLOR = \"%s\">%s</FONT></TD></TR>\n",
            ACT_LINE_COLOR, ACT_FILL_COLOR, ACT_FONT_COLOR, GetOpDesignation(node->value.operation));
    else if (node->kind == OP && node->value.operation == PAR)
        fprintf(Tree_graphviz_file,
            "\tCOLOR = \"%s\"\n"
            "\tBGCOLOR = \"%s\">\n"
            "\t<TR><TD COLSPAN = \"2\"><FONT COLOR = \"%s\">%s</FONT></TD></TR>\n",
            PAR_LINE_COLOR, PAR_FILL_COLOR, PAR_FONT_COLOR, GetOpDesignation(node->value.operation));
    else if (node->kind == OP && node->value.operation == ARG)
        fprintf(Tree_graphviz_file,
            "\tCOLOR = \"%s\"\n"
            "\tBGCOLOR = \"%s\">\n"
            "\t<TR><TD COLSPAN = \"2\"><FONT COLOR = \"%s\">%s</FONT></TD></TR>\n",
            ARG_LINE_COLOR, ARG_FILL_COLOR, ARG_FONT_COLOR, GetOpDesignation(node->value.operation));
    else if (node->kind == OP && ((node->value.operation == IF) || (node->value.operation == WHILE)))
        fprintf(Tree_graphviz_file,
            "\tCOLOR = \"%s\"\n"
            "\tBGCOLOR = \"%s\">\n"
            "\t<TR><TD COLSPAN = \"2\"><FONT COLOR = \"%s\">%s</FONT></TD></TR>\n",
            CTRL_LINE_COLOR, CTRL_FILL_COLOR, CTRL_FONT_COLOR, GetOpDesignation(node->value.operation));
    else if (node->kind == OP)
        fprintf(Tree_graphviz_file,
            "\tCOLOR = \"%s\"\n"
            "\tBGCOLOR = \"%s\">\n"
            "\t<TR><TD COLSPAN = \"2\"><FONT COLOR = \"%s\">%s</FONT></TD></TR>\n",
            OP_LINE_COLOR, OP_FILL_COLOR, OP_FONT_COLOR, GetOpDesignation(node->value.operation));
    else if (node->kind == SYN)
        fprintf(Tree_graphviz_file,
            "\tCOLOR = \"%s\"\n"
            "\tBGCOLOR = \"%s\">\n"
            "\t<TR><TD COLSPAN = \"2\"><FONT COLOR = \"%s\">%s</FONT></TD></TR>\n",
            SYN_LINE_COLOR, SYN_FILL_COLOR, SYN_FONT_COLOR, GetSynDesignation(node->value.syn_unit));
    else if (node->kind == NAME)
        fprintf(Tree_graphviz_file,
            "\tCOLOR = \"%s\"\n"
            "\tBGCOLOR = \"%s\">\n"
            "\t<TR><TD COLSPAN = \"2\"><FONT COLOR = \"%s\">%s</FONT></TD></TR>\n",
            VAR_LINE_COLOR, VAR_FILL_COLOR, VAR_FONT_COLOR, node->value.name);
    else if (node->kind == DEF)
        fprintf(Tree_graphviz_file,
            "\tCOLOR = \"%s\"\n"
            "\tBGCOLOR = \"%s\">\n"
            "\t<TR><TD COLSPAN = \"2\"><FONT COLOR = \"%s\">%s</FONT></TD></TR>\n",
            DEF_LINE_COLOR, DEF_FILL_COLOR, DEF_FONT_COLOR, node->value.define);
    else
        printf ("unknown node kind %d\n", node->kind);

    fprintf(Tree_graphviz_file,
            "\t</TABLE>\n"
        ">];\n\n");
}


const char* GetOpDesignation(Operation_number_t operation_number) {
    for (int op_index = 0; op_index < (sizeof(Op_designation) / sizeof(Op_designation_t));
         op_index++) {
        if (Op_designation[op_index].operation_number == operation_number)
            return Op_designation[op_index].operation_designation;
    }

    printf ("unknown operation %d, it will be written as %s\n", operation_number, NIL);
    return NIL;
}


const char* GetSynDesignation(Syn_unit_number_t syn_unit_number) {
    for (int syn_index = 0; syn_index < (sizeof(Syn_designation) / sizeof(Op_designation_t));
         syn_index++) {
        if (Syn_designation[syn_index].syn_unit_number == syn_unit_number)
            return Syn_designation[syn_index].syn_unit_designation;
    }

    printf ("unknown syntax unit %d, it will be written as %s\n", syn_unit_number, NIL);
    return NIL;
}


void TreeCreateLinks(Tree_t* tree) {
    assert(tree != NULL);

    if (Tree_graphviz_file == NULL) {
        printf ("note from %s(), line %d: %s isn't open, %s was cancelled\n",
               __func__, __LINE__, TREE_GRAPHVIZ_FILE_NAME, __func__);
        return;
    }

    if (tree->root != NULL)
        RecursiveCreatLinks(tree, tree->root);
}

void RecursiveCreatLinks(Tree_t* tree, Tree_node_t* current_node) {
    assert(tree != NULL); assert(current_node != NULL);

    if (current_node->left_branch != NULL) {
        TreeCreateLink(tree, current_node, current_node->left_branch, LEFT);
        RecursiveCreatLinks(tree, current_node->left_branch);
    }

    if (current_node->right_branch != NULL) {
        TreeCreateLink(tree, current_node, current_node->right_branch, RIGHT);
        RecursiveCreatLinks(tree, current_node->right_branch);
    }
}


void TreeCreateLink(Tree_t* tree, Tree_node_t* from_node, Tree_node_t* to_node, Walk_div_t div) {
    assert(tree != NULL); assert(from_node != NULL); assert(to_node != NULL);

    if (Tree_graphviz_file == NULL) {
        printf ("note from %s(), line %d: %s isn't open, %s was cancelled\n",
               __func__, __LINE__, TREE_GRAPHVIZ_FILE_NAME, __func__);
        return;
    }

    const char* color = NULL;
    float thickness = DEFAULT_THICKNESS;

    if ((from_node->left_branch != to_node) && (from_node->right_branch != to_node)) {
        color = LINE_ERROR_COLOR;
        thickness = ERROR_THICKNESS;
    }
    else if (div == LEFT)
        color = LINE_LEFT_COLOR;
    else if (div == RIGHT)
        color = LINE_RIGHT_COLOR; // REVIEW red color if not double lnk with parent or not increase root distance
    else
        return;

    fprintf(Tree_graphviz_file, "node%p -> node%p [dir = forward, penwidth = %f, color = \"%s\"];\n",
            from_node, to_node, thickness, color);
}
