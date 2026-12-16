enum {AND_RANK = 11, OR_RANK = 11,
      EBE_RANK = 10, EAB_RANK = 10, EQ_RANK = 10,
      BEL_RANK = 9, ABO_RANK = 9, ASL_RANK = 8, ASR_RANK = 8,
      ADD_RANK = 7, SUB_RANK = 7, MUL_RANK = 6, DIV_RANK = 6,
      POW_RANK = 5, DEM_RANK = 4, OUT_RANK = 4, POI_RANK = 3, IN_RANK = 2, INIT_RANK = 1,
      CALL_RANK = 0};
#define SERVICE_RANK -1
#define INCORRECT_RANK -2
/*<x >x #x
  ^
  * /
  + -
  -> <-
  < >
  ㄇ ㄩ
  |\/ |x < y| []
  \/\/ㄐ|ㄥㄠ |x < y| []*/

#define DCL_TREE parse_tree // must be named as one in Diff()
#define IN_CODE_PTR in_code_ptr
#define LINE line
#define NODE node // must be named as one in Diff()  // STUB

#define _NUM(value)\
    TreeAllocNode(DCL_TREE, {NUM, {.number = value}, 0, IN_CODE_PTR, LINE, NULL, NULL, NULL})
#define _NAME(value)\
    TreeAllocNode(DCL_TREE, {NAME, {.name = value}, 0, IN_CODE_PTR, LINE, NULL, NULL, NULL})
#define _SYN(value)\
    TreeAllocNode(DCL_TREE, {SYN, {.syn_unit = value}, -1, IN_CODE_PTR, LINE, NULL, NULL, NULL})
#define _OP(value)\
    TreeAllocNode(DCL_TREE, {OP, {.operation = value}, GetRank(value), IN_CODE_PTR, LINE, NULL, NULL, NULL})

#define _ACT(left_branch, right_branch)\
    DCLNode(DCL_TREE, OP, {.operation = ACT}, -1, IN_CODE_PTR, LINE, left_branch, right_branch)
#define _PAR(left_branch, right_branch)\
    DCLNode(DCL_TREE, OP, {.operation = PAR}, -1, IN_CODE_PTR, LINE, left_branch, right_branch)
#define _CALL(left_branch, right_branch)\
    DCLNode(DCL_TREE, OP, {.operation = CALL}, -1, IN_CODE_PTR, LINE, left_branch, right_branch)
#define _ARG(left_branch, right_branch)\
    DCLNode(DCL_TREE, OP, {.operation = ARG}, -1, IN_CODE_PTR, LINE, left_branch, right_branch)
#define _DEF(value, left_branch, right_branch)\
    DCLNode(DCL_TREE, DEF, {.define = value}, -1, IN_CODE_PTR, LINE, left_branch, right_branch)

#define _CL\
    Copy(DCL_TREE, NODE->left_branch)
#define _CR\
    Copy(DCL_TREE, NODE->right_branch)

Tree_node_t* DCLNode(Tree_t* new_tree, Node_kind_t node_kind, Tree_type_t value, int operation_rank,
                     wchar_t* in_code_ptr, int line, Tree_node_t* left_branch, Tree_node_t* right_branch);

Tree_node_t* Tie(Tree_node_t* parent_node, Tree_node_t* left_branch, Tree_node_t* right_branch);


Tree_node_t* DCLNode(Tree_t* new_tree, Node_kind_t node_kind, Tree_type_t value, int operation_rank,
                     wchar_t* in_code_ptr, int line, Tree_node_t* left_branch, Tree_node_t* right_branch) {
    assert (new_tree != NULL);

    Tree_node_t* new_node = TreeAllocNode(new_tree, {node_kind, value, operation_rank,
                                          in_code_ptr, line, NULL, left_branch, right_branch});
    if (new_node == NULL)
        return NULL;

    if (new_node->left_branch != NULL)
        new_node->left_branch->parent = new_node;

    if (new_node->right_branch != NULL)
        new_node->right_branch->parent = new_node;

    new_tree->root = new_node;

    return new_node;
}

Tree_node_t* Tie(Tree_node_t* parent_node, Tree_node_t* left_branch, Tree_node_t* right_branch) {
    assert(parent_node != NULL);

    parent_node->left_branch = left_branch;
    parent_node->right_branch = right_branch;

    if (parent_node->left_branch != NULL)
        parent_node->left_branch->parent = parent_node;

    if (parent_node->right_branch != NULL)
        parent_node->right_branch->parent = parent_node;

    return parent_node;
}
