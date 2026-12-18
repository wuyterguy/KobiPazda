struct Operation_t {
    Operation_number_t operation_number;
    int rank;
    const wchar_t* operation_designation;
};

Operation_t Operations[] = {
    {ADD,  ADD_RANK,  L"+"},
    {SUB,  SUB_RANK,  L"-"},
    {MUL,  MUL_RANK,  L"×"},
    {DIV,  DIV_RANK,  L"/"},
    {POW,  POW_RANK,  L"^"},
    {ASL,  ASL_RANK,  L"←"},
    {ASR,  ASR_RANK,  L"→"},
    {BEL,  BEL_RANK,  L"<"},
    {ABO,  ABO_RANK,  L">"},
    {EBE,  EBE_RANK,  L"<="},
    {EAB,  EAB_RANK,  L">="},
    {EQ,   EQ_RANK,   L"="},
    {AND,  AND_RANK,  L"∧"},
    {OR,   OR_RANK,   L"∨"},
    {DEM,  DEM_RANK,  L"<"},
    {POI,  POI_RANK,  L">"},
    {INIT, INIT_RANK, L"#"},
    {IN,   IN_RANK,   L"»"},
    {OUT,  OUT_RANK,  L"«"},
    {NO ,  NO_RANK,   L"¬"},

    {CALL, CALL_RANK, L"call"}
};

#define IF_DESIGNATION    L"|\\/"
#define WHILE_DESIGNATION L"\\/\\/ㄐ|ㄥㄠ"
#define RET_DESIGNATION   L"ㄗㄠㄒ"

Operation_t Service_operations[] = {
    {IF,    SERVICE_RANK, IF_DESIGNATION},
    {WHILE, SERVICE_RANK, WHILE_DESIGNATION},
    {RET,   SERVICE_RANK, RET_DESIGNATION},

    {ACT,  SERVICE_RANK,  L"action"},
    {PAR,  SERVICE_RANK,  L"#"},
    {ARG,  SERVICE_RANK,  L"argument"}
};
