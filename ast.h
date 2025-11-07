#ifndef AST_H
#define AST_H

/* AST node types */
typedef enum {
    NODE_NUMBER,
    NODE_BINARY_OP,
    NODE_UNARY_OP,
    NODE_IDENTIFIER,
    NODE_ASSIGN,
    NODE_FUNC_CALL,
    NODE_FUNC_DEF,
    NODE_DERIVATIVE,
    NODE_INTEGRAL,
    NODE_STATS_OP,
    NODE_DATA_LIST
} NodeType;

/* Operation types */
typedef enum {
    OP_ADD,
    OP_SUBTRACT,
    OP_MULTIPLY,
    OP_DIVIDE,
    OP_POWER,
    OP_NEGATE
} OpType;

/* AST node structure */
typedef struct ASTNode {
    NodeType type;
    
    union {
        /* For NUMBER nodes */
        double number;
        
        /* For BINARY_OP nodes */
        struct {
            OpType op;
            struct ASTNode *left;
            struct ASTNode *right;
        } binary_op;
        
        /* For UNARY_OP nodes */
        struct {
            OpType op;
            struct ASTNode *operand;
        } unary_op;

        /* For IDENTIFIER nodes */
        struct {
            char *name;
        } identifier;

        /* For ASSIGN nodes: name = value */
        struct {
            char *name;
            struct ASTNode *value;
        } assign;

        /* For function call nodes: name(arg) */
        struct {
            char *name;
            struct ASTNode *arg;
        } func_call;

        /* For function definition nodes: name(param) = body */
        struct {
            char *name;
            char *param;
            struct ASTNode *body;
        } func_def;
        
        /* For derivative nodes: deriv of expr wrt var */
        struct {
            struct ASTNode *expr;
            char *var;
        } derivative;
        
        /* For integral nodes */
        struct {
            struct ASTNode *expr;
            char *var;
            struct ASTNode *lower;  /* NULL for indefinite */
            struct ASTNode *upper;  /* NULL for indefinite */
        } integral;
        
        /* For statistics operations */
        struct {
            char *operation;  /* mean, median, stddev, etc. */
            char *dataset_name;  /* name of dataset */
            struct ASTNode *data_list;  /* for inline data */
        } stats_op;
        
        /* For data list nodes */
        struct {
            struct ASTNode **elements;
            int count;
        } data_list;
    } data;
} ASTNode;

/* Output logging structure */
typedef struct OutputLog {
    char input[512];
    char output[512];
    struct OutputLog *next;
} OutputLog;

/* Function prototypes */
ASTNode* create_number_node(double value);
ASTNode* create_binary_op_node(OpType op, ASTNode *left, ASTNode *right);
ASTNode* create_unary_op_node(OpType op, ASTNode *operand);
ASTNode* create_identifier_node(char *name);
ASTNode* create_assign_node(char *name, ASTNode *value);
ASTNode* create_func_call_node(char *name, ASTNode *arg);
ASTNode* create_func_def_node(char *name, char *param, ASTNode *body);
ASTNode* create_derivative_node(ASTNode *expr, char *var);
ASTNode* create_integral_node(ASTNode *expr, char *var, ASTNode *lower, ASTNode *upper);
ASTNode* create_stats_op_node(char *operation, char *dataset_name, ASTNode *data_list);
ASTNode* create_data_list_node(ASTNode **elements, int count);
char* ast_to_string(ASTNode *node);
double evaluate_ast(ASTNode *node);
void free_ast(ASTNode *node);
void print_ast(ASTNode *node, int indent);
void init_runtime(void);

/* Output logging functions */
void log_output(const char *input, const char *output);
void save_output_to_file(const char *filename);
void clear_output_log(void);
int has_output_log(void);
const char* get_current_input(void);

/* Execution mode functions */
void set_file_mode(int mode);
int get_file_mode(void);
int should_indent_output(void);
void reset_function_flag(void);

#endif /* AST_H */