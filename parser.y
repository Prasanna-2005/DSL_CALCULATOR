%{
/* Bison parser for Mathematical DSL - Phase 2 & 3 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "ast.h"

/* External functions from lexer */
extern int yylex(void);
extern void yyerror(const char *s);
extern int yylineno;
extern FILE *yyin;

/* Root of the AST */
ASTNode *ast_root = NULL;
%}

/* Union for semantic values */
%union {
    double dval;
    char *sval;
    struct ASTNode *node;
}

/* Token declarations */
%token <dval> NUMBER
%token <sval> IDENTIFIER
%token PLUS MINUS MULTIPLY DIVIDE POWER
%token LPAREN RPAREN LBRACKET RBRACKET COMMA
%token ASSIGN
%token DERIV OF WRT INTEGRAL FROM TO
%token MEAN MEDIAN MODE VARIANCE VAR STDDEV STD
%token MIN MAX RANGE SUM Q1 Q2 Q3 IQR
%token SKEWNESS SKEW KURTOSIS KURT CV DATA
%token NEWLINE

/* Type declarations for non-terminals */
%type <node> statement expression term factor power primary calculus_expr stats_expr data_list expr_list
%type <sval> stats_op

/* Operator precedence and associativity */
%left PLUS MINUS
%left MULTIPLY DIVIDE
%right POWER
%nonassoc UMINUS

/* Start symbol */
%start input

%%

input:
    /* Empty input */
    | input line
    ;

line:
    NEWLINE
    | statement NEWLINE {
        ast_root = $1;
        char output_buf[512];
        /* Check if it's a calculus operation or function definition */
        if ($1->type == NODE_DERIVATIVE || $1->type == NODE_INTEGRAL || $1->type == NODE_FUNC_DEF) {
            evaluate_ast($1);  /* These ops print their own result */
            /* For these types, we'll log in their evaluation functions */
        } else {
            double result = evaluate_ast($1);
            snprintf(output_buf, sizeof(output_buf), "%.10g", result);
            printf("Result: %s\n", output_buf);
            
            /* Check if we should indent (for variables after function definition) */
            if (should_indent_output() && $1->type == NODE_ASSIGN) {
                char indented_input[514];
                snprintf(indented_input, sizeof(indented_input), "  %s", get_current_input());
                log_output(indented_input, output_buf);
            } else {
                log_output(get_current_input(), output_buf);
                /* Reset function flag for non-assignment statements */
                if ($1->type != NODE_ASSIGN) {
                    reset_function_flag();
                }
            }
        }
        free_ast($1);
        ast_root = NULL;
    }
    | statement {
        ast_root = $1;
        char output_buf[512];
        /* Check if it's a calculus operation or function definition */
        if ($1->type == NODE_DERIVATIVE || $1->type == NODE_INTEGRAL || $1->type == NODE_FUNC_DEF) {
            evaluate_ast($1);  /* These ops print their own result */
            /* For these types, we'll log in their evaluation functions */
        } else {
            double result = evaluate_ast($1);
            snprintf(output_buf, sizeof(output_buf), "%.10g", result);
            printf("Result: %s\n", output_buf);
            
            /* Check if we should indent (for variables after function definition) */
            if (should_indent_output() && $1->type == NODE_ASSIGN) {
                char indented_input[514];
                snprintf(indented_input, sizeof(indented_input), "  %s", get_current_input());
                log_output(indented_input, output_buf);
            } else {
                log_output(get_current_input(), output_buf);
                /* Reset function flag for non-assignment statements */
                if ($1->type != NODE_ASSIGN) {
                    reset_function_flag();
                }
            }
        }
        free_ast($1);
        ast_root = NULL;
    }
    | error NEWLINE {
        yyerrok;
    }
    ;

statement:
    IDENTIFIER ASSIGN expression {
        $$ = create_assign_node($1, $3);
    }
    | IDENTIFIER LPAREN IDENTIFIER RPAREN ASSIGN expression {
        $$ = create_func_def_node($1, $3, $6);
    }
    | calculus_expr {
        $$ = $1;
    }
    | stats_expr {
        $$ = $1;
    }
    | expression {
        $$ = $1;
    }
    ;

calculus_expr:
    DERIV OF expression WRT IDENTIFIER {
        $$ = create_derivative_node($3, $5);
    }
    | INTEGRAL OF expression WRT IDENTIFIER {
        $$ = create_integral_node($3, $5, NULL, NULL);
    }
    | INTEGRAL OF expression FROM IDENTIFIER ASSIGN expression TO expression {
        $$ = create_integral_node($3, $5, $7, $9);
    }
    ;

stats_expr:
    stats_op OF data_list {
        $$ = create_stats_op_node($1, NULL, $3);
    }
    | stats_op OF IDENTIFIER {
        $$ = create_stats_op_node($1, $3, NULL);
    }
    ;

stats_op:
    MEAN { $$ = strdup("mean"); }
    | MEDIAN { $$ = strdup("median"); }
    | MODE { $$ = strdup("mode"); }
    | VARIANCE { $$ = strdup("variance"); }
    | VAR { $$ = strdup("var"); }
    | STDDEV { $$ = strdup("stddev"); }
    | STD { $$ = strdup("std"); }
    | MIN { $$ = strdup("min"); }
    | MAX { $$ = strdup("max"); }
    | RANGE { $$ = strdup("range"); }
    | SUM { $$ = strdup("sum"); }
    | Q1 { $$ = strdup("q1"); }
    | Q2 { $$ = strdup("q2"); }
    | Q3 { $$ = strdup("q3"); }
    | IQR { $$ = strdup("iqr"); }
    | SKEWNESS { $$ = strdup("skewness"); }
    | SKEW { $$ = strdup("skew"); }
    | KURTOSIS { $$ = strdup("kurtosis"); }
    | KURT { $$ = strdup("kurt"); }
    | CV { $$ = strdup("cv"); }
    ;

data_list:
    LBRACKET expr_list RBRACKET {
        $$ = $2;
    }
    ;

expr_list:
    expression {
        ASTNode **elements = (ASTNode**)malloc(sizeof(ASTNode*));
        elements[0] = $1;
        $$ = create_data_list_node(elements, 1);
    }
    | expr_list COMMA expression {
        /* Extend the data list */
        ASTNode *list = $1;
        int new_count = list->data.data_list.count + 1;
        ASTNode **new_elements = (ASTNode**)realloc(list->data.data_list.elements, 
                                                      new_count * sizeof(ASTNode*));
        new_elements[new_count - 1] = $3;
        list->data.data_list.elements = new_elements;
        list->data.data_list.count = new_count;
        $$ = list;
    }
    ;

expression:
    expression PLUS term {
        $$ = create_binary_op_node(OP_ADD, $1, $3);
    }
    | expression MINUS term {
        $$ = create_binary_op_node(OP_SUBTRACT, $1, $3);
    }
    | term {
        $$ = $1;
    }
    ;

term:
    term MULTIPLY factor {
        $$ = create_binary_op_node(OP_MULTIPLY, $1, $3);
    }
    | term DIVIDE factor {
        $$ = create_binary_op_node(OP_DIVIDE, $1, $3);
    }
    | factor {
        $$ = $1;
    }
    ;

factor:
    power {
        $$ = $1;
    }
    ;

power:
    primary POWER power {
        $$ = create_binary_op_node(OP_POWER, $1, $3);
    }
    | primary {
        $$ = $1;
    }
    ;

primary:
    NUMBER {
        $$ = create_number_node($1);
    }
    | IDENTIFIER {
        $$ = create_identifier_node($1);
    }
    | IDENTIFIER LPAREN expression RPAREN {
        $$ = create_func_call_node($1, $3);
    }
    | LPAREN expression RPAREN {
        $$ = $2;
    }
    | MINUS primary %prec UMINUS {
        $$ = create_unary_op_node(OP_NEGATE, $2);
    }
    | PLUS primary %prec UMINUS {
        $$ = $2; /* Unary plus doesn't change the value */
    }
    ;

%%