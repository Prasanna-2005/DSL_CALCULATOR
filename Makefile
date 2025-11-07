# ============================================================================
# Makefile for Mathematical DSL Calculator - Phase 4
# Dual-Mode Execution & Enhanced Output Formatting
# ============================================================================

# Compiler configuration
CC := gcc
FLEX := flex
BISON := bison
PYTHON := python3

# Compiler flags
CFLAGS := -Wall -Wextra -g -std=c99 -D_GNU_SOURCE -pedantic
CFLAGS_FLEX := -Wno-unused-function -Wno-sign-compare
LDFLAGS := -lm

# Directories
SRCDIR := .
OBJDIR := .
BINDIR := .

# Source files
C_SOURCES := main.c ast.c formatter.c stats.c
HEADERS := ast.h formatter.h stats.h
PARSER_GRAMMAR := parser.y
LEXER_SPEC := lexer.l
PYTHON_BACKEND := sympy_backend.py

# Generated files
PARSER_SOURCE := parser.tab.c
PARSER_HEADER := parser.tab.h
LEXER_SOURCE := lex.yy.c

# Object files
C_OBJECTS := $(patsubst %.c,%.o,$(C_SOURCES))
PARSER_OBJECT := parser.tab.o
LEXER_OBJECT := lex.yy.o
ALL_OBJECTS := $(C_OBJECTS) $(PARSER_OBJECT) $(LEXER_OBJECT)

# Target executable
TARGET := $(BINDIR)/mathdsl

# ============================================================================
# Primary Targets
# ============================================================================

.PHONY: all
all: $(TARGET)

$(TARGET): $(ALL_OBJECTS)
	@echo "=========================================="
	@echo "Linking executable: $@"
	@echo "=========================================="
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "✓ Build successful!"
	@echo "Run with: ./$(TARGET)"
	@echo ""
	@echo "Usage:"
	@echo "  Interactive mode: ./$(TARGET)"
	@echo "  Script mode:      ./$(TARGET) <script_file>"

# ============================================================================
# C Source Compilation
# ============================================================================

main.o: main.c $(HEADERS) parser.tab.h
	@echo "[CC] Compiling main.c..."
	$(CC) $(CFLAGS) -c $< -o $@

ast.o: ast.c $(HEADERS) parser.tab.h
	@echo "[CC] Compiling ast.c..."
	$(CC) $(CFLAGS) -c $< -o $@

formatter.o: formatter.c formatter.h
	@echo "[CC] Compiling formatter.c..."
	$(CC) $(CFLAGS) -c $< -o $@

stats.o: stats.c stats.h
	@echo "[CC] Compiling stats.c..."
	$(CC) $(CFLAGS) -c $< -o $@

# ============================================================================
# Parser Generation (Bison)
# ============================================================================

parser.tab.c parser.tab.h: parser.y
	@echo "=========================================="
	@echo "Generating parser from Bison grammar"
	@echo "=========================================="
	@echo "[BISON] Processing parser.y..."
	$(BISON) -d -v parser.y
	@echo "✓ Parser generated (parser.tab.c, parser.tab.h)"

# ============================================================================
# Lexer Generation (Flex)
# ============================================================================

lex.yy.c: lexer.l parser.tab.h
	@echo "=========================================="
	@echo "Generating lexer from Flex specification"
	@echo "=========================================="
	@echo "[FLEX] Processing lexer.l..."
	$(FLEX) -o $@ $<
	@echo "✓ Lexer generated (lex.yy.c)"

# ============================================================================
# Parser Object Compilation
# ============================================================================

parser.tab.o: parser.tab.c parser.tab.h
	@echo "[CC] Compiling generated parser..."
	$(CC) $(CFLAGS) -c parser.tab.c -o $@

# ============================================================================
# Lexer Object Compilation
# ============================================================================

lex.yy.o: lex.yy.c parser.tab.h
	@echo "[CC] Compiling generated lexer..."
	$(CC) $(CFLAGS) $(CFLAGS_FLEX) -c lex.yy.c -o $@

# ============================================================================
# Utility Targets
# ============================================================================

.PHONY: clean
clean:
	@echo "=========================================="
	@echo "Cleaning build artifacts"
	@echo "=========================================="
	@echo "Removing object files..."
	rm -f $(ALL_OBJECTS)
	@echo "Removing generated files..."
	rm -f $(PARSER_SOURCE) $(PARSER_HEADER) $(LEXER_SOURCE)
	rm -f parser.output
	@echo "Removing executable..."
	rm -f $(TARGET)
	@echo "✓ Clean complete."

.PHONY: rebuild
rebuild: clean all
	@echo "✓ Rebuild complete."

.PHONY: distclean
distclean: clean
	@echo "Removing all generated and compiled artifacts..."
	rm -f *.o *.a *.so
	@echo "✓ Distribution clean complete."

.PHONY: status
status:
	@echo "=========================================="
	@echo "Project Status"
	@echo "=========================================="
	@echo "Source files:"
	@ls -lah $(C_SOURCES) $(HEADERS) 2>/dev/null | awk '{print "  " $$9 " (" $$5 ")"}'
	@echo ""
	@echo "Generator specs:"
	@ls -lah $(PARSER_GRAMMAR) $(LEXER_SPEC) 2>/dev/null | awk '{print "  " $$9 " (" $$5 ")"}'
	@echo ""
	@echo "Backend:"
	@ls -lah $(PYTHON_BACKEND) 2>/dev/null | awk '{print "  " $$9 " (" $$5 ")"}'
	@echo ""
	@echo "Object files:"
	@if [ -f "*.o" ]; then ls -lah *.o 2>/dev/null | awk '{print "  " $$9 " (" $$5 ")"}'; else echo "  (none - not built yet)"; fi
	@echo ""
	@echo "Target executable:"
	@if [ -f "$(TARGET)" ]; then echo "  ✓ $(TARGET) exists"; else echo "  ✗ $(TARGET) not found"; fi

.PHONY: test
test: $(TARGET)
	@echo "=========================================="
	@echo "Running Quick Test Suite"
	@echo "=========================================="
	@echo ""
	@echo "Test 1: Arithmetic Operations"
	@echo "Input: 2 + 3"
	@echo "$(TARGET) << EOF" | bash
	@echo "2 + 3"
	@echo "quit"
	@echo "EOF"
	@echo ""
	@echo "Test 2: Variable Assignment"
	@echo "$(TARGET) << EOF" | bash
	@echo "x = 5"
	@echo "x * 2"
	@echo "quit"
	@echo "EOF"
	@echo ""
	@echo "Test 3: Power Formatting (Unicode superscript)"
	@echo "$(TARGET) << EOF" | bash
	@echo "deriv of x^3 wrt x"
	@echo "quit"
	@echo "EOF"
	@echo ""
	@echo "✓ Test suite complete"

.PHONY: test-file
test-file: $(TARGET)
	@echo "=========================================="
	@echo "Running File Mode Test"
	@echo "=========================================="
	@if [ -f "test.txt" ]; then \
		./$(TARGET) test.txt; \
	else \
		echo "Error: test.txt not found"; \
	fi

.PHONY: help
help:
	@echo ""
	@echo "╔══════════════════════════════════════════════════════════════╗"
	@echo "║     Mathematical DSL Calculator - Build System (Phase 4)    ║"
	@echo "╚══════════════════════════════════════════════════════════════╝"
	@echo ""
	@echo "PRIMARY TARGETS:"
	@echo "  make all         - Build the calculator (default)"
	@echo "  make rebuild     - Clean and rebuild everything"
	@echo "  make clean       - Remove build artifacts"
	@echo "  make distclean   - Remove all generated files"
	@echo ""
	@echo "TESTING & VERIFICATION:"
	@echo "  make test        - Run quick test suite"
	@echo "  make test-file   - Run file mode test with test.txt"
	@echo "  make status      - Show project status"
	@echo ""
	@echo "DEVELOPMENT:"
	@echo "  make help        - Show this help message"
	@echo ""
	@echo "SYSTEM REQUIREMENTS:"
	@echo "  • gcc compiler (version 5.0+)"
	@echo "  • flex (lexical analyzer)"
	@echo "  • bison (parser generator)"
	@echo "  • python3 with sympy library"
	@echo ""
	@echo "INSTALLATION (Ubuntu/Debian):"
	@echo "  sudo apt-get install build-essential flex bison"
	@echo "  pip3 install sympy"
	@echo ""
	@echo "USAGE AFTER BUILD:"
	@echo "  Interactive:  ./mathdsl"
	@echo "  Script mode:  ./mathdsl <filename>"
	@echo ""
	@echo "EXAMPLES:"
	@echo "  ./mathdsl"
	@echo "  math> x = 5"
	@echo "  math> x^2"
	@echo "  Result: 25"
	@echo "  math> deriv of x^3 wrt x"
	@echo "  Result: 3x²"
	@echo "  math> quit"
	@echo ""
	@echo "Files in this project:"
	@echo "  main.c              - Main entry point (Phase 4 modified)"
	@echo "  ast.c               - AST implementation (Phase 4 modified)"
	@echo "  ast.h               - AST declarations"
	@echo "  formatter.c         - Output formatter (NEW - Phase 4)"
	@echo "  formatter.h         - Formatter declarations (NEW - Phase 4)"
	@echo "  parser.y            - Bison grammar specification"
	@echo "  lexer.l             - Flex lexical specification"
	@echo "  sympy_backend.py    - Python/SymPy backend"
	@echo "  test.txt            - Test script"
	@echo "  Makefile            - This build file"
	@echo ""

# ============================================================================
# Special Targets
# ============================================================================

.PHONY: info
info:
	@echo "Build Information:"
	@echo "  Compiler:       $(CC)"
	@echo "  C Flags:        $(CFLAGS)"
	@echo "  Linker Flags:   $(LDFLAGS)"
	@echo "  Bison:          $(BISON)"
	@echo "  Flex:           $(FLEX)"
	@echo "  Python:         $(PYTHON)"
	@echo ""
	@echo "Source Files:"
	@echo "  C Sources:      $(C_SOURCES)"
	@echo "  Headers:        $(HEADERS)"
	@echo "  Object Files:   $(ALL_OBJECTS)"
	@echo "  Target:         $(TARGET)"

.PHONY: verify-deps
verify-deps:
	@echo "Verifying dependencies..."
	@command -v gcc >/dev/null 2>&1 || { echo "✗ gcc not found"; exit 1; }
	@command -v flex >/dev/null 2>&1 || { echo "✗ flex not found"; exit 1; }
	@command -v bison >/dev/null 2>&1 || { echo "✗ bison not found"; exit 1; }
	@command -v python3 >/dev/null 2>&1 || { echo "✗ python3 not found"; exit 1; }
	@python3 -c "import sympy" >/dev/null 2>&1 || { echo "✗ sympy not found"; exit 1; }
	@echo "✓ All dependencies found"
	@echo "  gcc:    $$(gcc --version | head -n1)"
	@echo "  flex:   $$(flex --version)"
	@echo "  bison:  $$(bison --version | head -n1)"
	@echo "  python: $$(python3 --version)"

# ============================================================================
# Default Goal
# ============================================================================

.DEFAULT_GOAL := all

# ============================================================================
# Phony Targets Declaration
# ============================================================================

.PHONY: all clean rebuild distclean test test-file help status info verify-deps
