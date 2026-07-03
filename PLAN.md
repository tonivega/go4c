# go4c — Go to C Transpiler

## Overview

go4c is a Go-to-C transpiler that parses Go source code using the standard
`go/ast` and `go/parser` packages and emits equivalent C source code backed by
a small runtime library (`go4c_runtime.h` / `go4c_runtime.c`).

The goal is to allow simple Go programs to be compiled to native binaries via
a standard C compiler (e.g. gcc or clang) without requiring the Go toolchain on
the target machine.

## Architecture

```
go4c/
├── cmd/
│   └── go4c/
│       └── main.go          # CLI entry point; parses flags, calls transpiler
├── pkg/
│   └── transpiler/
│       ├── transpiler.go    # Core transpilation logic
│       ├── transpiler_test.go # Unit tests for the transpiler
│       └── integration_test.go # Integration test (gcc compile + run)
└── runtime/
    ├── go4c_runtime.h       # C header: Go type mappings, runtime declarations
    └── go4c_runtime.c       # C source: GoString, GoSlice, GoMap, stdlib stubs
```

### cmd/go4c

The command-line tool. Accepts an input `.go` file, optional `-o` output path,
optional `-runtime` path, and a `-verbose` flag. Delegates all work to
`pkg/transpiler`.

### pkg/transpiler

Contains the `Transpiler` struct and its methods:

- `NewTranspiler(opts Options) *Transpiler` — constructor
- `Transpile(fset, file) (string, error)` — walks the AST and produces C source
- `TranspileFile(inputFile, outputFile, opts)` — convenience wrapper that reads
  the input file, calls `Transpile`, and writes the output file

The transpiler walks top-level declarations, function bodies, expressions, and
statements, mapping Go constructs to their C equivalents.

### runtime/

A minimal C runtime that provides:

- Go primitive type aliases (`GoInt`, `GoFloat64`, `GoBool`, `GoString`, …)
- `GoString` heap-allocated string operations
- `GoSlice` dynamic array operations with typed helpers
- `GoMap` hash map implementation (djb2 hash, chained buckets)
- `GoInterface_t` typed interface struct
- `GoError` error struct
- Stubs for `fmt` (`fmt_Println`, `fmt_Printf`, `fmt_Sprintf`, …)
- go4c-mapped fmt names: `GoSprintf`, `GoPrintf`, `GoErrorf`
- Stubs for `os` (`os_Exit`, `os_Getenv`, `GoOsExit`)
- `strings` package: `GoStringsContains`, `GoStringsToUpper`, `GoStringsToLower`, `GoStringsTrimSpace`
- `strconv` package: `GoStrconvItoa`, `GoStrconvAtoi`
- `math` package: `GoMathAbs`, `GoMathSqrt`, `GoMathMax`, `GoMathMin`
- `GoPanic` macro
- `GO_SLICE_LEN`, `GO_SLICE_CAP`, `GO_SLICE_GET` helper macros
- `DEFINE_RESULT2`, `DEFINE_RESULT3` multiple-return helper macros

## Phase 1: Basic Infrastructure ✅ DONE

- [x] Project scaffolding and module setup
- [x] Runtime C support files (`go4c_runtime.h`, `go4c_runtime.c`)
- [x] Core transpiler (`pkg/transpiler/transpiler.go`)
- [x] Main entry point (`cmd/go4c/main.go`)
- [x] Build passes (`go build ./...`)
- [x] Unit tests: 6 baseline tests passing
- [x] Package declarations
- [x] Function declarations with parameters and single return values
- [x] Variable declarations (`:=` and `var`)
- [x] Basic expressions and binary operators
- [x] `fmt.Println` / `fmt.Printf` / `fmt.Sprintf` calls
- [x] `return` statements
- [x] Arithmetic, comparison, and logical operators

## Phase 2: Core Language Features ✅ DONE

- [x] `if` / `else if` / `else` statements → C `if`/`else` blocks
- [x] `for` loops (C-style, infinite) → C `for` loops
- [x] `range` for loops → best-effort C `for` loops over `GoSlice`
- [x] Struct type definitions (`ast.TypeSpec` + `ast.StructType`) → C `typedef struct`
- [x] Multiple return values → auto-generated `<funcName>_result` C structs
- [x] String concatenation (`+` on strings) → `GoStringConcat()`
- [x] Type conversions (`int(x)`, `string(x)`) → C casts
- [x] `switch` / `case` / `default` statements → C `switch`
- [x] `nil` literal → C `NULL`
- [x] Boolean literals (`true`/`false`) → C `true`/`false` (via `stdbool.h`)
- [x] Runtime: `go_sprintf`, `go_string_concat`, `go_slice_make`
- [x] Runtime: `GoMap` placeholder struct, `GoInterface_t` typed struct
- [x] Runtime: `GO_SLICE_LEN`, `GO_SLICE_CAP`, `GO_SLICE_GET` macros
- [x] Runtime: `DEFINE_RESULT2`, `DEFINE_RESULT3` macros
- [x] All 12 original tests pass

## Phase 3: Advanced Features ✅ DONE

> **Note:** Integration test (`TestIntegrationGCC`) now compiles and runs generated C with gcc end-to-end.

- [x] Pointer types (`*int`, `*MyStruct`) → C pointer types (`GoInt*`, `MyStruct*`)
- [x] Address-of operator (`&x`) → C `&x`
- [x] Dereference operator (`*p`) → C `(*p)`
- [x] `nil` → `NULL` in identifier context
- [x] Type assertions (`x.(int)`) → C cast `((GoInt)(x))`
- [x] `fmt.Sprintf` → `GoSprintf`
- [x] `fmt.Printf` → `GoPrintf`
- [x] `fmt.Errorf` → `GoErrorf`
- [x] `math.Sqrt` → `GoMathSqrt`, `math.Abs` → `GoMathAbs`
- [x] `math.Max` → `GoMathMax`, `math.Min` → `GoMathMin`
- [x] `math.Pi` → `M_PI` and other math constants
- [x] `GoSlice` typed append helpers: `GoSliceAppend_int`, `GoSliceAppend_string`
- [x] `GoSliceLen`, `GoSliceCap`, `GoSliceGetInt`, `GoSliceGetString`
- [x] `GoError` struct type in runtime
- [x] Slice/array literal support (`[]int{1,2,3}` → `GoSlice` compound literal)
- [x] Map type declarations and operations (`GoMap*`, `GoMapNew`, `GoMapSetInt`, `GoMapGetInt`)
- [x] Method receivers on structs → C function with struct pointer first arg (`Person_Greet(Person* self, ...)`)
- [x] Goroutine stubs (`go f()` → comment + synchronous call)
- [x] `strings` package: `GoStringsContains`, `GoStringsToUpper`, `GoStringsToLower`, `GoStringsTrimSpace`
- [x] `strconv` package: `GoStrconvItoa`, `GoStrconvAtoi`
- [x] `os.Exit` → `GoOsExit`, `os.Args` → `GoOsArgs()`
- [x] Integration test with gcc compilation and binary execution — **working** (copies runtime to tmpDir, uses `-I tmpDir`, bare `#include "go4c_runtime.h"`)
- [x] Tests: 21 total (15 original + 6 new)

## Phase 4: Future Work

- [ ] Closures / function literals
- [ ] Full channel and select support
- [ ] Interface dispatch tables
- [ ] Variadic functions
- [ ] `defer` statement
- [ ] `panic` / `recover`
- [ ] Full range iteration (maps, channels)
- [ ] Multi-file package transpilation
- [ ] Cross-package import resolution
- [ ] Named return values in functions
- [ ] Composite struct literals with named fields (`MyStruct{X: 1}`)
- [ ] `type` aliases beyond struct (e.g. `type MyInt int`)
- [ ] Improve `range` for strings and maps

## How to Continue

Clone the repo, run `go build ./...`, check `PLAN.md` for next steps, run
`go test ./...` to see current coverage.

```
git clone https://github.com/tonivega/go4c
cd go4c
go build ./...
go test ./...
```

If resuming from an interrupted state:

1. Read `PLAN.md` — check which phase items are ticked.
2. Run `go test ./...` — all ticked items should have passing tests.
3. Pick the next unticked item from the current phase and implement it.
4. Add a test in `transpiler_test.go` before implementing (TDD preferred).
5. Update `PLAN.md` after each item is complete.

## Runtime C Files

### go4c_runtime.h

Defines all Go primitive type mappings as C typedefs, declares the `GoString`,
`GoSlice`, `GoMap`, `GoError`, and `GoInterface_t` structs, and provides
`extern` declarations for all runtime functions. Every generated `.c` file
includes this header via `#include "go4c_runtime.h"`.

Key features:
- `#include <stdbool.h>` for `bool` / `true` / `false`
- `#include <stdarg.h>` for variadic function support
- `#include <ctype.h>` for `toupper`/`tolower`/`isspace`
- `#include <math.h>` for math function declarations
- `GoMap` hash map with chained bucket entries
- `GoError` struct with `msg` and `is_nil` fields
- `GoInterface_t` typed interface pair struct
- `GO_SLICE_LEN`, `GO_SLICE_CAP`, `GO_SLICE_GET` helper macros
- `DEFINE_RESULT2`, `DEFINE_RESULT3` macros for multiple return values
- Typed slice helpers: `GoSliceAppend_int`, `GoSliceAppend_string`, `GoSliceLen`, etc.
- go4c fmt mappings: `GoSprintf`, `GoPrintf`, `GoErrorf`
- strings: `GoStringsContains`, `GoStringsToUpper`, `GoStringsToLower`, `GoStringsTrimSpace`
- strconv: `GoStrconvItoa`, `GoStrconvAtoi`
- math: `GoMathAbs`, `GoMathSqrt`, `GoMathMax`, `GoMathMin`
- os: `GoOsExit`, `GoOsArgs`

### go4c_runtime.c

Implements all runtime functions including the new additions:

- `GoMapNew` / `GoMapFree` / `GoMapSetInt` / `GoMapGetInt` / `GoMapSetString` / `GoMapGetString`
- `GoStringsContains` / `GoStringsToUpper` / `GoStringsToLower` / `GoStringsTrimSpace`
- `GoStrconvItoa` / `GoStrconvAtoi`
- `GoMathAbs` / `GoMathSqrt` / `GoMathMax` / `GoMathMin`
- `GoOsExit` / `GoOsArgs` / `GoOsArgs_get`

To compile a generated program:

```
gcc -I./runtime output.c ./runtime/go4c_runtime.c -lm -o myprogram
```
