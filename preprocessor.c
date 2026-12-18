/*
-|a - ⟦⟨b - 2⟩⟧ + ⟦7⟧|-

-|[4][⟨3 - y⟩]|-      to      a - 4 + ⟨3 - y⟩
-||-                 to      a - ⟨b - 2⟩ + 7
*/


typedef enum {PPC_NORMAL = 0, PPC_SEQUENCE_ERROR = 1, PPC_ARGS_COUNT_ERROR = 2,
              PPC_OPEN_ERROR = 3}                Ppc_err_t;
typedef enum {OPEN = 1, CLOSE = 2, CP_ERROR = 3} Completeness_t;

struct Ppc_ctx_t {
    wchar_t*  code;
    wchar_t*  in_code_ptr;
    wchar_t*  rewrite_ptr;
    wchar_t*  copy_pasta;
    int       line;
    Ppc_err_t error;
};

#define PPC_RESULT_FILE_NAME "preprocessor_result.txt"
#define MAX_COPY_PASTA_SIZE 1000

#undef CUR_SYM
#undef INC_SYM

#define ASSERT_PPC_CTX assert(ppc_ctx != NULL); assert(ppc_ctx->code != NULL); assert(ppc_ctx->in_code_ptr != NULL); assert(ppc_ctx->copy_pasta != NULL);
#define CUR_SYM (*ppc_ctx->in_code_ptr)
#define NEXT_SYM (*(ppc_ctx->in_code_ptr + 1))
#define SUBS_SYM (*(ppc_ctx->in_code_ptr + 2))
#define TRD_SYM  (*(ppc_ctx->in_code_ptr + 3))
#define INC_SYM (*ppc_ctx->in_code_ptr++)
#define REWRITE (*ppc_ctx->rewrite_ptr++)

#define IS_OPEN_COPY   ((CUR_SYM == L'-') && (NEXT_SYM == L'|'))
#define IS_CLOSE_COPY  ((CUR_SYM == L'|') && (NEXT_SYM == L'-'))
#define IS_ANOTHER_ARG ((CUR_SYM == L']') && (NEXT_SYM == L'['))
#define IS_CLOSE_PASTE ((CUR_SYM == L']') && (NEXT_SYM == L'|') && (SUBS_SYM == L'-'))

#define PreprocessorError(message) fwprintf(stderr, L"preprocessor: %ls\n", message);\
                                   PrintLocation(ppc_ctx->code, ppc_ctx->in_code_ptr, ppc_ctx->line);

Ppc_err_t Preprocessor(wchar_t* code);

void DelComments(Ppc_ctx_t* ppc_ctx);
void SkipComment(Ppc_ctx_t* ppc_ctx);

void CopyPaste(Ppc_ctx_t* ppc_ctx);
void DoCopy(Ppc_ctx_t* ppc_ctx);
void DoPaste(Ppc_ctx_t* ppc_ctx);
Completeness_t SubstituteParameter(Ppc_ctx_t* ppc_ctx, wchar_t** p_in_copy_pasta_ptr);
void DoFastPaste(Ppc_ctx_t* ppc_ctx);


Ppc_err_t Preprocessor(wchar_t* code) {
    assert(code != NULL);

    wchar_t copy_pasta[MAX_COPY_PASTA_SIZE] = {};
    copy_pasta[0] = L'\0';

    Ppc_ctx_t ppc_ctx = {code, code, code, copy_pasta, 1, PPC_NORMAL};

    DelComments(&ppc_ctx);
    if (ppc_ctx.error != PPC_NORMAL)
        return ppc_ctx.error;

    ppc_ctx = {code, code, code, copy_pasta, 1, PPC_NORMAL};

    CopyPaste(&ppc_ctx);
    if (ppc_ctx.error != PPC_NORMAL)
        return ppc_ctx.error;

    FILE* result_file = fopen(PPC_RESULT_FILE_NAME, "wb");
    if (result_file == NULL) {
        fwprintf(stderr, L"failed to open with \"w\" permission - %s", PPC_RESULT_FILE_NAME);
        return PPC_OPEN_ERROR;
    }

    fwprintf(result_file, L"%ls", code);

    fclose(result_file);
    return PPC_NORMAL;
}


void DelComments(Ppc_ctx_t* ppc_ctx) {
    ASSERT_PPC_CTX;

    while (CUR_SYM != L'\0') {
        if ((CUR_SYM == L'/') && (NEXT_SYM == L'/'))
            SkipComment(ppc_ctx);
        else
            REWRITE = INC_SYM;
    }

    REWRITE = L'\0';
}

void SkipComment(Ppc_ctx_t* ppc_ctx) {
    ASSERT_PPC_CTX;

    for (; (CUR_SYM != L'\n') && (CUR_SYM != L'\0'); INC_SYM);
}


void CopyPaste(Ppc_ctx_t* ppc_ctx) {
    ASSERT_PPC_CTX;

    ASSERT_PPC_CTX;

    while (CUR_SYM != L'\0') {
        if (CUR_SYM == L'\n')
            ppc_ctx->line++;

        if (IS_OPEN_COPY)
            if (SUBS_SYM == L'[') {
                ppc_ctx->in_code_ptr += 3;

                DoPaste(ppc_ctx);
            }
            else if ((SUBS_SYM == L'|') && (TRD_SYM == L'-')) {
                ppc_ctx->in_code_ptr += 4;

                DoFastPaste(ppc_ctx);
            } else {
                ppc_ctx->in_code_ptr += 2;

                DoCopy(ppc_ctx);
            }
        else
            REWRITE = INC_SYM;
    }

    REWRITE = L'\0';
}

void DoCopy(Ppc_ctx_t* ppc_ctx) {
    ASSERT_PPC_CTX;

    wchar_t* in_copy_pasta_ptr = ppc_ctx->copy_pasta;

    for (; !IS_CLOSE_COPY; INC_SYM) {
        if (CUR_SYM == L'\n')
            ppc_ctx->line++;

        *in_copy_pasta_ptr++ = CUR_SYM;

        if (CUR_SYM == L'\0') {
            PreprocessorError(L"open -| and not close");
            ppc_ctx->error = PPC_SEQUENCE_ERROR;
            return;
        }
        else if ((CUR_SYM != L'⟦') && (CUR_SYM != L'⟧'))
            REWRITE = CUR_SYM;
    }

    *in_copy_pasta_ptr = L'\0';

    ppc_ctx->in_code_ptr += 2;
}

void DoPaste(Ppc_ctx_t* ppc_ctx) {
    ASSERT_PPC_CTX;

    Completeness_t completeness = OPEN;

    for (wchar_t* in_copy_pasta_ptr = ppc_ctx->copy_pasta; *in_copy_pasta_ptr != '\0';
         *in_copy_pasta_ptr++) {
        if (*in_copy_pasta_ptr == L'⟦') {
            if (completeness == CLOSE) {
                PreprocessorError(L"to few arguments for -|[]|-");
                ppc_ctx->error = PPC_ARGS_COUNT_ERROR;
                return;
            }

            in_copy_pasta_ptr++;
            completeness = SubstituteParameter(ppc_ctx, &in_copy_pasta_ptr);
        }
        else if (*in_copy_pasta_ptr == L'⟧') {
            PreprocessorError(L"close ⟧ without open ⟦");
            ppc_ctx->error = PPC_SEQUENCE_ERROR;
            return;
        }
        else
            REWRITE = *in_copy_pasta_ptr;
    }

    if (completeness == CP_ERROR)
        return;
    else if (completeness != CLOSE) {
        PreprocessorError(L"to many arguments for -|[]|-");
        ppc_ctx->error = PPC_ARGS_COUNT_ERROR;
        return;
    }
}

Completeness_t SubstituteParameter(Ppc_ctx_t* ppc_ctx, wchar_t** p_in_copy_pasta_ptr) {
    ASSERT_PPC_CTX; assert(p_in_copy_pasta_ptr != NULL); assert(*p_in_copy_pasta_ptr != NULL);

    for (; *(*p_in_copy_pasta_ptr) != L'⟧'; (*p_in_copy_pasta_ptr)++) {
        if (*(*p_in_copy_pasta_ptr) == L'⟦') {
            PreprocessorError(L"open ⟦ before past was closed");
            ppc_ctx->error = PPC_SEQUENCE_ERROR;
            return CP_ERROR;
        }
    }

    for (; !IS_ANOTHER_ARG; INC_SYM) {
        if (CUR_SYM == L'\n')
            ppc_ctx->line++;

        if (IS_CLOSE_PASTE) {
            ppc_ctx->in_code_ptr += 3;

            return CLOSE;
        }
        else if (CUR_SYM == L'\0') {
            PreprocessorError(L"open -|[ and not close");
            ppc_ctx->error = PPC_SEQUENCE_ERROR;
            return CP_ERROR;
        }
        else
            REWRITE = CUR_SYM;
    }
    ppc_ctx->in_code_ptr += 2;

    return OPEN;
}

void DoFastPaste(Ppc_ctx_t* ppc_ctx) {
    ASSERT_PPC_CTX;

    for (wchar_t* in_copy_pasta_ptr = ppc_ctx->copy_pasta; *in_copy_pasta_ptr != L'\0';
         *in_copy_pasta_ptr++) {
        if ((*in_copy_pasta_ptr != L'⟦') && (*in_copy_pasta_ptr != L'⟧'))
            REWRITE = *in_copy_pasta_ptr;
    }
}
