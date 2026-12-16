#include <sys/stat.h> //FIXME  dobavit symvoli na taiwanskuyu klavu
#include <fcntl.h> //FIXME commentarii v assembler
#include <wctype.h>
#include <windows.h>
#include <wchar.h>
#include "Tree.c"

enum {MAIN_NORMAL = 0, MAIN_READ_ERROR = 1, MAIN_MEMORY_ERROR = 2, MAIN_OPEN_ERROR = 3,
      MAIN_LEXICAL_ERROR = 4, MAIN_SYNTACTIC_ERROR = 5, MAIN_GENERATE_ERROR = 6};

#define CODE_FILE_NAME "code.txt"
#define ASM_FILE_NAME "assembler_code.txt"
#define MAX_TOKEN_COUNT 1000

//#define PrintErrorMessage(message, object)                                                         \
//    fwprintf(stderr, L"%s: %s(): %s - %s, line %d\n", __FILE__, __func__, message, #object, __LINE__);

wchar_t* GetCode(const char* filename);

void PrintLocation(wchar_t* code, wchar_t* in_code_ptr, int line);

void FreeTokens(Tree_node_t* token_array[]);

int GetRank(Operation_number_t operation_number);

#include "DCL.c"
#include "operationsCalc.c"
#include "operations.c"

#include "lexicalAnalyzer.c"
#include "syntacticAnalyzer.c"
#include "codeGenerator.c"


int main() {
    _setmode(_fileno(stderr), _O_U8TEXT);//---

    wchar_t* code = GetCode("code.txt");
    if (code == NULL)
        return MAIN_READ_ERROR;

    Tree_t* parse_tree = TreeInit();
    if (parse_tree == NULL)
        return MAIN_MEMORY_ERROR;

    FILE* asm_file = fopen(ASM_FILE_NAME, "w");
    if (asm_file == NULL) {
        fwprintf(stderr, L"failed to open with \"w\" permission - %s", ASM_FILE_NAME);
        return MAIN_OPEN_ERROR;
    }

    Tree_node_t* token_array[MAX_TOKEN_COUNT] = {};

    Lex_err_t lex_res = LexicalAnalyzer(code, parse_tree, token_array);
    if (lex_res != LEX_NORMAL) {
        FreeTokens(token_array); free(code);
        return MAIN_LEXICAL_ERROR;
    }

    Syn_err_t syn_res = SyntacticAnalyzer(code, parse_tree, token_array);
    if (syn_res != SYN_NORMAL) {
        TreeDestroy(parse_tree); free(code); // FIXME visachie uzli || osvobojdat skipnutie tokeni mb eto budut odni i te je; ili mojno pomechat tipom NONE kakie osvobodilis ||
        return MAIN_SYNTACTIC_ERROR;
    }

    Syn_err_t gen_res = CodeGenerator(asm_file, code, parse_tree);
    if (gen_res != GEN_NORMAL) {
        TreeDestroy(parse_tree); free(code);
        return MAIN_GENERATE_ERROR;
    }

    TreeGraphicDump(parse_tree, "parse tree");

    TreeDestroy(parse_tree);
    free(code);
}


wchar_t* GetCode(const char* filename) { // REVIEW binary
    assert(filename != NULL);

    struct stat file_stat = {};
    stat(filename, &file_stat);

    char* content = (char*)calloc(file_stat.st_size + 1, sizeof(char));
    if (content == NULL) {
        PrintErrorMessage("Failed to allocate memory", content);
        return NULL;
    }

    int file_descriptor = open(filename, O_RDONLY | O_BINARY);
    if (file_descriptor < 0) {
        PrintErrorMessage("Failed to open with mode O_RDONLY", filename);
        free(content);
        return NULL;
    }

    ssize_t content_size = read(file_descriptor, content, file_stat.st_size);
    if (content_size < 0) {
        PrintErrorMessage("Failed to read", filename);
        free(content);
        close(file_descriptor);
        return NULL;
    }

    content[content_size] = '\0';

    ssize_t code_size = MultiByteToWideChar(CP_UTF8, 0, content, -1, NULL, 0);
    wchar_t* code = (wchar_t*)calloc(code_size, sizeof(wchar_t));

    MultiByteToWideChar(CP_UTF8, 0, content, -1, code, code_size);

    free(content);
    close(file_descriptor);
    return code;
}


void PrintLocation(wchar_t* code, wchar_t* in_code_ptr, int line) {
    assert(code != NULL); assert(in_code_ptr != NULL);

    fwprintf(stderr, L"line: %d\n", line);

    wchar_t* enter_finder = in_code_ptr;
    for (; (*enter_finder != L'\n') && (enter_finder > code); enter_finder--);

    size_t offset = in_code_ptr - enter_finder;

    enter_finder++;
    for (; (*enter_finder != L'\n') && (*enter_finder != L'\0'); enter_finder++)
        fwprintf(stderr, L"%lc", *enter_finder);
    fwprintf(stderr, L"\n");

    for (size_t i = 0; i < offset; i++)
        fwprintf(stderr, L" ");
    fwprintf(stderr, L"^");
    fwprintf(stderr, L"\n");
}


void FreeTokens(Tree_node_t* token_array[]) {
    assert(token_array != NULL);

    size_t token_index = 0;
    for (; !((token_array[token_index]->kind == SYN) &&
             (token_array[token_index]->value.syn_unit == TER)); token_index++) {
        /*wprintf(L"%d ", token_array[token_index]->line);
        if (token_array[token_index]->kind == NUM)
            wprintf(L"\"%lf\"", token_array[token_index]->value.number);
        else if (token_array[token_index]->kind == OP)
            wprintf(L"\"%ls\"", GetOpDesignation(token_array[token_index]->value.operation));
        else if (token_array[token_index]->kind == SYN)
            wprintf(L"syn\"%d\"", token_array[token_index]->value.syn_unit);
        else if (token_array[token_index]->kind == NAME)
            wprintf(L"\"%ls\"", token_array[token_index]->value.name);
        wprintf(L"\n");*/

        if ((token_array[token_index]->kind == NAME) &&
            (token_array[token_index]->value.name != NULL))
            free(token_array[token_index]->value.name);

        free(token_array[token_index]);
    }

    free(token_array[token_index]);
}

#define GET_RANK_IN(operations, operation_number)                                \
    for (int op_index = 0; op_index < (sizeof(operations) / sizeof(Operation_t));\
         op_index++) {                                                           \
        if (operations[op_index].operation_number == operation_number)           \
            return operations[op_index].rank;                                    \
    }

int GetRank(Operation_number_t operation_number) {
    GET_RANK_IN(Operations, operation_number);
    GET_RANK_IN(Service_operations, operation_number);

    wprintf (L"unknown operation %d\n", operation_number);
    return INCORRECT_RANK;
}
