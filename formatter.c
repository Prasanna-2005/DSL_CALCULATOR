#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <locale.h>

/* Proper UTF-8 Superscript Unicode characters */
static const char *superscripts[] = {
    "⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"
};

static const char *subscripts[] = {
    "₀", "₁", "₂", "₃", "₄", "₅", "₆", "₇", "₈", "₉"
};

void init_formatter(void) {
    /* Set UTF-8 locale for proper Unicode character handling */
    setlocale(LC_ALL, "");
}

char* int_to_superscript(int num) {
    if (num == 0) return strdup(superscripts[0]);
    
    int len = num < 0 ? 2 : 1;
    int temp = abs(num);
    while (temp > 9) {
        len++;
        temp /= 10;
    }
    
    char *result = (char *)malloc(len * 4 + 1);
    if (!result) return strdup("");
    
    result[0] = '\0';
    
    if (num < 0) {
        strcat(result, "⁻");
        num = -num;
    }
    
    char digits[32];
    snprintf(digits, sizeof(digits), "%d", num);
    
    for (int i = 0; digits[i]; i++) {
        int d = digits[i] - '0';
        strcat(result, superscripts[d]);
    }
    
    return result;
}

/* Remove spaces around operators for cleaner output */
static char* remove_operator_spaces(const char *str) {
    if (!str) return strdup("");
    
    size_t len = strlen(str);
    char *result = (char *)malloc(len + 1);
    if (!result) return strdup(str);
    
    int j = 0;
    for (size_t i = 0; i < len; i++) {
        /* Skip spaces before/after operators */
        if (str[i] == ' ' && i + 1 < len && 
            (str[i+1] == '*' || str[i+1] == '+' || str[i+1] == '-' || str[i+1] == '/')) {
            continue;
        }
        if (str[i] == ' ' && i > 0 && 
            (str[i-1] == '*' || str[i-1] == '+' || str[i-1] == '-' || str[i-1] == '/')) {
            continue;
        }
        result[j++] = str[i];
    }
    result[j] = '\0';
    return result;
}

/* Replace ** and ^ with superscript */
static char* replace_powers(const char *str) {
    if (!str) return strdup("");
    
    char *result = (char *)malloc(strlen(str) * 4 + 1);
    if (!result) return strdup(str);
    
    int i = 0;
    int j = 0;
    int result_capacity = strlen(str) * 4;
    
    while (str[i]) {
        /* Look for ** or ^ pattern followed by digit or minus */
        if ((str[i] == '*' && str[i+1] == '*') || str[i] == '^') {
            int skip = (str[i] == '*') ? 2 : 1;
            i += skip;
            
            /* Parse the exponent number */
            int num = 0;
            int neg = 0;
            
            if (str[i] == '-') {
                neg = 1;
                i++;
            }
            
            if (str[i] == '(') {
                /* Handle parenthesized exponents like **(2+1) */
                i++; /* skip '(' */
                char exp_buf[32] = {0};
                int exp_idx = 0;
                int paren_depth = 1;
                
                while (str[i] && paren_depth > 0) {
                    if (str[i] == '(') paren_depth++;
                    if (str[i] == ')') paren_depth--;
                    if (paren_depth > 0 && exp_idx < 31) {
                        exp_buf[exp_idx++] = str[i];
                    }
                    i++;
                }
                
                /* For complex expressions, just show ^(...) */
                strcpy(result + j, "^(");
                j += 2;
                strcpy(result + j, exp_buf);
                j += strlen(exp_buf);
                result[j++] = ')';
                continue;
            }
            
            /* Simple numeric exponent */
            while (isdigit(str[i])) {
                num = num * 10 + (str[i] - '0');
                i++;
            }
            
            if (neg) num = -num;
            
            /* Convert to superscript */
            char *sup = int_to_superscript(num);
            size_t sup_len = strlen(sup);
            
            /* Check capacity */
            if (j + sup_len >= result_capacity) {
                result_capacity = (j + sup_len) * 2;
                char *temp = (char *)realloc(result, result_capacity + 1);
                if (!temp) {
                    free(sup);
                    result[j] = '\0';
                    return result;
                }
                result = temp;
            }
            
            /* Append superscript */
            strcpy(result + j, sup);
            j += sup_len;
            free(sup);
        } 
        else {
            /* Regular character - just copy */
            if (j + 1 >= result_capacity) {
                result_capacity *= 2;
                char *temp = (char *)realloc(result, result_capacity + 1);
                if (!temp) {
                    result[j] = '\0';
                    return result;
                }
                result = temp;
            }
            result[j++] = str[i++];
        }
    }
    
    result[j] = '\0';
    return result;
}

/* Simplify multiplication notation: remove * between number and variable */
static char* simplify_multiplication(const char *str) {
    if (!str) return strdup("");
    
    size_t len = strlen(str);
    char *result = (char *)malloc(len * 2 + 1);
    if (!result) return strdup(str);
    
    int j = 0;
    for (size_t i = 0; i < len; i++) {
        /* Remove * if preceded by digit and followed by letter */
        if (str[i] == '*' && i > 0 && i + 1 < len) {
            if ((isdigit(str[i-1]) || str[i-1] == ')') && 
                (isalpha(str[i+1]) || str[i+1] == '(')) {
                continue; /* Skip the * */
            }
        }
        result[j++] = str[i];
    }
    result[j] = '\0';
    return result;
}

/* Replace common Greek letters and operators */
static char* replace_operators(const char *str) {
    if (!str) return strdup("");
    
    char *result = (char *)malloc(strlen(str) * 3 + 100);
    if (!result) return strdup(str);
    
    strcpy(result, str);
    
    /* Simple replacements */
    const char *patterns[][2] = {
        {"sqrt", "√"},
        {"pi", "π"},
        {"inf", "∞"},
        {"Infinity", "∞"},
        {"oo", "∞"},  /* SymPy uses 'oo' for infinity */
        {" + ", " + "},  /* Normalize spacing */
        {" - ", " − "},  /* Use proper minus sign */
        {NULL, NULL}
    };
    
    for (int i = 0; patterns[i][0]; i++) {
        const char *old_pattern = patterns[i][0];
        const char *new_pattern = patterns[i][1];
        char *pos = result;
        
        while ((pos = strstr(pos, old_pattern)) != NULL) {
            size_t old_len = strlen(old_pattern);
            size_t new_len = strlen(new_pattern);
            size_t prefix_len = pos - result;
            
            if (new_len > old_len) {
                size_t current_len = strlen(result);
                char *expanded = (char *)malloc(current_len + (new_len - old_len) + 1);
                if (!expanded) break;
                
                strncpy(expanded, result, prefix_len);
                strcpy(expanded + prefix_len, new_pattern);
                strcpy(expanded + prefix_len + new_len, result + prefix_len + old_len);
                
                free(result);
                result = expanded;
                pos = result + prefix_len + new_len;
            } else {
                strcpy(pos, new_pattern);
                strcpy(pos + new_len, result + prefix_len + old_len);
                pos += new_len;
            }
        }
    }
    
    return result;
}

/* Add integral symbol for indefinite integrals */
static char* format_integral_output(const char *str) {
    if (!str) return strdup("");
    
    /* Check if this looks like an integral result */
    if (strstr(str, "Integral") != NULL) {
        /* SymPy returned unevaluated integral */
        return strdup(str);
    }
    
    /* For results that look like indefinite integrals, we could prepend ∫ */
    /* But it's tricky to detect automatically, so we keep it simple */
    return strdup(str);
}

char* format_output(const char *raw_output) {
    if (!raw_output) return strdup("");
    
    /* Apply formatting transformations in sequence */
    
    /* Step 1: Remove extra spaces around operators */
    char *step1 = remove_operator_spaces(raw_output);
    
    /* Step 2: Replace power operators with superscripts */
    char *step2 = replace_powers(step1);
    free(step1);
    
    /* Step 3: Simplify multiplication notation */
    char *step3 = simplify_multiplication(step2);
    free(step2);
    
    /* Step 4: Replace operators and symbols */
    char *step4 = replace_operators(step3);
    free(step3);
    
    /* Step 5: Format integral output if needed */
    char *final = format_integral_output(step4);
    free(step4);
    
    return final;
}
