#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "ast.h"
#include "formatter.h"
#include "stats.h"

/* Create a number node */
ASTNode* create_number_node(double value) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) {
        fprintf(stderr, "Memory allocation failed for number node\n");
        exit(1);
    }
    node->type = NODE_NUMBER;
    node->data.number = value;
    return node;
}

/* Create a binary operation node */
ASTNode* create_binary_op_node(OpType op, ASTNode *left, ASTNode *right) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) {
        fprintf(stderr, "Memory allocation failed for binary op node\n");
        exit(1);
    }
    node->type = NODE_BINARY_OP;
    node->data.binary_op.op = op;
    node->data.binary_op.left = left;
    node->data.binary_op.right = right;
    return node;
}

/* Create a unary operation node */
ASTNode* create_unary_op_node(OpType op, ASTNode *operand) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) {
        fprintf(stderr, "Memory allocation failed for unary op node\n");
        exit(1);
    }
    node->type = NODE_UNARY_OP;
    node->data.unary_op.op = op;
    node->data.unary_op.operand = operand;
    return node;
}

/* Phase 2: symbol tables and function support */
typedef struct VarEntry {
    char *name;
    double value;
    struct VarEntry *next;
} VarEntry;

typedef struct FuncEntry {
    char *name;
    char *param;
    ASTNode *body;
    struct FuncEntry *next;
} FuncEntry;

static VarEntry *vars_head = NULL;
static FuncEntry *funcs_head = NULL;

/* Execution mode flag: 0 = interactive, 1 = file mode */
static int is_file_mode = 0;

/* Track if we just defined a function (for output formatting) */
static int just_defined_function = 0;

static VarEntry* find_var(const char *name) {
    for (VarEntry *e = vars_head; e; e = e->next) {
        if (strcmp(e->name, name) == 0) return e;
    }
    return NULL;
}

static void set_var(const char *name, double value) {
    VarEntry *e = find_var(name);
    if (e) {
        e->value = value;
        return;
    }
    e = (VarEntry*)malloc(sizeof(VarEntry));
    if (!e) { fprintf(stderr, "Memory allocation failed for var entry\n"); exit(1);} 
    e->name = strdup(name);
    e->value = value;
    e->next = vars_head;
    vars_head = e;
}

static FuncEntry* find_func(const char *name) {
    for (FuncEntry *f = funcs_head; f; f = f->next) {
        if (strcmp(f->name, name) == 0) return f;
    }
    return NULL;
}

/* Clone an AST node recursively */
static ASTNode* clone_ast(ASTNode *node) {
    if (!node) return NULL;
    
    switch (node->type) {
        case NODE_NUMBER:
            return create_number_node(node->data.number);
        case NODE_IDENTIFIER:
            return create_identifier_node(strdup(node->data.identifier.name));
        case NODE_BINARY_OP:
            return create_binary_op_node(node->data.binary_op.op,
                                        clone_ast(node->data.binary_op.left),
                                        clone_ast(node->data.binary_op.right));
        case NODE_UNARY_OP:
            return create_unary_op_node(node->data.unary_op.op,
                                       clone_ast(node->data.unary_op.operand));
        case NODE_FUNC_CALL:
            return create_func_call_node(strdup(node->data.func_call.name),
                                        clone_ast(node->data.func_call.arg));
        default:
            return NULL;
    }
}

static void define_func(const char *name, const char *param, ASTNode *body) {
    FuncEntry *f = find_func(name);
    if (!f) {
        f = (FuncEntry*)malloc(sizeof(FuncEntry));
        if (!f) { fprintf(stderr, "Memory allocation failed for func entry\n"); exit(1);} 
        f->name = strdup(name);
        f->param = NULL;
        f->body = NULL;
        f->next = funcs_head;
        funcs_head = f;
    }
    if (f->param) free(f->param);
    if (f->body) { free_ast(f->body); }
    f->param = strdup(param);
    f->body = clone_ast(body); /* clone to avoid double-free */
}

ASTNode* create_identifier_node(char *name) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) { fprintf(stderr, "Memory allocation failed for identifier node\n"); exit(1);} 
    node->type = NODE_IDENTIFIER;
    node->data.identifier.name = name; /* take ownership */
    return node;
}

ASTNode* create_assign_node(char *name, ASTNode *value) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) { fprintf(stderr, "Memory allocation failed for assign node\n"); exit(1);} 
    node->type = NODE_ASSIGN;
    node->data.assign.name = name; /* take ownership */
    node->data.assign.value = value;
    return node;
}

ASTNode* create_func_call_node(char *name, ASTNode *arg) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) { fprintf(stderr, "Memory allocation failed for func call node\n"); exit(1);} 
    node->type = NODE_FUNC_CALL;
    node->data.func_call.name = name; /* take ownership */
    node->data.func_call.arg = arg;
    return node;
}

ASTNode* create_func_def_node(char *name, char *param, ASTNode *body) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) { fprintf(stderr, "Memory allocation failed for func def node\n"); exit(1);} 
    node->type = NODE_FUNC_DEF;
    node->data.func_def.name = name; /* take ownership */
    node->data.func_def.param = param; /* take ownership */
    node->data.func_def.body = body;
    return node;
}

ASTNode* create_derivative_node(ASTNode *expr, char *var) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) { fprintf(stderr, "Memory allocation failed for derivative node\n"); exit(1);}
    node->type = NODE_DERIVATIVE;
    node->data.derivative.expr = expr;
    node->data.derivative.var = var; /* take ownership */
    return node;
}

ASTNode* create_integral_node(ASTNode *expr, char *var, ASTNode *lower, ASTNode *upper) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) { fprintf(stderr, "Memory allocation failed for integral node\n"); exit(1);}
    node->type = NODE_INTEGRAL;
    node->data.integral.expr = expr;
    node->data.integral.var = var; /* take ownership */
    node->data.integral.lower = lower;
    node->data.integral.upper = upper;
    return node;
}

ASTNode* create_stats_op_node(char *operation, char *dataset_name, ASTNode *data_list) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) { fprintf(stderr, "Memory allocation failed for stats op node\n"); exit(1);}
    node->type = NODE_STATS_OP;
    node->data.stats_op.operation = operation; /* take ownership */
    node->data.stats_op.dataset_name = dataset_name; /* take ownership */
    node->data.stats_op.data_list = data_list;
    return node;
}

ASTNode* create_data_list_node(ASTNode **elements, int count) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) { fprintf(stderr, "Memory allocation failed for data list node\n"); exit(1);}
    node->type = NODE_DATA_LIST;
    node->data.data_list.elements = elements; /* take ownership */
    node->data.data_list.count = count;
    return node;
}

/* Evaluate built-in single-arg functions */
static int is_builtin_func(const char *name) {
    return strcmp(name, "sin")==0 || strcmp(name, "cos")==0 || strcmp(name, "tan")==0 ||
           strcmp(name, "log")==0 || strcmp(name, "exp")==0 || strcmp(name, "sqrt")==0;
}

static double call_builtin(const char *name, double x) {
    if (strcmp(name, "sin")==0) return sin(x);
    if (strcmp(name, "cos")==0) return cos(x);
    if (strcmp(name, "tan")==0) return tan(x);
    if (strcmp(name, "log")==0) return log(x);
    if (strcmp(name, "exp")==0) return exp(x);
    if (strcmp(name, "sqrt")==0) return sqrt(x);
    fprintf(stderr, "Error: Unknown builtin '%s'\n", name);
    return 0;
}

/* Convert AST to string for SymPy */
char* ast_to_string(ASTNode *node) {
    if (!node) return strdup("");
    
    char buffer[1024];
    switch (node->type) {
        case NODE_NUMBER:
            snprintf(buffer, sizeof(buffer), "%.15g", node->data.number);
            return strdup(buffer);
            
        case NODE_IDENTIFIER:
            return strdup(node->data.identifier.name);
            
        case NODE_BINARY_OP: {
            char *left = ast_to_string(node->data.binary_op.left);
            char *right = ast_to_string(node->data.binary_op.right);
            const char *op_str;
            switch (node->data.binary_op.op) {
                case OP_ADD: op_str = "+"; break;
                case OP_SUBTRACT: op_str = "-"; break;
                case OP_MULTIPLY: op_str = "*"; break;
                case OP_DIVIDE: op_str = "/"; break;
                case OP_POWER: op_str = "**"; break;  /* Python uses ** for power */
                default: op_str = "?"; break;
            }
            snprintf(buffer, sizeof(buffer), "(%s%s%s)", left, op_str, right);
            free(left);
            free(right);
            return strdup(buffer);
        }
        
        case NODE_UNARY_OP: {
            char *operand = ast_to_string(node->data.unary_op.operand);
            if (node->data.unary_op.op == OP_NEGATE) {
                snprintf(buffer, sizeof(buffer), "(-%s)", operand);
            } else {
                snprintf(buffer, sizeof(buffer), "%s", operand);
            }
            free(operand);
            return strdup(buffer);
        }
        
        case NODE_FUNC_CALL: {
            char *arg = ast_to_string(node->data.func_call.arg);
            snprintf(buffer, sizeof(buffer), "%s(%s)", node->data.func_call.name, arg);
            free(arg);
            return strdup(buffer);
        }
        
        default:
            return strdup("");
    }
}

/* Call Python/SymPy backend for calculus operations */
static double call_sympy_backend(const char *operation, const char *expr, const char *var, const char *lower, const char *upper) {
    char command[4096];
    char json[2048];
    
    /* Build JSON input */
    if (lower && upper) {
        snprintf(json, sizeof(json), 
                 "{\"operation\":\"%s\",\"expression\":\"%s\",\"variable\":\"%s\",\"lower\":\"%s\",\"upper\":\"%s\"}",
                 operation, expr, var, lower, upper);
    } else {
        snprintf(json, sizeof(json), 
                 "{\"operation\":\"%s\",\"expression\":\"%s\",\"variable\":\"%s\"}",
                 operation, expr, var);
    }
    
    /* Build command */
    snprintf(command, sizeof(command), "python3 sympy_backend.py '%s'", json);
    
    /* Execute Python script */
    FILE *pipe = popen(command, "r");
    if (!pipe) {
        fprintf(stderr, "Error: Failed to execute Python backend\n");
        return 0;
    }
    
    /* Read result */
    char result[1024];
    if (fgets(result, sizeof(result), pipe) != NULL) {
        /* Remove trailing newline */
        size_t len = strlen(result);
        if (len > 0 && result[len-1] == '\n') {
            result[len-1] = '\0';
        }
        
        /* Format and print the symbolic result */
        char *formatted = format_output(result);
        printf("Result: %s\n", formatted);
        free(formatted);
        
        pclose(pipe);
        
        /* Try to evaluate numerically if it's a number */
        char *endptr;
        double val = strtod(result, &endptr);
        if (*endptr == '\0') {
            return val;
        }
        return 0;
    }
    
    pclose(pipe);
    return 0;
}

/* Function to collect undefined variables from an AST */
static void collect_undefined_vars(ASTNode *node, char vars[][32], int *count, int max_vars, const char *param) {
    if (!node || *count >= max_vars) return;
    
    switch (node->type) {
        case NODE_IDENTIFIER: {
            const char *name = node->data.identifier.name;
            /* Skip if it's the function parameter, built-in constant, or already collected */
            if (strcmp(name, param) == 0 || strcmp(name, "pi") == 0 || strcmp(name, "e") == 0) {
                return;
            }
            if (!find_var(name)) {
                /* Check if already in list */
                for (int i = 0; i < *count; i++) {
                    if (strcmp(vars[i], name) == 0) return;
                }
                /* Add to list */
                strncpy(vars[*count], name, 31);
                vars[*count][31] = '\0';
                (*count)++;
            }
            break;
        }
        case NODE_BINARY_OP:
            collect_undefined_vars(node->data.binary_op.left, vars, count, max_vars, param);
            collect_undefined_vars(node->data.binary_op.right, vars, count, max_vars, param);
            break;
        case NODE_UNARY_OP:
            collect_undefined_vars(node->data.unary_op.operand, vars, count, max_vars, param);
            break;
        case NODE_FUNC_CALL:
            collect_undefined_vars(node->data.func_call.arg, vars, count, max_vars, param);
            break;
        default:
            break;
    }
}

/* Prompt user for variable values */
static void prompt_for_variables(char vars[][32], int count) {
    char input[256];
    double value;
    
    for (int i = 0; i < count; i++) {
        while (1) {
            printf("%s = ", vars[i]);
            fflush(stdout);
            
            if (!fgets(input, sizeof(input), stdin)) {
                printf("Error reading input\n");
                return;
            }
            
            /* Remove trailing newline */
            size_t len = strlen(input);
            if (len > 0 && input[len-1] == '\n') {
                input[len-1] = '\0';
            }
            
            /* Parse the value */
            if (sscanf(input, "%lf", &value) == 1) {
                set_var(vars[i], value);
                break;
            } else {
                printf("Invalid number. Please try again.\n");
            }
        }
    }
}

/* Output logging system */
static OutputLog *log_head = NULL;
static OutputLog *log_tail = NULL;

void log_output(const char *input, const char *output) {
    OutputLog *entry = (OutputLog*)malloc(sizeof(OutputLog));
    if (!entry) return;
    
    strncpy(entry->input, input, 511);
    entry->input[511] = '\0';
    strncpy(entry->output, output, 511);
    entry->output[511] = '\0';
    entry->next = NULL;
    
    if (!log_head) {
        log_head = entry;
        log_tail = entry;
    } else {
        log_tail->next = entry;
        log_tail = entry;
    }
}

void save_output_to_file(const char *filename) {
    FILE *file = fopen(filename, "w");
    if (!file) {
        fprintf(stderr, "Error: Cannot create output file '%s'\n", filename);
        return;
    }
    
    fprintf(file, "╔════════════════════════════════════════════════════════════════════════════════════════════════╗\n");
    fprintf(file, "║                                    MATHEMATICAL DSL OUTPUT LOG                                 ║\n");
    fprintf(file, "╚════════════════════════════════════════════════════════════════════════════════════════════════╝\n\n");
    fprintf(file, "%-50s | %s\n", "INPUT", "OUTPUT");
    fprintf(file, "%-50s-+-%-50s\n", "──────────────────────────────────────────────────", "──────────────────────────────────────────────────");
    
    OutputLog *current = log_head;
    while (current) {
        fprintf(file, "%-50s | %s\n", current->input, current->output);
        current = current->next;
    }
    
    fclose(file);
    printf("\n✓ Output saved to '%s'\n", filename);
}

void clear_output_log(void) {
    OutputLog *current = log_head;
    while (current) {
        OutputLog *next = current->next;
        free(current);
        current = next;
    }
    log_head = NULL;
    log_tail = NULL;
}

int has_output_log(void) {
    return log_head != NULL;
}

/* Execution mode functions */
void set_file_mode(int mode) {
    is_file_mode = mode;
}

int get_file_mode(void) {
    return is_file_mode;
}

int should_indent_output(void) {
    return just_defined_function;
}

void reset_function_flag(void) {
    just_defined_function = 0;
}

/* Runtime initialization: built-in constants */
void init_runtime(void) {
    set_var("pi", M_PI);
    set_var("e", M_E);
    init_stats_runtime();
}

/* Evaluate the AST and return the result */
double evaluate_ast(ASTNode *node) {
    if (!node) {
        fprintf(stderr, "Error: NULL AST node\n");
        return 0;
    }
    
    switch (node->type) {
        case NODE_NUMBER:
            return node->data.number;
            
        case NODE_BINARY_OP: {
            double left_val = evaluate_ast(node->data.binary_op.left);
            double right_val = evaluate_ast(node->data.binary_op.right);
            
            switch (node->data.binary_op.op) {
                case OP_ADD:
                    return left_val + right_val;
                case OP_SUBTRACT:
                    return left_val - right_val;
                case OP_MULTIPLY:
                    return left_val * right_val;
                case OP_DIVIDE:
                    if (right_val == 0) {
                        fprintf(stderr, "Error: Division by zero\n");
                        return 0;
                    }
                    return left_val / right_val;
                case OP_POWER:
                    return pow(left_val, right_val);
                default:
                    fprintf(stderr, "Error: Unknown binary operator\n");
                    return 0;
            }
        }
        
        case NODE_UNARY_OP: {
            double operand_val = evaluate_ast(node->data.unary_op.operand);
            
            switch (node->data.unary_op.op) {
                case OP_NEGATE:
                    return -operand_val;
                default:
                    fprintf(stderr, "Error: Unknown unary operator\n");
                    return 0;
            }
        }
        
        case NODE_IDENTIFIER: {
            /* Handle special commands in file mode */
            if (strcmp(node->data.identifier.name, "exit") == 0 || 
                strcmp(node->data.identifier.name, "quit") == 0) {
                printf("Text file processed successfully\n");
                exit(0);
            }
            
            VarEntry *e = find_var(node->data.identifier.name);
            if (!e) {
                fprintf(stderr, "Error: Undefined variable '%s'\n", node->data.identifier.name);
                return 0;
            }
            return e->value;
        }

        case NODE_ASSIGN: {
            double val = evaluate_ast(node->data.assign.value);
            set_var(node->data.assign.name, val);
            return val;
        }

        case NODE_FUNC_CALL: {
            double arg = evaluate_ast(node->data.func_call.arg);
            const char *fname = node->data.func_call.name;
            if (is_builtin_func(fname)) {
                return call_builtin(fname, arg);
            }
            FuncEntry *f = find_func(fname);
            if (!f) {
                fprintf(stderr, "Error: Undefined function '%s'\n", fname);
                return 0;
            }
            /* Save old variable if clashes with param */
            VarEntry *old = find_var(f->param);
            double old_val = 0;
            int had_old = 0;
            if (old) { old_val = old->value; had_old = 1; }
            set_var(f->param, arg);
            double result = evaluate_ast(f->body);
            if (had_old) set_var(f->param, old_val);
            return result;
        }

        case NODE_FUNC_DEF: {
            define_func(node->data.func_def.name, node->data.func_def.param, node->data.func_def.body);
            
            /* In file mode, just define the function without prompting */
            if (is_file_mode) {
                printf("Function '%s' defined.\n", node->data.func_def.name);
                /* Log the function definition */
                log_output(get_current_input(), "");
                just_defined_function = 1;
                return 0;
            }
            
            /* Interactive mode: prompt for variables and evaluate */
            /* Check for undefined variables in the function body */
            char undefined_vars[10][32];
            int var_count = 0;
            collect_undefined_vars(node->data.func_def.body, undefined_vars, &var_count, 10, node->data.func_def.param);
            
            /* If there are undefined variables, prompt for them first */
            if (var_count > 0) {
                printf("Function defined. Undefined variables detected:\n");
                prompt_for_variables(undefined_vars, var_count);
            } else {
                printf("Function defined.\n");
            }
            
            /* Always prompt for the parameter value to evaluate the function */
            printf("Enter value for %s to evaluate the function:\n", node->data.func_def.param);
            char input[256];
            double param_value;
            
            while (1) {
                printf("%s = ", node->data.func_def.param);
                fflush(stdout);
                
                if (!fgets(input, sizeof(input), stdin)) {
                    printf("Error reading input\n");
                    break;
                }
                
                /* Remove trailing newline */
                size_t len = strlen(input);
                if (len > 0 && input[len-1] == '\n') {
                    input[len-1] = '\0';
                }
                
                /* Parse the value */
                if (sscanf(input, "%lf", &param_value) == 1) {
                    /* Save old parameter value if it exists */
                    VarEntry *old = find_var(node->data.func_def.param);
                    double old_val = 0;
                    int had_old = 0;
                    if (old) { old_val = old->value; had_old = 1; }
                    
                    /* Set parameter and evaluate */
                    set_var(node->data.func_def.param, param_value);
                    double result = evaluate_ast(node->data.func_def.body);
                    printf("Result: %.10g\n", result);
                    
                    /* Log the output */
                    char output_buf[512];
                    snprintf(output_buf, sizeof(output_buf), "%.10g", result);
                    log_output(get_current_input(), output_buf);
                    
                    /* Restore old parameter value */
                    if (had_old) set_var(node->data.func_def.param, old_val);
                    
                    return result;
                } else {
                    printf("Invalid number. Please try again.\n");
                }
            }
            
            /* Body was cloned, so we can safely free the original */
            return 0;
        }
        
        case NODE_DERIVATIVE: {
            char *expr_str = ast_to_string(node->data.derivative.expr);
            double result = call_sympy_backend("derivative", expr_str, node->data.derivative.var, NULL, NULL);
            free(expr_str);
            return result;
        }
        
        case NODE_INTEGRAL: {
            char *expr_str = ast_to_string(node->data.integral.expr);
            char *lower_str = NULL;
            char *upper_str = NULL;
            
            if (node->data.integral.lower && node->data.integral.upper) {
                lower_str = ast_to_string(node->data.integral.lower);
                upper_str = ast_to_string(node->data.integral.upper);
            }
            
            double result = call_sympy_backend("integral", expr_str, node->data.integral.var, lower_str, upper_str);
            
            free(expr_str);
            if (lower_str) free(lower_str);
            if (upper_str) free(upper_str);
            
            return result;
        }
        
        case NODE_STATS_OP: {
            const char *op = node->data.stats_op.operation;
            Dataset *ds = NULL;
            
            /* Check if we have inline data or named dataset */
            if (node->data.stats_op.data_list) {
                /* Create dataset from inline data */
                ds = create_dataset();
                ASTNode *list = node->data.stats_op.data_list;
                if (list->type == NODE_DATA_LIST) {
                    for (int i = 0; i < list->data.data_list.count; i++) {
                        double val = evaluate_ast(list->data.data_list.elements[i]);
                        add_data_point(ds, val);
                    }
                }
            } else if (node->data.stats_op.dataset_name) {
                /* Get named dataset */
                ds = get_current_dataset(node->data.stats_op.dataset_name);
                if (!ds) {
                    fprintf(stderr, "Error: Dataset '%s' not found\n", node->data.stats_op.dataset_name);
                    return 0;
                }
            }
            
            if (!ds) {
                fprintf(stderr, "Error: No dataset provided\n");
                return 0;
            }
            
            double result = 0;
            
            /* Execute the statistics operation */
            if (strcmp(op, "mean") == 0) {
                result = calculate_mean(ds);
            } else if (strcmp(op, "median") == 0) {
                result = calculate_median(ds);
            } else if (strcmp(op, "mode") == 0) {
                result = calculate_mode(ds);
            } else if (strcmp(op, "variance") == 0 || strcmp(op, "var") == 0) {
                result = calculate_variance(ds);
            } else if (strcmp(op, "stddev") == 0 || strcmp(op, "std") == 0) {
                result = calculate_stddev(ds);
            } else if (strcmp(op, "min") == 0) {
                result = calculate_min(ds);
            } else if (strcmp(op, "max") == 0) {
                result = calculate_max(ds);
            } else if (strcmp(op, "range") == 0) {
                result = calculate_range(ds);
            } else if (strcmp(op, "sum") == 0) {
                result = calculate_sum(ds);
            } else if (strcmp(op, "q1") == 0) {
                result = calculate_quartile(ds, 1);
            } else if (strcmp(op, "q2") == 0) {
                result = calculate_quartile(ds, 2);
            } else if (strcmp(op, "q3") == 0) {
                result = calculate_quartile(ds, 3);
            } else if (strcmp(op, "iqr") == 0) {
                result = calculate_iqr(ds);
            } else if (strcmp(op, "skewness") == 0 || strcmp(op, "skew") == 0) {
                result = calculate_skewness(ds);
            } else if (strcmp(op, "kurtosis") == 0 || strcmp(op, "kurt") == 0) {
                result = calculate_kurtosis(ds);
            } else if (strcmp(op, "cv") == 0) {
                result = calculate_coefficient_of_variation(ds);
            } else {
                fprintf(stderr, "Error: Unknown statistics operation '%s'\n", op);
                if (node->data.stats_op.data_list) free_dataset(ds);
                return 0;
            }
            
            /* Free temporary dataset if it was created from inline data */
            if (node->data.stats_op.data_list) {
                free_dataset(ds);
            }
            
            return result;
        }
        
        default:
            fprintf(stderr, "Error: Unknown node type\n");
            return 0;
    }
}

/* Free the memory used by the AST */
void free_ast(ASTNode *node) {
    if (!node) return;
    
    switch (node->type) {
        case NODE_NUMBER:
            /* Nothing additional to free */
            break;
        
        case NODE_BINARY_OP:
            free_ast(node->data.binary_op.left);
            free_ast(node->data.binary_op.right);
            break;
        
        case NODE_UNARY_OP:
            free_ast(node->data.unary_op.operand);
            break;

        case NODE_IDENTIFIER:
            if (node->data.identifier.name) free(node->data.identifier.name);
            break;
        case NODE_ASSIGN:
            if (node->data.assign.name) free(node->data.assign.name);
            free_ast(node->data.assign.value);
            break;
        case NODE_FUNC_CALL:
            if (node->data.func_call.name) free(node->data.func_call.name);
            free_ast(node->data.func_call.arg);
            break;
        case NODE_FUNC_DEF:
            if (node->data.func_def.name) free(node->data.func_def.name);
            if (node->data.func_def.param) free(node->data.func_def.param);
            if (node->data.func_def.body) free_ast(node->data.func_def.body);
            break;
        case NODE_DERIVATIVE:
            free_ast(node->data.derivative.expr);
            if (node->data.derivative.var) free(node->data.derivative.var);
            break;
        case NODE_INTEGRAL:
            free_ast(node->data.integral.expr);
            if (node->data.integral.var) free(node->data.integral.var);
            if (node->data.integral.lower) free_ast(node->data.integral.lower);
            if (node->data.integral.upper) free_ast(node->data.integral.upper);
            break;
        case NODE_STATS_OP:
            if (node->data.stats_op.operation) free(node->data.stats_op.operation);
            if (node->data.stats_op.dataset_name) free(node->data.stats_op.dataset_name);
            if (node->data.stats_op.data_list) free_ast(node->data.stats_op.data_list);
            break;
        case NODE_DATA_LIST:
            if (node->data.data_list.elements) {
                for (int i = 0; i < node->data.data_list.count; i++) {
                    free_ast(node->data.data_list.elements[i]);
                }
                free(node->data.data_list.elements);
            }
            break;
    }
    
    free(node);
}

/* Print the AST for debugging purposes */
void print_ast(ASTNode *node, int indent) {
    if (!node) return;
    
    /* Print indentation */
    for (int i = 0; i < indent; i++) {
        printf("  ");
    }
    
    switch (node->type) {
        case NODE_NUMBER:
            printf("Number: %.10g\n", node->data.number);
            break;
        
        case NODE_BINARY_OP:
            printf("Binary Op: ");
            switch (node->data.binary_op.op) {
                case OP_ADD: printf("ADD\n"); break;
                case OP_SUBTRACT: printf("SUBTRACT\n"); break;
                case OP_MULTIPLY: printf("MULTIPLY\n"); break;
                case OP_DIVIDE: printf("DIVIDE\n"); break;
                case OP_POWER: printf("POWER\n"); break;
                default: printf("UNKNOWN\n");
            }
            print_ast(node->data.binary_op.left, indent + 1);
            print_ast(node->data.binary_op.right, indent + 1);
            break;
        
        case NODE_UNARY_OP:
            printf("Unary Op: ");
            switch (node->data.unary_op.op) {
                case OP_NEGATE: printf("NEGATE\n"); break;
                default: printf("UNKNOWN\n");
            }
            print_ast(node->data.unary_op.operand, indent + 1);
            break;

        case NODE_IDENTIFIER:
            printf("Identifier: %s\n", node->data.identifier.name);
            break;
        case NODE_ASSIGN:
            printf("Assign: %s =\n", node->data.assign.name);
            print_ast(node->data.assign.value, indent + 1);
            break;
        case NODE_FUNC_CALL:
            printf("FuncCall: %s()\n", node->data.func_call.name);
            print_ast(node->data.func_call.arg, indent + 1);
            break;
        case NODE_FUNC_DEF:
            printf("FuncDef: %s(%s) =\n", node->data.func_def.name, node->data.func_def.param);
            print_ast(node->data.func_def.body, indent + 1);
            break;
        case NODE_DERIVATIVE:
            printf("Derivative: d/d%s\n", node->data.derivative.var);
            print_ast(node->data.derivative.expr, indent + 1);
            break;
        case NODE_INTEGRAL:
            if (node->data.integral.lower && node->data.integral.upper) {
                printf("Definite Integral: wrt %s\n", node->data.integral.var);
                for (int i = 0; i < indent + 1; i++) printf("  ");
                printf("Lower bound:\n");
                print_ast(node->data.integral.lower, indent + 2);
                for (int i = 0; i < indent + 1; i++) printf("  ");
                printf("Upper bound:\n");
                print_ast(node->data.integral.upper, indent + 2);
                for (int i = 0; i < indent + 1; i++) printf("  ");
                printf("Expression:\n");
                print_ast(node->data.integral.expr, indent + 2);
            } else {
                printf("Indefinite Integral: wrt %s\n", node->data.integral.var);
                print_ast(node->data.integral.expr, indent + 1);
            }
            break;
    }
}
