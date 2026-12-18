#include <sys/stat.h> //FIXME  dobavit symvoli na taiwanskuyu klavu
#include <fcntl.h> //FIXME commentarii v assembler
#include <wctype.h> // FIXME mb vezde abort
#include <windows.h>
#include <wchar.h>
#include "Tree.c"

enum {MAIN_NORMAL = 0, MAIN_CLA_ERROR = 1, MAIN_READ_ERROR = 2, MAIN_MEMORY_ERROR = 3,
      MAIN_OPEN_ERROR = 4, MAIN_PREPROCESSOR_ERROR = 5, MAIN_LEXICAL_ERROR = 6,
      MAIN_SYNTACTIC_ERROR = 7, MAIN_GENERATE_ERROR = 8};

#define ASM_FILE_NAME "assembler_code.txt"
#define DEFAULT_EXECUTABLE_FILE_NAME "KP.bin"
#define MAX_TOKEN_COUNT 1000

wchar_t* GetCode(const char* filename);

void PrintLocation(wchar_t* code, wchar_t* in_code_ptr, int line);

void FreeTokens(Tree_node_t* token_array[]);

int GetRank(Operation_number_t operation_number);

#include "DCL.c"
#include "operations.c"

#include "preprocessor.c"
#include "lexicalAnalyzer.c"
#include "syntacticAnalyzer.c"
#include "codeGenerator.c"


int main(int argc, char* argv[]) {
    _setmode(_fileno(stderr), _O_U8TEXT);//---

    if (argc < 2) {
        fwprintf(stderr, L"failed to get result file name", STACK_LOG_FILE_NAME);
        return MAIN_CLA_ERROR;
    }

    Stack_log_file = fopen(STACK_LOG_FILE_NAME, "w");
    if (Stack_log_file == NULL) {
        fwprintf(stderr, L"failed to open with \"w\" permission - %s", STACK_LOG_FILE_NAME);
        return MAIN_OPEN_ERROR;
    }

    wchar_t* code = GetCode(argv[1]);
    if (code == NULL)
        return MAIN_READ_ERROR;

    Ppc_err_t ppc_res = Preprocessor(code);
    if (ppc_res != PPC_NORMAL) {
        free(code);
        return MAIN_PREPROCESSOR_ERROR;
    }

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
        FreeTokens(token_array); free(code); fclose(Stack_log_file); fclose(asm_file); // FIXME tut namdo osvobojdat token_array celikom
        return MAIN_LEXICAL_ERROR;
    }

    Syn_err_t syn_res = SyntacticAnalyzer(code, parse_tree, token_array);
    if (syn_res != SYN_NORMAL) {
        TreeDestroy(parse_tree); free(code); fclose(Stack_log_file); fclose(asm_file);
        return MAIN_SYNTACTIC_ERROR;
    }

    Gen_err_t gen_res = GenerateCode(asm_file, code, parse_tree);
    if (gen_res != GEN_NORMAL) {
        TreeDestroy(parse_tree); free(code); fclose(Stack_log_file); fclose(asm_file);
        return MAIN_GENERATE_ERROR;
    }

    TreeGraphicDump(parse_tree, "parse tree");

    TreeDestroy(parse_tree);
    free(code);
    fclose(Stack_log_file);
    fclose(asm_file);

    char command[MAX_COMMAND_SIZE] = {};
    snprintf(command, MAX_COMMAND_SIZE, "powershell -File compile_asm.ps1 \"%s\" \"%s\"",
             ASM_FILE_NAME, (argc >= 3) ? argv[2] : DEFAULT_EXECUTABLE_FILE_NAME);
    system(command);

    return MAIN_NORMAL;
}


wchar_t* GetCode(const char* filename) {
    assert(filename != NULL);

    struct stat file_stat = {};
    stat(filename, &file_stat);

    char* content = (char*)calloc(file_stat.st_size + 1, sizeof(char));
    if (content == NULL) {
        PrintErrorMessage("failed to allocate memory", content);
        return NULL;
    }

    int file_descriptor = open(filename, O_RDONLY | O_BINARY);
    if (file_descriptor < 0) {
        fwprintf(stderr, L"failed to open with \"rb\" permission - %s", filename);
        free(content);
        return NULL;
    }

    ssize_t content_size = read(file_descriptor, content, file_stat.st_size);
    if (content_size < 0) {
        PrintErrorMessage("failed to read", filename);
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
    enter_finder++; // set to start of line

    size_t offset = in_code_ptr - enter_finder;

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
        if (token_array[token_index]->kind == SYN)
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
