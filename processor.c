#include "version.h" // NOTE factorial quadratic circle

#include <math.h>

#include "processorStack.c" // NOTE README

#define LOG
#ifdef LOG
    #define ONLOG(...) __VA_ARGS__
#else
    #define ONLOG(...)
#endif

#define DEFAULT_CODE_FILE_NAME "code.bin"
#define DUMPED_MEMORY_NUMBER 40
#define REGISTERS_COUNT 10
#define RAM_SIZE 200
#define MAX_COMMAND_COUNT 1000

#define SCREEN_SIZE_X 40
#define SCREEN_SIZE_Y 30

enum {MAIN_NORMAL = 0, MAIN_OPEN_ERROR = 1, MAIN_CODE_BUFFER_ERROR = 2,
      MAIN_CODE_SEGMENT_ERROR = 3, MAIN_PROCESS_INIT_ERROR = 4,
      MAIN_ASSEMBLER_ERROR = 5, MAIN_EXECUTE_ERROR = 6}; // return of main()
typedef enum {EXECUTE_NORMAL = 0, EXECUTE_RECOGNITION_ERROR,
              EXECUTE_EXECUTING_ERROR}    Execute_err_t; // return of ExecuteCommand()
typedef enum {INCORRECT = 0, CORRECT = 1} Correctness_t; // return of Check...Index()

#define PrintErrorMessage(message, object)                                         \
    fprintf(stderr, "%s: %s(): %s - %s, line %d\n", __FILE__, __func__, message, object, __LINE__);

struct Process_t {  // REVIEW struct process
    Byte_t* code_segment;
    Byte_t* ip_ptr; // NOTE not flat code
    Stack_t* numbers_stk;
    DIGIT_t registers[REGISTERS_COUNT] = {};  // REVIEW register
    DIGIT_t ram[RAM_SIZE] = {};
    Stack_t* functions_back_ip_stk;
};

struct Command_t {
    int command_number;
    const char* command_name;
    Stack_report_t (*CommandAction)(Process_t*);
};

Process_t* ProcessInit(const char* filename);

void ProcessDestroy(Process_t* process);

Byte_t* GetCodeSegment(const char* filename);

Correctness_t CheckAssemblerVersion(Process_t* process);

void ProcessDump(Process_t* process, Comm_byte_code_t comm_byte_code, const char* command_name);

void PrintIntArray(const DIGIT_t* arr, size_t arr_size, const char* arr_name);

Execute_err_t ExecuteCommand(Process_t* process); // STUB add &result field for OUT and some new functions

void PrintMalfunction(Stack_report_t last_function_success, const char* function_name);

Correctness_t CheckRegisterNumber(Process_t* process, REGISTER_NUMBER_t register_number);

Correctness_t CheckRamIndex(Process_t* process, RAM_INDEX_t ram_index);

Stack_report_t Halt(Process_t* process);

Stack_report_t Out(Process_t* process);

Stack_report_t Add(Process_t* process);

Stack_report_t Subtract(Process_t* process);

Stack_report_t Multiply(Process_t* process);

Stack_report_t Divide(Process_t* process);

Stack_report_t Below(Process_t* process);

Stack_report_t Above(Process_t* process);

Stack_report_t EqualAbove(Process_t* process);

Stack_report_t EqualBelow(Process_t* process);

Stack_report_t Equal(Process_t* process);

Stack_report_t And(Process_t* process);

Stack_report_t Or(Process_t* process);

Stack_report_t No(Process_t* process);

Stack_report_t Sqrt(Process_t* process);

Stack_report_t Power(Process_t* process);

Stack_report_t Push(Process_t* process);

Stack_report_t Set(Process_t* process);

Stack_report_t Jump(Process_t* process); // REVIEW Jump

Stack_report_t JumpAbove(Process_t* process);

Stack_report_t JumpEqualAbove(Process_t* process);

Stack_report_t JumpBelow(Process_t* process);

Stack_report_t JumpEqualBelow(Process_t* process);

Stack_report_t JumpEqual(Process_t* process);

Stack_report_t JumpNotEqual(Process_t* process);

Stack_report_t Call(Process_t* process);

Stack_report_t Back(Process_t* process);

Stack_report_t Input(Process_t* process);

Stack_report_t Paint(Process_t* process);

static Command_t Commands[] = {
    {HLT,  "HLT",  &Halt},

    {ADD,  "ADD",  &Add},
    {SUB,  "SUB",  &Subtract},
    {MUL,  "MUL",  &Multiply},
    {DIV,  "DIV",  &Divide},
    {POW,  "POW",  &Power},
    {SQRT, "SQRT", &Sqrt},

    {PUSH, "PUSH", &Push},

    {SET,  "SET",  &Set},

    {BEL,  "BEL",  &Below},
    {ABO,  "ABO",  &Above},
    {EBE,  "EBE",  &EqualBelow},
    {EAB,  "EAB",  &EqualAbove},
    {EQ,   "EQ",   &Equal},
    {AND,  "AND",  &And},
    {OR,   "OR",   &Or},

    {JUMP, "JUMP", &Jump},
    {JA,   "JA",   &JumpAbove},
    {JAE,  "JAE",  &JumpEqualAbove},
    {JB,   "JB",   &JumpBelow},
    {JBE,  "JBE",  &JumpEqualBelow},
    {JE,   "JE",   &JumpEqual},
    {JNE,  "JNE",  &JumpNotEqual},

    {CALL, "CALL", &Call},
    {RET,  "RET",  &Back},

    {IN,   "IN",   &Input},
    {OUT,  "OUT",  &Out},

    {NO,   "NO",   &No},

    {PNT,  "PNT",  &Paint},
};


int main(int argc, char* argv[]) {
    const char* filename = NULL;
    if (argc >= 2)
        filename = argv[1];
    else
        filename = DEFAULT_CODE_FILE_NAME;

    log_file = fopen(LOG_FILE_NAME, "w");
    if (log_file == NULL) {
        PrintErrorMessage("Failed to open with \"w\" permission", LOG_FILE_NAME);
        return MAIN_OPEN_ERROR;
    }

    Process_t* process = ProcessInit(filename);
    if (process == NULL) {
        PrintErrorMessage("Failed to initialize", process);
        return MAIN_PROCESS_INIT_ERROR;
    }

    if (CheckAssemblerVersion(process) != CORRECT) {
        ProcessDestroy(process);
        return MAIN_ASSEMBLER_ERROR;
    }

    for(; ; ) {
        if (ExecuteCommand(process) != EXECUTE_NORMAL) {
            ProcessDestroy(process);
            return MAIN_EXECUTE_ERROR;
        }
    }

    ProcessDestroy(process);
    return MAIN_NORMAL;
}


Process_t* ProcessInit(const char* filename) {
    assert(filename != NULL);

    Process_t* process = (Process_t*)malloc(sizeof(Process_t));
    if (process == NULL)
        return NULL;

    Process_t process_initer = {};
    *process = process_initer;

    process->code_segment = GetCodeSegment(filename);  // REVIEW get filename from arv and use console
    if (process->code_segment == NULL) {
        free(process);
        return NULL;
    }

    process->ip_ptr = process->code_segment;

    process->numbers_stk = StackInit(0);
    if (process->numbers_stk->error != STACK_NORMAL) {
        free(process->code_segment); free(process);
        return NULL;
    }

    process->functions_back_ip_stk = StackInit(0);
    if (process->functions_back_ip_stk->error != STACK_NORMAL) {
        free(process->code_segment); free(process); StackDestroy(process->numbers_stk);
        return NULL;
    }

    return process;
}


void ProcessDestroy(Process_t* process) {
    free(process->code_segment);
    StackDestroy(process->numbers_stk);
    StackDestroy(process->functions_back_ip_stk);
    free(process);
}


Byte_t* GetCodeSegment(const char* filename) { // REVIEW binary
    assert(filename != NULL);

    struct stat file_stat = {};
    stat(filename, &file_stat);

    Byte_t* code_segment = (Byte_t*)calloc(file_stat.st_size, sizeof(Byte_t));
    if (code_segment == NULL) {
        PrintErrorMessage("Failed to allocate memory", "code_segment");
        return NULL;
    }

    int file_descriptor = open(filename, O_RDONLY | O_BINARY);
    if (file_descriptor < 0) {
        PrintErrorMessage("Failed to open with mode O_RDONLY", filename);
        free(code_segment);
        return NULL;
    }

    ssize_t code_size = read(file_descriptor, code_segment, file_stat.st_size);
    if (code_size < 0) {
        PrintErrorMessage("Failed to read", filename);
        free(code_segment);
        close(file_descriptor);
        return NULL;
    }

    close(file_descriptor);

    return code_segment;
}


Correctness_t CheckAssemblerVersion(Process_t* process) {
    SIGNATURE_t signature = *(SIGNATURE_t*)process->ip_ptr;
    process->ip_ptr += sizeof(SIGNATURE_t);

    if (signature != SIGNATURE) {
        printf("%s: incorrect assembler version %0.16llX, must be %0.16llX\n", __FILE__, signature, SIGNATURE);
        return INCORRECT;
    }

    return CORRECT;
}


void ProcessDump(Process_t* process, Comm_byte_code_t comm_byte_code, const char* command_name) {
    assert(process != NULL); assert(command_name != NULL);

    fprintf(log_file, "%dm%d - %s:\n\n", comm_byte_code.whole.number, comm_byte_code.whole.mode, command_name);
    fprintf(log_file, "ip = %d\ncode segment:\n", process->ip_ptr - process->code_segment);
    for (int* ip_ptr = (int*)process->code_segment; (ip_ptr - (int*)process->code_segment) < DUMPED_MEMORY_NUMBER; ip_ptr++) {
        if (((ip_ptr - (int*)process->code_segment) % 10) == 0 &&
            (ip_ptr - (int*)process->code_segment) != 0)
            fprintf(log_file, "\n");
        fprintf(log_file, "%.8X ", *ip_ptr);

        //ip_ptr++;
        //fprintf(log_file, "%X\n", *ip_ptr);
    }
    fprintf(log_file, "\n\n");

    PrintIntArray(process->numbers_stk->data, process->numbers_stk->size, "numbers stack");

    PrintIntArray(process->registers, REGISTERS_COUNT, "registers");

    /*fprintf(log_file, "RAM:\n");
    for (size_t i = 0; i < RAM_SIZE; i++) {
        fprintf(log_file, "%-5d ", process->ram[i]);
        if (i % 10 == 9)
            fprintf(log_file, "\n");
    }*/
    fprintf(log_file, "\n\n");
}


void PrintIntArray(const DIGIT_t* arr, size_t arr_size, const char* arr_name) {
    assert(arr != NULL); assert(arr_name != NULL);

    fprintf(log_file, "%s:\n", arr_name);
    for (size_t i = 0; i < arr_size; i++)
        fprintf(log_file, STACK_TYPE_SPECIFIER " ", arr[i]);
    fprintf(log_file, "\n\n");
}


Execute_err_t ExecuteCommand(Process_t* process) { // TODO binsearch
    assert(process != NULL);

    int commands_count = sizeof(Commands) / sizeof(Command_t);
    bool known_command = false;

    for (int i_cmd = 0; i_cmd < commands_count; i_cmd++) {
        if (Commands[i_cmd].command_number == (*(Comm_byte_code_t*)process->ip_ptr).whole.number) {
            known_command = true;

            ONLOG(ProcessDump(process, *(Comm_byte_code_t*)process->ip_ptr, Commands[i_cmd].command_name);)

            Stack_report_t last_command_success = Commands[i_cmd].CommandAction(process);
            if (last_command_success != SUCCESS) {
                printf("ip %d the command %s failed with code %d\n\n",
                       process->ip_ptr - process->code_segment, Commands[i_cmd].command_name, last_command_success);
                return EXECUTE_EXECUTING_ERROR;
            }

            //ProcessDump(process);

            break;
        }
    }

    if (known_command == false) {
        printf("%s: Unknown command with number %d\n\n", __FILE__, (*(Comm_byte_code_t*)process->ip_ptr).whole.number);
        return EXECUTE_RECOGNITION_ERROR;
    }

    return EXECUTE_NORMAL;
}


#define CHECK_SUCCESS(stack)                                     \
    if (stack->last_function_success != SUCCESS) {               \
        PrintMalfunction(stack->last_function_success, __func__);\
        return stack->last_function_success;                     \
    }

void PrintMalfunction(Stack_report_t last_function_success, const char* function_name) {
    assert(function_name != NULL);

    switch (last_function_success) {
        case OVERFLOW:
            printf("%s: %s(): stack overflow, impossible to memorize number\n", __FILE__, function_name);
            break;
        case VACUUM:
            printf("%s: %s(): stack empty, impossible to get number\n", __FILE__, function_name);
            break;
        case FATAL_ERROR:
            printf("%s: %s(): stack fatal damaged, impossible to work with it\n", __FILE__, function_name);
        default: break;
    }
}

Correctness_t CheckRegisterNumber(Process_t* process, REGISTER_NUMBER_t register_number) {
    assert(process != NULL);

    if ((register_number < 0) || (register_number >= REGISTERS_COUNT)) {
        printf("%s: incorrect register number - %d\n", __FILE__, register_number);
        return INCORRECT;
    }
    return CORRECT;
}

Correctness_t CheckRamIndex(Process_t* process, RAM_INDEX_t ram_index) {
    assert(process != NULL);

    if ((ram_index < 0) || (ram_index >= RAM_SIZE)) {
        printf("%s: incorrect RAM index - " STACK_TYPE_SPECIFIER "\n", __FILE__, ram_index);
        return INCORRECT;
    }
    return CORRECT;
}


Stack_report_t Halt(Process_t* process) {
    assert(process != NULL);

    ProcessDestroy(process);

    exit(0);
}

Stack_report_t Out(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 1) {
        printf("%s: there must be at least one number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    printf("< %.3lf >\n", (double)a / ACCURACY);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Add(Process_t* process) { // REVIEW stack errors check
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, a + b);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Subtract(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, b - a);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Multiply(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (DIGIT_t)(((double)a / ACCURACY * (double)b / ACCURACY) * ACCURACY));
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Divide(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (double)b / (double)a * ACCURACY);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Power(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, pow(((double)b / ACCURACY), ((double)a / ACCURACY)) * ACCURACY);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Below(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (b < a) * ACCURACY);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Above(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (b > a) * ACCURACY);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t EqualBelow(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (b <= a) * ACCURACY);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t EqualAbove(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (b >= a) * ACCURACY);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Equal(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (b == a) * ACCURACY);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t And(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (b && a) * ACCURACY);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Or(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (b || a) * ACCURACY);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t No(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 1) {
        printf("%s: there must be at least one number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (!a) * ACCURACY);
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Sqrt(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 1) {
        printf("%s: there must be at least one number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    StackPush(process->numbers_stk, (DIGIT_t)(sqrt((double)a / ACCURACY) * ACCURACY));
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Push(Process_t* process) {
    assert(process != NULL);

    Comm_byte_code_t comm_byte_code = *(Comm_byte_code_t*)process->ip_ptr;
    process->ip_ptr += sizeof(Comm_byte_code_t);

    Arg_byte_code_t argument = {};
    OFFSET_t offset = 0;

    DIGIT_t number = 0;

    if (comm_byte_code.split.m_mode == 1) {
        if (comm_byte_code.split.r_mode == 1) {
            argument.register_number = *(REGISTER_NUMBER_t*)process->ip_ptr;
            process->ip_ptr += sizeof(argument.register_number);

            if (comm_byte_code.split.c_mode == 1) {
                offset = *(OFFSET_t*)process->ip_ptr;
                process->ip_ptr += sizeof(OFFSET_t);
            }

            if (CheckRegisterNumber(process, argument.register_number) != CORRECT)
                return FATAL_ERROR;
            if (CheckRamIndex(process, process->registers[argument.register_number] / ACCURACY) != CORRECT)
                return FATAL_ERROR;

            number = process->ram[(process->registers[argument.register_number] / ACCURACY) + offset];
        }
        else {
            argument.ram_index = *(RAM_INDEX_t*)process->ip_ptr;
            process->ip_ptr += sizeof(argument.ram_index);

            if (CheckRamIndex(process, argument.ram_index) != CORRECT)
                return FATAL_ERROR;

            number = process->ram[argument.ram_index];
        }
    }
    else if (comm_byte_code.split.r_mode == 1) {
        argument.register_number = *(REGISTER_NUMBER_t*)process->ip_ptr;
        process->ip_ptr += sizeof(argument.register_number);

        if (CheckRegisterNumber(process, argument.register_number) != CORRECT)
            return FATAL_ERROR;

        number = process->registers[argument.register_number];
    }
    else {
        argument.digit = *(DIGIT_t*)process->ip_ptr;
        process->ip_ptr += sizeof(argument.digit);

        number = argument.digit;
    }

    StackPush(process->numbers_stk, number);
    CHECK_SUCCESS(process->numbers_stk);

    return SUCCESS;
}

Stack_report_t Set(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 1) {
        printf("%s: there must be at least one number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    Comm_byte_code_t comm_byte_code = *(Comm_byte_code_t*)process->ip_ptr;
    process->ip_ptr += sizeof(Comm_byte_code_t);

    Arg_byte_code_t argument = {};
    OFFSET_t offset = 0;

    if (comm_byte_code.split.m_mode == 1) {
        if (comm_byte_code.split.r_mode == 1) {
            argument.register_number = *(REGISTER_NUMBER_t*)process->ip_ptr;
            process->ip_ptr += sizeof(argument.register_number);

            if (comm_byte_code.split.c_mode == 1) {
                offset = *(OFFSET_t*)process->ip_ptr;
                process->ip_ptr += sizeof(OFFSET_t);
            }

            if (CheckRegisterNumber(process, argument.register_number) != CORRECT)
                return FATAL_ERROR;
            if (CheckRamIndex(process, process->registers[argument.register_number] / ACCURACY) != CORRECT)
                return FATAL_ERROR;

            process->ram[(process->registers[argument.register_number] / ACCURACY) + offset] = a;
        }
        else {
            argument.ram_index = *(RAM_INDEX_t*)process->ip_ptr;
            process->ip_ptr += sizeof(argument.ram_index);

            if (CheckRamIndex(process, argument.ram_index) != CORRECT)
                return FATAL_ERROR;

            process->ram[argument.ram_index] = a;
        }
    }
    else {
        argument.register_number = *(REGISTER_NUMBER_t*)process->ip_ptr;
        process->ip_ptr += sizeof(argument.register_number);

        if (CheckRegisterNumber(process, argument.register_number) != CORRECT)
            return FATAL_ERROR;

        process->registers[argument.register_number] = a;
    }

    return SUCCESS;
}

Stack_report_t Jump(Process_t* process) { // STUB macros
    assert(process != NULL);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    Arg_byte_code_t argument = {};

    argument.label = *(LABEL_t*)process->ip_ptr;
    process->ip_ptr += sizeof(argument.label);

    if (argument.label < 0) {
        printf("%s: incorrect label " STACK_TYPE_SPECIFIER "\n", __FILE__, argument.label);
        return FATAL_ERROR;
    }

    process->ip_ptr = process->code_segment + argument.label;

    return SUCCESS;
}

Stack_report_t JumpAbove(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    if (a > b)
        return Jump(process);

    process->ip_ptr += sizeof(Comm_byte_code_t);
    process->ip_ptr += sizeof(LABEL_t);

    return SUCCESS;
}

Stack_report_t JumpEqualAbove(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    if (a >= b)
        return Jump(process);

    process->ip_ptr += sizeof(Comm_byte_code_t);
    process->ip_ptr += sizeof(LABEL_t);

    return SUCCESS;
}

Stack_report_t JumpBelow(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    if (a < b)
        return Jump(process);

    process->ip_ptr += sizeof(Comm_byte_code_t);
    process->ip_ptr += sizeof(LABEL_t);

    return SUCCESS;
}

Stack_report_t JumpEqualBelow(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    if (a <= b)
        return Jump(process);

    process->ip_ptr += sizeof(Comm_byte_code_t);
    process->ip_ptr += sizeof(LABEL_t);

    return SUCCESS;
}

Stack_report_t JumpEqual(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    if (a == b)
        return Jump(process);

    process->ip_ptr += sizeof(Comm_byte_code_t);
    process->ip_ptr += sizeof(LABEL_t);

    return SUCCESS;
}

Stack_report_t JumpNotEqual(Process_t* process) {
    assert(process != NULL);

    if (process->numbers_stk->size < 2) {
        printf("%s: there must be at least two number on stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    DIGIT_t b = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);
    DIGIT_t a = StackPop(process->numbers_stk);
    CHECK_SUCCESS(process->numbers_stk);

    if (a != b)
        return Jump(process);

    process->ip_ptr += sizeof(Comm_byte_code_t);
    process->ip_ptr += sizeof(LABEL_t);

    return SUCCESS;
}

Stack_report_t Call(Process_t* process) {
    assert(process != NULL);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    Arg_byte_code_t argument = {};

    argument.label = *(LABEL_t*)process->ip_ptr;
    process->ip_ptr += sizeof(argument.label);

    StackPush(process->functions_back_ip_stk, process->ip_ptr - process->code_segment);
    CHECK_SUCCESS(process->functions_back_ip_stk);

    if (argument.label < 0) {
        printf("%s: incorrect label " STACK_TYPE_SPECIFIER "\n", __FILE__, argument.label);
        return FATAL_ERROR;
    }

    process->ip_ptr = process->code_segment + argument.label;

    return SUCCESS;
}

Stack_report_t Back(Process_t* process) {
    assert(process != NULL);

    if (process->functions_back_ip_stk->size < 1) {
        printf("%s: there must be at least one number on functions back ip stack to execute the command\n", __FILE__);
        return VACUUM;
    }

    LABEL_t back_ip = StackPop(process->functions_back_ip_stk);
    CHECK_SUCCESS(process->functions_back_ip_stk);

    if (back_ip < 0) {
        printf("%s: incorrect back ip " STACK_TYPE_SPECIFIER "\n", __FILE__, back_ip);
        return FATAL_ERROR;
    }

    process->ip_ptr = process->code_segment + back_ip;

    return SUCCESS;
}

Stack_report_t Input(Process_t* process) {
    assert(process != NULL);

    double a = NAN;

    scanf("%lf", &a);

    StackPush(process->numbers_stk, (DIGIT_t)(a * ACCURACY));
    CHECK_SUCCESS(process->numbers_stk);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    return SUCCESS;
}

Stack_report_t Paint(Process_t* process) {
    assert(process != NULL);

    process->ip_ptr += sizeof(Comm_byte_code_t);

    Arg_byte_code_t argument = {};
    argument.ram_index = *(RAM_INDEX_t*)process->ip_ptr;
    process->ip_ptr += sizeof(argument.ram_index);

    if ((argument.ram_index <= 0) || (argument.ram_index > RAM_SIZE))
        argument.ram_index = RAM_SIZE;

    for (int coord_y = 0; (coord_y < SCREEN_SIZE_Y) && ((coord_y * SCREEN_SIZE_X) < argument.ram_index); coord_y++) {
        for (int coord_x = 0; (coord_x < SCREEN_SIZE_X) && ((coord_y * SCREEN_SIZE_X + coord_x) < argument.ram_index); coord_x++) {
            switch (process->ram[coord_y * SCREEN_SIZE_X + coord_x] / ACCURACY) {
                case 0: putchar('.'); break;
                //case 1: putchar('*'); break;
                default: putchar(process->ram[coord_y * SCREEN_SIZE_X + coord_x] / ACCURACY); break;
            }
            printf(" ");
        }
        printf("\n");
    }

    return SUCCESS;
}
