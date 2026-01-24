import os
import subprocess
import sys

SCRIPT_DIR = os.path.dirname(os.path.realpath(__file__))
PROJECT_ROOT = os.path.dirname(SCRIPT_DIR)
EXECUTABLE = os.path.join(PROJECT_ROOT, "build", "main")

test_cases = [
    ("1-types.swift", False, "Type error"),
    ("2-let-vs-var.swift", False, "Cannot assign to 'let'"),
    ("3-labels.swift", False, "No matching overload"),
    ("4-nested-functions.swift", False, "Function 'g' not declared"),
    ("5-shadowing.swift", True, "5\n5"),
    ("6-function-names.swift", True, "6\n3\n9\n8"),
    ("bool-equality.swift", True, "true\nfalse\ntrue\ntrue"),
    ("short-circuit.swift", True, "false\ntrue\n1\ntrue\n1\ntrue"),
    ("overflow.swift", False, "9223372036854775807\nRuntime Error: Integer overflow"),
    ("overflow-literal.swift", False, "integer literal too large"),
    ("error-line.swift", False, "Type error at line 5: Cannot assign"),
    ("syntax-error.swift", False, "Parser error at line 3"),
    ("blocks.swift", True, "10\n5"),
    ("comments.swift", True, "10\n20"),
    ("else.swift", True, "true"),
    ("factorial.swift", True, "120"),
    ("let.swift", False, "Cannot assign to 'let'"),
    ("undeclared-variable.swift", False, "Variable 'b' not declared"),
    ("modulo.swift", True, "1\n0\n1\n4"),
    ("shadow.swift", True, "7\n5"),
    ("var-declaration.swift", True, "1"),
    ("recursion.swift", True, "true\ntrue\ntrue\ntrue\n5"),
]

def run_test(filename, expect_success, expected_output_fragment):
    if not os.path.exists(EXECUTABLE):
        print(f"Error: Executable {EXECUTABLE} not found. Run make first.")
        return False

    file_path = os.path.join(SCRIPT_DIR, filename)
    if not os.path.exists(file_path):
         print(f"Error: Test file {file_path} not found.")
         return False

    try:
        result = subprocess.run(
            [EXECUTABLE, file_path],
            capture_output=True,
            text=True,
            timeout=5
        )
    except subprocess.TimeoutExpired:
        print(f"FAIL: {filename} - Timed out")
        return False

    output = (result.stdout + result.stderr).strip()
    exit_code = result.returncode

    success = True
    
    if expect_success and exit_code != 0:
        print(f"FAIL: {filename} - Expected success (0) but got exit code {exit_code}")
        print(f"Output:\n{output}")
        success = False
    elif not expect_success and exit_code == 0:
        print(f"FAIL: {filename} - Expected failure (non-zero) but got exit code 0")
        print(f"Output:\n{output}")
        success = False
    
    if expected_output_fragment:
        normalized_output = output.replace('\r\n', '\n')
        normalized_expected = expected_output_fragment.replace('\r\n', '\n')
        
        if normalized_expected not in normalized_output:
            print(f"FAIL: {filename} - Output mismatch")
            print(f"Expected to find:\n{normalized_expected}")
            print(f"Actual output:\n{normalized_output}")
            success = False

    if success:
        print(f"PASS: {filename}")
    
    return success

def main():
    print(f"Running tests using {EXECUTABLE}...")
    failed_count = 0
    for filename, expect_success, expected_output in test_cases:
        if not run_test(filename, expect_success, expected_output):
            failed_count += 1
    
    print("-" * 20)
    if failed_count == 0:
        print("All tests passed!")
        sys.exit(0)
    else:
        print(f"{failed_count} tests failed.")
        sys.exit(1)

if __name__ == "__main__":
    main()
