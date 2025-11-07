#!/usr/bin/env python3
"""
SymPy backend for Mathematical DSL
Handles symbolic mathematics operations (derivatives and integrals)
Returns cleaner, more formatted output
"""

import sys
import json
from sympy import *
from sympy.parsing.sympy_parser import parse_expr

def format_sympy_output(expr):
    """
    Format SymPy expression for cleaner output
    
    Args:
        expr: SymPy expression
    
    Returns:
        Formatted string
    """
    # Convert to string
    result_str = str(expr)
    
    # SymPy already uses ** for powers, which our C formatter will convert
    # But we can do some cleanup here
    
    # Replace *x with x (implicit multiplication)
    # This is handled more carefully in the C formatter
    
    return result_str

def process_calculus(operation, expr_str, var_str, lower=None, upper=None):
    """
    Process calculus operations using SymPy
    
    Args:
        operation: 'derivative' or 'integral'
        expr_str: Expression string
        var_str: Variable string
        lower: Lower bound for definite integral (optional)
        upper: Upper bound for definite integral (optional)
    
    Returns:
        Result as string
    """
    try:
        # Parse the variable
        var = symbols(var_str)
        
        # Parse the expression - handle ** as power
        expr_str = expr_str.replace('^', '**')
        expr = parse_expr(expr_str, transformations='all')
        
        if operation == 'derivative':
            # Compute derivative
            result = diff(expr, var)
            
            # Simplify the result
            result = simplify(result)
            
            return format_sympy_output(result)
            
        elif operation == 'integral':
            if lower is not None and upper is not None:
                # Definite integral
                # Parse bounds
                lower_str = str(lower).replace('^', '**')
                upper_str = str(upper).replace('^', '**')
                lower_val = parse_expr(lower_str, transformations='all')
                upper_val = parse_expr(upper_str, transformations='all')
                
                result = integrate(expr, (var, lower_val, upper_val))
                
                # Try to simplify/evaluate
                result = simplify(result)
                
                # If still symbolic, try numerical evaluation
                try:
                    numeric_result = N(result, 10)  # 10 significant figures
                    # Use numeric if it's cleaner
                    if len(str(numeric_result)) < len(str(result)) and abs(im(numeric_result)) < 1e-10:
                        result = re(numeric_result)
                except:
                    pass
            else:
                # Indefinite integral
                result = integrate(expr, var)
                result = simplify(result)
            
            return format_sympy_output(result)
            
        else:
            return f"Error: Unknown operation {operation}"
            
    except Exception as e:
        return f"Error: {str(e)}"

def main():
    """Main entry point for the SymPy backend"""
    if len(sys.argv) < 2:
        print("Error: No input provided")
        sys.exit(1)
    
    try:
        # Parse JSON input
        input_data = json.loads(sys.argv[1])
        
        operation = input_data.get('operation')
        expr_str = input_data.get('expression')
        var_str = input_data.get('variable')
        lower = input_data.get('lower')
        upper = input_data.get('upper')
        
        if not operation or not expr_str or not var_str:
            print("Error: Missing required parameters")
            sys.exit(1)
        
        # Process the calculus operation
        result = process_calculus(operation, expr_str, var_str, lower, upper)
        print(result)
        
    except json.JSONDecodeError as e:
        print(f"Error: Invalid JSON input - {str(e)}")
        sys.exit(1)
    except Exception as e:
        print(f"Error: {str(e)}")
        sys.exit(1)

if __name__ == "__main__":
    main()
