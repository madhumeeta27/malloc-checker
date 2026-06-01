# Clang AST Checker — Unchecked Malloc Return Values

## What This Does
A Clang compiler plugin that automatically detects when
malloc() return values are not checked for NULL.

## How to Build
```bash
mkdir build && cd build
cmake ..
make
```

## How to Run
```bash
# Should show 2 warnings
clang -c -fplugin=./libMallocChecker.so ../test/bad.c

# Should show no warnings
clang -c -fplugin=./libMallocChecker.so ../test/good.c
```

## Expected Output

### bad.c (warnings expected)
bad.c:5:5: warning: malloc return value is not checked for NULL
bad.c:12:5: warning: malloc return value is not checked for NULL
### good.c (no warnings)
(no output — clean!)


## Project Structure
- `MallocChecker.cpp` — Clang AST plugin source code
- `CMakeLists.txt` — Build configuration
- `test/bad.c` — Test case with unchecked malloc
- `test/good.c` — Test case with proper NULL check

## How It Works
1. Clang parses the C source file into an AST
2. Plugin walks the AST looking for malloc() calls
3. Checks if a NULL check exists for that variable
4. If no NULL check found — emits a warning with line number
