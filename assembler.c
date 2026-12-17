#include "math.h"

#include "asm.h" // REVIEW .h file

#define DEFAULT_TEXT_FILE_NAME "code.txt" // NOTE binary field
#define DEFAULT_CODE_FILE_NAME "code.bin"
#define MAX_LABELS_COUNT 100
#define ITERATING_COUNT 2

//#define COMMAND_SIZE = sizeof(int)
//#define ARGUMENT_SIZE = sizeof(double)
//#define ARGUMENT_SPECIFIER = "%d"

enum {MAIN_NORMAL = 0, MAIN_CODE_BUFFER_ERROR = 1, MAIN_MAKE_ERROR = 2};      // return of main()
typedef enum {SET_LABEL_NORMAL = 0, SET_LABEL_MEMORY_ERROR = 1,
              SET_LABEL_IDENTIFICATION_ERROR = 2}            Set_label_err_t; // return of SetLabel()
typedef enum {MAKE_NORMAL      = 0, MAKE_OPEN_ERROR     = 1,
              MAKE_LABEL_ERROR = 2, MAKE_COMMAND_ERROR  = 3,
              MAKE_SIZE_ERROR  = 4, MAKE_OFFSET_ERROR   = 5,
              MAKE_IP_ERROR    = 6, MAKE_ARGUMENT_ERROR = 7} Make_err_t;      // return of MakeCodeFile()
typedef enum {SUCCESS = 0, UNRECOGNIZED = 1}                 Make_rep_t;      // return of MakeArgument()

#define PrintErrorMessage(message, object)                                                         \
    fprintf(stderr, "%s: %s(): %s - %s, line %d\n", __FILE__, __func__, message, object, __LINE__);

struct Label_t {
    LABEL_t label_position;
    char label_name[MAX_LEXEME_SIZE];
};

struct Assembler_ctx {
    FILE* code_file;
    SIGNATURE_t signature = SIGNATURE;

    Make_err_t error = MAKE_NORMAL;
    int registers_count = sizeof(Registers) / sizeof(Register_t);
    int operations_count = sizeof(Operations) / sizeof(Operation_t);
    Label_t labels[MAX_LABELS_COUNT] = {};

    char lexeme[MAX_LEXEME_SIZE] = {};
    Comm_byte_code_t comm_byte_code = {};
    Arg_byte_code_t arg_byte_code = {};
    size_t offset = 0;
    size_t read_symbols_count = 0;
    int next_is_argument = 0;

    int iterating = 0;
};

char* GetCodeBuffer(const char* filename); // REVIEW get double arguments

Make_err_t MakeCodeFile(const char* filename, char* code_buffer); // NOTE signature

void ResetContext(Assembler_ctx* ctx);

void SkipComment(char* code_buffer, Assembler_ctx* ctx);

Make_err_t MakeVerify(Assembler_ctx* ctx);

Make_rep_t MakeArgumentCode(Assembler_ctx* ctx);

void RewriteComm(Assembler_ctx* ctx, unsigned short mode);

Make_rep_t MakeRamIndexCode(Assembler_ctx* ctx);

Make_rep_t MakeLabelCode(Assembler_ctx* ctx);

Make_rep_t MakeRegisterCode(Assembler_ctx* ctx);

Make_rep_t MakeDigitCode(Assembler_ctx* ctx);

Set_label_err_t SetLabel(Assembler_ctx* ctx);

unsigned short GetCommandCode(Assembler_ctx* ctx);

int main(int argc, char* argv[]) { // TODO comments
    const char* text_file_name = NULL;
    const char* code_file_name = NULL;
    if (argc >= 3) {
        text_file_name = argv[1];
        code_file_name = argv[2];
    }
    else {
        text_file_name = DEFAULT_TEXT_FILE_NAME;
        code_file_name = DEFAULT_CODE_FILE_NAME;
    }

    char* code_buffer = GetCodeBuffer(text_file_name);
    if (code_buffer == NULL)
        return MAIN_CODE_BUFFER_ERROR;

    Make_err_t make_code_res = MakeCodeFile(code_file_name, code_buffer);
    if (make_code_res != MAKE_NORMAL)
        return MAIN_MAKE_ERROR;
}


char* GetCodeBuffer(const char* filename) {
    assert(filename != NULL);

    struct stat file_stat = {};
    stat(filename, &file_stat);

    char* buffer = (char*)calloc(file_stat.st_size, sizeof(char));
    if (buffer == NULL) {
        PrintErrorMessage("Failed to allocate memory", "buffer");
        return NULL;
    }

    int file_descriptor = open(filename, O_RDONLY);
    if (file_descriptor < 0) {
        PrintErrorMessage("Failed to open with mode O_RDONLY", filename);
        free(buffer);
        return NULL;
    }

    ssize_t text_size = read(file_descriptor, buffer, file_stat.st_size);
    if (text_size < 0) {
        PrintErrorMessage("Failed to read", filename);
        free(buffer);
        close(file_descriptor);
        return NULL;
    }
    buffer[text_size] = '\0';

    close(file_descriptor);

    return buffer;
}


#define WRITE(variable, file) fwrite(&variable, sizeof(variable), 1, file);

Make_err_t MakeCodeFile(const char* filename, char* code_buffer) { // STUB split on funk
    Assembler_ctx ctx = {};

    ctx.code_file = fopen(filename, "wb"); // REVIEW add return
    if (ctx.code_file == NULL) {
        PrintErrorMessage("Failed to open with \"wb\" permission", filename);
        return MAKE_OPEN_ERROR;
    }

    ctx.error = MAKE_NORMAL;

    for (int i = 0; i < MAX_LABELS_COUNT; i++) ctx.labels[i].label_position = -1;

    for (ctx.iterating = 0; ctx.iterating < ITERATING_COUNT; ctx.iterating++) {
        ResetContext(&ctx);

        WRITE(ctx.signature, ctx.code_file);

        while(sscanf(code_buffer + ctx.offset, "%s%n", ctx.lexeme, &ctx.read_symbols_count) > 0) {
            if (ctx.lexeme[0] == '#') {
                ctx.offset += ctx.read_symbols_count;
                SkipComment(code_buffer, &ctx);
                continue;
            }

            ctx.offset += ctx.read_symbols_count;

            if (MakeVerify(&ctx) != MAKE_NORMAL) // NOTE verify
                return ctx.error;

            if (ctx.next_is_argument > 0) {
                if (MakeArgumentCode(&ctx) == UNRECOGNIZED) {
                    printf("%s: unrecognized argument %s\n", __FILE__, ctx.lexeme);
                    return MAKE_ARGUMENT_ERROR;
                }

                ctx.next_is_argument--;
            }
            else {
                if (ctx.lexeme[0] == ':') { // TODO labels errors
                    if (SetLabel(&ctx) != SET_LABEL_NORMAL) {
                        printf("%s: impossible to find label with name %s\n\n", __FILE__, ctx.lexeme);
                        fclose(ctx.code_file);
                        return MAKE_LABEL_ERROR;
                    }
                }
                else {
                    ctx.comm_byte_code.whole.mode = 0;
                    ctx.comm_byte_code.whole.number = GetCommandCode(&ctx);
                    if (ctx.comm_byte_code.whole.number == UNUSEING_COMMAND_NUMBER) {
                        printf("%s: unknown command with name %s\n\n", __FILE__, ctx.lexeme);
                        fclose(ctx.code_file);
                        return MAKE_COMMAND_ERROR;
                    }

                    WRITE(ctx.comm_byte_code, ctx.code_file);
                }
            }

            if (MakeVerify(&ctx) != MAKE_NORMAL)
                return ctx.error;
        }

        fseek(ctx.code_file, 0, SEEK_SET);
    }

    fclose(ctx.code_file);
    return MAKE_NORMAL;
}

void ResetContext(Assembler_ctx* ctx) {
    assert(ctx != NULL);

    ctx->offset = 0;
    ctx->read_symbols_count = 0;
    ctx->next_is_argument = 0;
}

void SkipComment(char* code_buffer, Assembler_ctx* ctx) {
    assert(ctx != NULL);

    while (code_buffer[ctx->offset++] != '\n');
}


Make_err_t MakeVerify(Assembler_ctx* ctx) {
    assert(ctx != NULL);

    if (ctx->code_file == NULL) {
        printf("%s: incorrect file pointer to code file\n", __FILE__);
        return MAKE_OPEN_ERROR;
    }

    if (ctx->registers_count < 0) {
        printf("%s: incorrect size of registers array %d\n", __FILE__, ctx->registers_count);
        return MAKE_SIZE_ERROR;
    }

    if (ctx->operations_count < 0) {
        printf("%s: incorrect size of operations array %d\n", __FILE__, ctx->operations_count);
        return MAKE_SIZE_ERROR;
    }

    if (ctx->offset < 0) {
        printf("%s: incorrect offset %d\n", __FILE__, ctx->offset);
        return MAKE_OFFSET_ERROR;
    }

    if (ctx->next_is_argument < 0) {
        printf("%s: incorrect number of next arguments %d\n", __FILE__, ctx->next_is_argument);
        return MAKE_ARGUMENT_ERROR;
    }

    return MAKE_NORMAL;
}


Make_rep_t MakeArgumentCode(Assembler_ctx* ctx) { // REVIEW split on funk
    assert(ctx != NULL);

    if (isalpha(ctx->lexeme[0]))
        return MakeRegisterCode(ctx);

    if (ctx->lexeme[0] == '[')
        return MakeRamIndexCode(ctx);

    if (ctx->lexeme[0] == ':')
        return MakeLabelCode(ctx);

    return MakeDigitCode(ctx);
}


void RewriteComm(Assembler_ctx* ctx, unsigned short mode) {
    ctx->comm_byte_code.whole.mode |= mode;
    fseek(ctx->code_file, -(ptrdiff_t)sizeof(ctx->comm_byte_code), SEEK_CUR);
    WRITE(ctx->comm_byte_code, ctx->code_file);
}


Make_rep_t MakeRegisterCode(Assembler_ctx* ctx) {
    assert(ctx != NULL);

    for (int i_reg = 0; i_reg < ctx->registers_count; i_reg++) {
        if (strncmp(Registers[i_reg].register_name, ctx->lexeme, MAX_LEXEME_SIZE) == 0) {
            if (ctx->comm_byte_code.whole.number == PUSH)
                RewriteComm(ctx, R_MODE);

            ctx->arg_byte_code.register_number = Registers[i_reg].register_number;
            WRITE(ctx->arg_byte_code.register_number, ctx->code_file);

            return SUCCESS;
        }
    }

    return UNRECOGNIZED;
}

Make_rep_t MakeRamIndexCode(Assembler_ctx* ctx) {
    assert(ctx != NULL);

    unsigned int is_const = 0b000u;
    RAM_INDEX_t ram_index = 0;
    OFFSET_t offset = 0;
    char register_name[MAX_LEXEME_SIZE] = {};

    if (sscanf(ctx->lexeme, "[%[ABMDEFPVRX] + %hd]", register_name, &offset) == 2)
        is_const = C_MODE;
    else sscanf(ctx->lexeme, "[%[ABMDEFPVRX]]", register_name);

    for (int i_reg = 0; i_reg < ctx->registers_count; i_reg++) {  // FIXME for ne vsegda doljen rabotat, scanf ne proverayet nalichye ] na conce
        if (strncmp(Registers[i_reg].register_name, register_name, MAX_LEXEME_SIZE) == 0) {
            if (ctx->comm_byte_code.whole.number == PUSH)
                RewriteComm(ctx, M_MODE | R_MODE | is_const);
            if (ctx->comm_byte_code.whole.number == SET)
                RewriteComm(ctx, M_MODE | R_MODE | is_const);

            ctx->arg_byte_code.register_number = Registers[i_reg].register_number;
            WRITE(ctx->arg_byte_code.register_number, ctx->code_file);

            if (is_const == C_MODE) {
                ctx->arg_byte_code.offset = offset;
                WRITE(ctx->arg_byte_code.offset, ctx->code_file);
            }

            return SUCCESS;
        }
    }

    if (sscanf(ctx->lexeme, "[%zd]", &ram_index) == 1) {
        if (ctx->comm_byte_code.whole.number == PUSH)
            RewriteComm(ctx, M_MODE);
        if (ctx->comm_byte_code.whole.number == SET)
            RewriteComm(ctx, M_MODE);

        ctx->arg_byte_code.ram_index = ram_index;
        WRITE(ctx->arg_byte_code.ram_index, ctx->code_file);

        return SUCCESS;
    }

    return UNRECOGNIZED;
}

Make_rep_t MakeLabelCode(Assembler_ctx* ctx) {
    assert(ctx != NULL);

    for (int i_lab = 0; (i_lab < MAX_LABELS_COUNT) && (ctx->labels[i_lab].label_position >= 0);  i_lab++) {
        if (strncmp(ctx->labels[i_lab].label_name, ctx->lexeme, MAX_LEXEME_SIZE) == 0) {
            ctx->arg_byte_code.label = ctx->labels[i_lab].label_position;
            WRITE(ctx->arg_byte_code.label, ctx->code_file);

            return SUCCESS;
        }
    }

    ctx->arg_byte_code.label = -1;
    WRITE(ctx->arg_byte_code.label, ctx->code_file);

    return SUCCESS;
}

Make_rep_t MakeDigitCode(Assembler_ctx* ctx) {
    assert(ctx != NULL);

    double original_digit = NAN;
    if (sscanf(ctx->lexeme, "%lf", &original_digit) == 1){
        ctx->arg_byte_code.digit = (DIGIT_t)(original_digit * ACCURACY);
        WRITE(ctx->arg_byte_code.digit, ctx->code_file);

        return SUCCESS;
    }

    return UNRECOGNIZED;
}


Set_label_err_t SetLabel (Assembler_ctx* ctx) {
    assert(ctx != NULL);

    int i_lab = 0;
    for (; (i_lab < MAX_LABELS_COUNT) && (ctx->labels[i_lab].label_position >= 0);  i_lab++) {
        if (strncmp(ctx->labels[i_lab].label_name, ctx->lexeme, MAX_LEXEME_SIZE) == 0) {
            if (ctx->iterating == 0) {
                printf("%s: re-identification of label %s\n", __FILE__, ctx->lexeme);
                return SET_LABEL_IDENTIFICATION_ERROR;
            }
            if (ctx->iterating == 1) return SET_LABEL_NORMAL;
        }
    }

    if (i_lab >= MAX_LABELS_COUNT) {
        printf("%s: not enough memory for label %s, it's max count %d\n", __FILE__, ctx->lexeme, MAX_LABELS_COUNT);
        return SET_LABEL_MEMORY_ERROR;
    }

    ctx->labels[i_lab].label_position = ftell(ctx->code_file);
    strncpy(ctx->labels[i_lab].label_name, ctx->lexeme, MAX_LEXEME_SIZE);

    return SET_LABEL_NORMAL;
}


unsigned short GetCommandCode(Assembler_ctx* ctx) {
    assert(ctx != NULL);

    for (int i_op = 0; i_op < ctx->operations_count; i_op++) {
        if (strncmp(Operations[i_op].operation_name, ctx->lexeme, MAX_LEXEME_SIZE) == 0) {
            ctx->next_is_argument = Operations[i_op].arguments_count;
            return Operations[i_op].operation_number;
        }
    }

    return UNUSEING_COMMAND_NUMBER;
}
