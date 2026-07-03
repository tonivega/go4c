# go4c — Go to C Transpiler

![status: experimental](https://img.shields.io/badge/status-experimental-orange)
![language: Go](https://img.shields.io/badge/language-Go-blue)
![license: MIT](https://img.shields.io/badge/license-MIT-green)

go4c transpiles Go source code to C source code, enabling Go programs to be
compiled to native binaries using a standard C compiler such as gcc or clang.

## Installation

```
go install github.com/tonivega/go4c/cmd/go4c@latest
```

## Usage

```
go4c input.go
go4c input.go -o output.c
```

### Options

| Flag | Default | Description |
|------|---------|-------------|
| `-o <file>` | `<input>.c` | Output C file path |
| `-runtime <path>` | `runtime` | Path to the runtime directory |
| `-verbose` | `false` | Enable verbose output |

## Quick Start

**hello.go**

```go
package main

import "fmt"

func main() {
    fmt.Println("Hello, World!")
}
```

Transpile and compile:

```
go4c hello.go -o hello.c
gcc -I./runtime hello.c ./runtime/go4c_runtime.c -lm -o hello
./hello
```

## Supported Features

### Types

| Go type | C type |
|---------|--------|
| `int` | `GoInt` (`int64_t`) |
| `int32` | `GoInt32` (`int32_t`) |
| `int64` | `GoInt64` (`int64_t`) |
| `float32` | `GoFloat32` (`float`) |
| `float64` | `GoFloat64` (`double`) |
| `bool` | `GoBool` (`bool`) |
| `string` | `GoString` (heap-allocated struct) |
| `byte` | `GoByte` (`uint8_t`) |
| `rune` | `GoRune` (`int32_t`) |
| `[]T` | `GoSlice` |
| `*T` | `T*` (C pointer) |
| `map[K]V` | `GoMap*` (hash map) |
| `interface{}` / `any` | `GoInterface` (`void*`) |
| `error` | `GoInterface` |

### Language Constructs

| Feature | Status | Notes |
|---------|--------|-------|
| Function declarations | ✅ | Parameters and return values |
| Multiple return values | ✅ | Auto-generates `funcName_result` struct |
| Variable declarations (`:=`, `var`) | ✅ | Type inferred from RHS |
| `const` declarations | ✅ | Emitted as `#define` |
| `if` / `else if` / `else` | ✅ | Full chain support |
| `for` loops (C-style) | ✅ | Init, condition, post |
| `for` infinite loops | ✅ | `for {}` → `for (;;)` |
| `range` loops | ✅ | Best-effort over `GoSlice` |
| `switch` / `case` / `default` | ✅ | |
| `struct` type definitions | ✅ | → C `typedef struct` |
| Method receivers | ✅ | `func (p Person) F()` → `Person_F(Person* self)` |
| Goroutines | ✅ | Stubbed as synchronous call with comment |
| String concatenation (`+`) | ✅ | → `GoStringConcat()` |
| Type conversions | ✅ | `int(x)` → `((GoInt)(x))` |
| Pointer types (`*T`) | ✅ | → C pointer `T*` |
| Address-of (`&x`) | ✅ | → C `&x` |
| Dereference (`*p`) | ✅ | → C `(*p)` |
| `nil` literal | ✅ | → `NULL` |
| Boolean literals | ✅ | `true`/`false` |
| Type assertions (`x.(T)`) | ✅ | Basic cast |
| Slice/array literals | ✅ | `[]int{1,2,3}` → `GoSlice` compound literal |
| Map declarations | ✅ | `map[K]V` → `GoMap*` |
| Arithmetic operators | ✅ | `+`, `-`, `*`, `/`, `%` |
| Comparison operators | ✅ | `==`, `!=`, `<`, `<=`, `>`, `>=` |
| Logical operators | ✅ | `&&`, `\|\|`, `!` |
| Bitwise operators | ✅ | `&`, `\|`, `^`, `<<`, `>>` |
| Increment / decrement | ✅ | `i++`, `i--` |
| `break`, `continue`, `goto` | ✅ | |
| `return` statements | ✅ | |

### Standard Library Mappings

| Go call | C output |
|---------|----------|
| `fmt.Println(s)` | `fmt_Println(s)` |
| `fmt.Print(s)` | `fmt_Print(s)` |
| `fmt.Printf(fmt, ...)` | `GoPrintf(fmt, ...)` |
| `fmt.Sprintf(fmt, ...)` | `GoSprintf(fmt, ...)` |
| `fmt.Errorf(fmt, ...)` | `GoErrorf(fmt, ...)` |
| `strings.Contains(s, sub)` | `GoStringsContains(s, sub)` |
| `strings.ToUpper(s)` | `GoStringsToUpper(s)` |
| `strings.ToLower(s)` | `GoStringsToLower(s)` |
| `strings.TrimSpace(s)` | `GoStringsTrimSpace(s)` |
| `strconv.Itoa(n)` | `GoStrconvItoa(n)` |
| `strconv.Atoi(s)` | `GoStrconvAtoi(s)` |
| `math.Sqrt(x)` | `GoMathSqrt(x)` |
| `math.Abs(x)` | `GoMathAbs(x)` |
| `math.Max(a,b)` | `GoMathMax(a,b)` |
| `math.Min(a,b)` | `GoMathMin(a,b)` |
| `math.Floor(x)` | `floor(x)` |
| `math.Ceil(x)` | `ceil(x)` |
| `math.Pow(x, y)` | `pow(x, y)` |
| `math.Pi` | `M_PI` |
| `os.Exit(code)` | `GoOsExit(code)` |
| `os.Getenv(name)` | `os_Getenv(name)` |
| `os.Args` | `GoOsArgs()` |

### Built-in Functions

| Go | C |
|----|---|
| `len(s)` | `GoStringLen(s)` or `GoSliceLen(s)` |
| `cap(s)` | `(GoInt)(s).cap` |
| `append(s, v)` | `GoSliceAppend_int(s, v)` / `GoSliceAppend_string(s, v)` |
| `make([]T, n)` | `GoSliceNew(sizeof(T), n, n)` |
| `new(T)` | `((T*)malloc(sizeof(T)))` |
| `panic(msg)` | `GoPanic(msg)` |

## Runtime Library (go4c_runtime.h)

Generated C code depends on the go4c runtime library. The runtime provides C
implementations of Go's built-in types and a selection of standard library
functions.

The runtime consists of two files:

- `runtime/go4c_runtime.h` — type definitions, struct declarations, and
  function prototypes
- `runtime/go4c_runtime.c` — implementations of all runtime functions

### Compilation

```
gcc -I./runtime output.c ./runtime/go4c_runtime.c -lm -o myprogram
```

The `-lm` flag links the math library, required when using `math.*` functions.

### Key Runtime Types

```c
/* Heap-allocated string */
typedef struct { char* data; size_t len; size_t cap; } GoString;

/* Dynamic array (slice) */
typedef struct { void* data; size_t len; size_t cap; } GoSlice;

/* Hash map */
typedef struct { GoMapEntry** buckets; GoInt size; GoInt capacity; } GoMap;

/* Error type */
typedef struct { char* msg; int is_nil; } GoError;
```

### Runtime Primitives

| Category | Functions |
|----------|-----------|
| String | `GoStringNew`, `GoStringConcat`, `GoStringFree`, `GoStringLen`, `GoStringEqual` |
| Slice | `GoSliceNew`, `GoSliceAppend`, `GoSliceAppend_int`, `GoSliceAppend_string`, `GoSliceLen`, `GoSliceCap` |
| Map | `GoMapNew`, `GoMapFree`, `GoMapSetInt`, `GoMapGetInt`, `GoMapSetString`, `GoMapGetString` |
| strings | `GoStringsContains`, `GoStringsToUpper`, `GoStringsToLower`, `GoStringsTrimSpace` |
| strconv | `GoStrconvItoa`, `GoStrconvAtoi` |
| math | `GoMathAbs`, `GoMathSqrt`, `GoMathMax`, `GoMathMin` |
| fmt | `fmt_Println`, `fmt_Print`, `GoPrintf`, `GoSprintf`, `GoErrorf` |
| os | `GoOsExit`, `GoOsArgs`, `os_Getenv` |

## Integration Testing

The integration test in `go4c/pkg/transpiler/integration_test.go` performs a
full end-to-end check:

1. Transpiles a simple Go program (an `add` function and a `main` that prints
   the result) to C.
2. Writes the generated C file to a temporary directory.
3. Copies `go4c_runtime.h` and `go4c_runtime.c` from `runtime/` into the same
   temporary directory.
4. Runs `gcc -o <binary> <c_file> go4c_runtime.c -I. -lm` inside the temp dir.
5. Executes the compiled binary and asserts that it exits with code 0 and
   prints the expected output (`7`).

### Running the integration test

```
cd go4c
go test ./pkg/transpiler/ -run TestIntegrationGCC -v
```

**gcc must be installed** for this test to run. If `gcc` is not found in
`$PATH`, the test is automatically skipped with:

```
--- SKIP: TestIntegrationGCC (gcc not available, skipping integration test)
```

To install gcc:

- **macOS**: `xcode-select --install` or `brew install gcc`
- **Ubuntu/Debian**: `sudo apt-get install gcc`
- **Fedora/RHEL**: `sudo dnf install gcc`
- **Windows**: install [MinGW-w64](https://www.mingw-w64.org/) or use WSL

## Code Examples

### Hello, World

```go
package main

import "fmt"

func main() {
    fmt.Println("Hello, World!")
}
```

Generated C:

```c
/* Generated by go4c - do not edit */
#include "go4c_runtime.h"

void go_main(void) {
    fmt_Println(GoStringNew("Hello, World!"));
}

int main(int argc, char** argv) {
    go_main();
    return 0;
}
```

### Method Receivers

```go
type Person struct { Name string; Age int }
func (p Person) Greet() string { return p.Name }
```

Generated C:

```c
typedef struct Person {
    GoString Name;
    GoInt Age;
} Person;

GoString Person_Greet(Person* p) {
    return p->Name;
}
```

### Goroutine Stub

```go
func worker() {}
func main() {
    go worker()
}
```

Generated C:

```c
/* goroutine: worker() */
worker();
```

### Slice Literal

```go
s := []int{1, 2, 3}
```

Generated C:

```c
GoSlice s = /* GoSlice */ (GoSlice){(GoInt[]){1, 2, 3}, 3, 3};
```

### Map Declaration

```go
m := map[string]int{"a": 1}
```

Generated C:

```c
GoMap* m = GoMapNew();
```

### strings Package

```go
import "strings"
s := strings.ToUpper("hello")
```

Generated C:

```c
GoString s = GoStringsToUpper(GoStringNew("hello"));
```

### strconv Package

```go
import "strconv"
s := strconv.Itoa(42)
```

Generated C:

```c
GoString s = GoStrconvItoa(42);
```

### if / else

```go
func classify(x int) string {
    if x > 0 {
        return "positive"
    } else if x < 0 {
        return "negative"
    } else {
        return "zero"
    }
}
```

Generated C:

```c
GoString classify(GoInt x) {
    if ((x > 0)) {
        return GoStringNew("positive");
    } else if ((x < 0)) {
        return GoStringNew("negative");
    } else {
        return GoStringNew("zero");
    }
}
```

### for loop

```go
func sum(n int) int {
    total := 0
    for i := 1; i <= n; i++ {
        total = total + i
    }
    return total
}
```

Generated C:

```c
GoInt sum(GoInt n) {
    GoInt total = 0;
    for (GoInt i = 1; (i <= n); i++) {
        total = (total + i);
    }
    return total;
}
```

### Multiple return values

```go
func divide(a int, b int) (int, int) {
    return a / b, a % b
}
```

Generated C:

```c
typedef struct {
    GoInt v0;
    GoInt v1;
} divide_result;

divide_result divide(GoInt a, GoInt b) {
    return (/* multi_result */){(a / b), (a % b)};
}
```

### Pointers

```go
func increment(p *int) {
    *p = *p + 1
}

func main() {
    x := 42
    increment(&x)
}
```

Generated C:

```c
void increment(GoInt* p) {
    (*p) = ((*p) + 1);
}

void go_main(void) {
    GoInt x = 42;
    increment(&x);
}
```

## Limitations

The following Go features are **not yet supported** or only partially supported:

- **Goroutines and channels** — stubbed as synchronous calls; no real threading
- **Interfaces** — emitted as `void*`; no vtable dispatch
- **Closures / function literals** — emitted as a comment placeholder
- **`defer` statements** — not implemented
- **Named return values** — not implemented
- **Variadic functions** — only built-ins (`append`, `fmt.*`) are handled
- **Full `range` support** — strings and maps not supported in range
- **Composite struct literals** (`Point{X: 1}`) — emitted as best-effort C init
- **Reflection** — not supported
- **Generics** — not supported
- **`recover`** — no-op placeholder
- **Most of the standard library** — only selected packages are mapped

## Sponsors / Contributing / Extending

- WhatsApp +34 93 3900 538

### Repository Layout

```
go4c/
├── cmd/go4c/main.go              # CLI entry point
├── pkg/transpiler/
│   ├── transpiler.go             # Core transpiler
│   ├── transpiler_test.go        # Unit tests
│   └── integration_test.go       # Integration test (gcc compile + run)
└── runtime/
    ├── go4c_runtime.h            # C header
    └── go4c_runtime.c            # C implementations
```

### Adding a New Go → C Mapping

1. Add a test in `transpiler_test.go`.
2. In `transpiler.go`, find the appropriate `transpile*Call` function and add the case.
3. Add the C declaration to `runtime/go4c_runtime.h`.
4. Add the C implementation to `runtime/go4c_runtime.c`.
5. Run `go test ./...` — all tests should pass.

## License

MIT
