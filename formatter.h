#ifndef FORMATTER_H
#define FORMATTER_H

/**
 * Output Formatter Module
 * Converts raw mathematical output into beautifully formatted Unicode output
 */

/**
 * Initialize the formatter (sets up UTF-8 locale)
 */
void init_formatter(void);

/**
 * Format a mathematical expression string with Unicode symbols
 * Replaces:
 * - ** with superscript (x**2 -> x²)
 * - Integral prefix (adds ∫)
 * - Common operators with mathematical symbols
 * 
 * Input: Raw string from SymPy backend
 * Returns: Newly allocated formatted string (caller must free)
 */
char* format_output(const char *raw_output);

/**
 * Convert integer exponent to superscript Unicode
 * Input: integer (1-9, or arbitrary via recursive calls)
 * Returns: Newly allocated string with superscript characters
 */
char* int_to_superscript(int num);

#endif /* FORMATTER_H */
