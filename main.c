#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include "ast.h"
#include "formatter.h"

/* External Bison functions */
extern int yyparse(void);
extern FILE *yyin;
extern void yyrestart(FILE *input_file);

/* Menu system types */
typedef enum {
    CHOICE_FILE_MODE = 1,
    CHOICE_TERMINAL_MODE = 2,
    CHOICE_INVALID = -1
} MenuChoice;

/* Function prototypes */
void print_welcome(void);
void print_help(void);
void handle_sigint(int sig);
void execute_script_file(const char *filename);
void execute_interactive_mode(void);
void prompt_save_output(void);
const char* get_current_input(void);

/* Global variable to track current input */
static char current_input[512] = "";

const char* get_current_input(void) {
    return current_input;
}

/* Menu system functions */
void display_menu(void);
MenuChoice get_user_choice(void);
char* get_filename(void);
void execute_menu_system(void);

int main(int argc, char *argv[]) {
    signal(SIGINT, handle_sigint);
    
    init_runtime();
    init_formatter();
    
    execute_menu_system();
    
    return 0;
}

void execute_script_file(const char *filename) {
    FILE *input_file = fopen(filename, "r");
    if (!input_file) {
        printf("❌ Error: Cannot open file '%s'\n", filename);
        printf("   Please check that the file exists and you have permission to read it.\n\n");
        return;
    }
    
    /* Set file mode flag */
    set_file_mode(1);
    
    printf("========================================\n");
    printf("  Executing script: %s\n", filename);
    printf("========================================\n\n");
    
    char line[1024];
    while (fgets(line, sizeof(line), input_file)) {
        /* Remove trailing newline */
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n') {
            line[len-1] = '\0';
            len--;
        }
        
        /* Skip empty lines */
        if (len == 0) {
            continue;
        }
        
        /* Store current input for logging */
        strncpy(current_input, line, 511);
        current_input[511] = '\0';
        
        /* Parse the line */
        yyin = fmemopen(line, strlen(line), "r");
        if (yyin) {
            yyrestart(yyin);
            yyparse();
            fclose(yyin);
        }
    }
    
    fclose(input_file);
    
    /* Reset to interactive mode */
    set_file_mode(0);
    
    printf("\n========================================\n");
    printf("  Text file processed successfully\n");
    printf("========================================\n");
}

void execute_interactive_mode(void) {
    /* Set interactive mode flag */
    set_file_mode(0);
    
    printf("Enter mathematical expressions (type 'help' for commands, 'quit' to exit):\n");
    printf("\n");
    
    char line[1024];
    int line_num = 1;
    
    while (1) {
        printf("calc> ");
        fflush(stdout);
        
        if (!fgets(line, sizeof(line), stdin)) {
            /* EOF or error */
            printf("\n");
            break;
        }
        
        /* Remove trailing newline */
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n') {
            line[len-1] = '\0';
            len--;
        }
        
        /* Skip empty lines */
        if (len == 0) {
            continue;
        }
        
        /* Check for special commands */
        if (strcmp(line, "quit") == 0 || strcmp(line, "exit") == 0) {
            printf("Goodbye!\n");
            break;
        } else if (strcmp(line, "help") == 0 || strcmp(line, "?") == 0) {
            print_help();
            continue;
        } else if (strcmp(line, "clear") == 0 || strcmp(line, "cls") == 0) {
            #ifdef _WIN32
                system("cls");
            #else
                system("clear");
            #endif
            print_welcome();
            continue;
        }
        
        /* Store current input for logging */
        strncpy(current_input, line, 511);
        current_input[511] = '\0';
        
        /* Parse the expression */
        yyin = fmemopen(line, strlen(line), "r");
        if (yyin) {
            yyrestart(yyin);
            yyparse();
            fclose(yyin);
        } else {
            fprintf(stderr, "Error: Failed to process input\n");
        }
        
        printf("\n");
        line_num++;
    }
}

void print_welcome(void) {
    printf("╔════════════════════════════════════════╗\n");
    printf("║  Mathematical DSL Calculator v3.0      ║\n");
    printf("╚════════════════════════════════════════╝\n\n");
}

void print_help(void) {
    printf("\n");
    printf("╭─────────────────────────────────────────╮\n");
    printf("│         AVAILABLE OPERATIONS            │\n");
    printf("╰─────────────────────────────────────────╯\n");
    printf("\n");
    printf("  Basic Arithmetic:\n");
    printf("    +, -, *, /, ^      Standard operations\n");
    printf("    ()                 Parentheses for grouping\n");
    printf("\n");
    printf("  Variables:\n");
    printf("    x = 10             Variable assignment\n");
    printf("    pi, e              Mathematical constants\n");
    printf("\n");
    printf("  Functions:\n");
    printf("    sin(x), cos(x), tan(x)\n");
    printf("    log(x), exp(x), sqrt(x)\n");
    printf("    f(x) = x^2 + 1     Define custom functions\n");
    printf("\n");
    printf("  Calculus:\n");
    printf("    deriv of x^3 wrt x\n");
    printf("    integral of 2*x wrt x\n");
    printf("    integral of x from x=0 to 5\n");
    printf("\n");
    printf("  Statistics:\n");
    printf("    mean of [1,2,3,4,5]      → Average\n");
    printf("    median of [1,2,3,4,5]    → Middle value\n");
    printf("    stddev of [1,2,3,4,5]    → Standard deviation\n");
    printf("    variance of [1,2,3,4,5]  → Variance\n");
    printf("    min/max of [1,2,3,4,5]   → Min/Max value\n");
    printf("    sum of [1,2,3,4,5]       → Sum of values\n");
    printf("    q1/q2/q3 of [...]        → Quartiles\n");
    printf("    iqr of [...]             → Interquartile range\n");
    printf("    skewness of [...]        → Skewness\n");
    printf("    kurtosis of [...]        → Kurtosis\n");
    printf("    cv of [...]              → Coefficient of variation\n");
    printf("\n");
    printf("╭─────────────────────────────────────────╮\n");
    printf("│             EXAMPLES                    │\n");
    printf("╰─────────────────────────────────────────╯\n");
    printf("\n");
    printf("  2^3                    → 8\n");
    printf("  x = 5                  → 5\n");
    printf("  f(x) = x^2             → (function defined)\n");
    printf("  f(3)                   → 9\n");
    printf("  deriv of x^3 wrt x     → 3x²\n");
    printf("  integral of x^2 wrt x  → x³/3\n");
    printf("  mean of [10,20,30]     → 20\n");
    printf("  stddev of [1,2,3,4,5]  → 1.58...\n");
    printf("\n");
    printf("╭─────────────────────────────────────────╮\n");
    printf("│            COMMANDS                     │\n");
    printf("╰─────────────────────────────────────────╯\n");
    printf("\n");
    printf("  help, ?    Show this help message\n");
    printf("  clear      Clear the screen\n");
    printf("  quit       Exit the calculator\n");
    printf("\n");
}

void handle_sigint(int sig) {
    (void)sig;  /* Suppress unused parameter warning */
    printf("\n\nInterrupted. Type 'quit' to exit.\n");
    printf("calc> ");
    fflush(stdout);
}

/* Menu System Implementation */

void display_menu(void) {
    printf("╔════════════════════════════════════════╗\n");
    printf("║  Mathematical DSL Calculator v3.0      ║\n");
    printf("║  Enhanced User Interface               ║\n");
    printf("╚════════════════════════════════════════╝\n\n");
    
    printf("Please choose an option:\n");
    printf("1. Open file\n");
    printf("2. Type in terminal\n\n");
}

MenuChoice get_user_choice(void) {
    char input[256];
    int choice;
    
    while (1) {
        printf("Enter your choice (1 or 2): ");
        fflush(stdout);
        
        if (!fgets(input, sizeof(input), stdin)) {
            /* EOF or error */
            return CHOICE_INVALID;
        }
        
        /* Remove trailing newline */
        size_t len = strlen(input);
        if (len > 0 && input[len-1] == '\n') {
            input[len-1] = '\0';
            len--;
        }
        
        /* Skip empty input */
        if (len == 0) {
            printf("❌ Invalid choice. Please enter 1 or 2.\n\n");
            continue;
        }
        
        /* Parse the choice */
        if (sscanf(input, "%d", &choice) == 1) {
            if (choice == 1) {
                return CHOICE_FILE_MODE;
            } else if (choice == 2) {
                return CHOICE_TERMINAL_MODE;
            }
        }
        
        printf("❌ Invalid choice. Please enter 1 or 2.\n\n");
    }
}

char* get_filename(void) {
    static char filename[256];
    
    printf("Enter filename (e.g., test.txt): ");
    fflush(stdout);
    
    if (!fgets(filename, sizeof(filename), stdin)) {
        return NULL;
    }
    
    /* Remove trailing newline */
    size_t len = strlen(filename);
    if (len > 0 && filename[len-1] == '\n') {
        filename[len-1] = '\0';
    }
    
    /* Check for empty filename */
    if (strlen(filename) == 0) {
        return NULL;
    }
    
    return filename;
}

void prompt_save_output(void) {
    if (!has_output_log()) {
        return; /* No output to save */
    }
    
    char response[10];
    printf("\nDo you want to save the output to a file? (y/n): ");
    fflush(stdout);
    
    if (!fgets(response, sizeof(response), stdin)) {
        return;
    }
    
    /* Remove trailing newline */
    size_t len = strlen(response);
    if (len > 0 && response[len-1] == '\n') {
        response[len-1] = '\0';
    }
    
    if (response[0] == 'y' || response[0] == 'Y') {
        save_output_to_file("output.txt");
    }
    
    clear_output_log();
}

void execute_menu_system(void) {
    MenuChoice choice;
    char *filename;
    
    while (1) {
        display_menu();
        choice = get_user_choice();
        
        switch (choice) {
            case CHOICE_FILE_MODE:
                printf("\n");
                filename = get_filename();
                if (filename) {
                    printf("\n");
                    execute_script_file(filename);
                    prompt_save_output();
                    return; /* Exit after processing file */
                } else {
                    printf("❌ Invalid filename. Please try again.\n\n");
                    continue; /* Go back to menu instead of breaking */
                }
                break;
                
            case CHOICE_TERMINAL_MODE:
                printf("\n");
                print_welcome();
                execute_interactive_mode();
                prompt_save_output();
                return; /* Exit after interactive mode */
                
            case CHOICE_INVALID:
            default:
                printf("❌ An error occurred. Exiting.\n");
                return;
        }
    }
}
