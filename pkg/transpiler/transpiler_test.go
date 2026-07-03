package transpiler

import (
	"go/parser"
	"go/token"
	"strings"
	"testing"
)

func transpileSource(src string) (string, error) {
	fset := token.NewFileSet()
	file, err := parser.ParseFile(fset, "test.go", src, parser.ParseComments)
	if err != nil {
		return "", err
	}
	tr := NewTranspiler(Options{})
	return tr.Transpile(fset, file)
}

func TestSimpleVariableDeclaration(t *testing.T) {
	src := "package main\nfunc main() { x := 42 }"
	out, err := transpileSource(src)
	if err != nil {
		t.Errorf("unexpected error: %v", err)
		return
	}
	if out == "" {
		t.Errorf("expected non-empty output, got empty string")
	}
	if strings.Contains(out, "ERROR") {
		t.Errorf("output contains ERROR: %s", out)
	}
	if !strings.Contains(out, "42") {
		t.Errorf("expected output to contain '42', got: %s", out)
	}
}

func TestSimpleFunctionWithReturn(t *testing.T) {
	src := "package main\nfunc add(a int, b int) int { return a + b }"
	out, err := transpileSource(src)
	if err != nil {
		t.Errorf("unexpected error: %v", err)
		return
	}
	if out == "" {
		t.Errorf("expected non-empty output, got empty string")
	}
	if strings.Contains(out, "ERROR") {
		t.Errorf("output contains ERROR: %s", out)
	}
	if !strings.Contains(out, "add") {
		t.Errorf("expected output to contain function name 'add', got: %s", out)
	}
	if !strings.Contains(out, "return") {
		t.Errorf("expected output to contain 'return', got: %s", out)
	}
}

func TestFmtPrintlnCall(t *testing.T) {
	src := "package main\nimport \"fmt\"\nfunc main() { fmt.Println(\"hello\") }"
	out, err := transpileSource(src)
	if err != nil {
		t.Errorf("unexpected error: %v", err)
		return
	}
	if out == "" {
		t.Errorf("expected non-empty output, got empty string")
	}
	if strings.Contains(out, "ERROR") {
		t.Errorf("output contains ERROR: %s", out)
	}
	if !strings.Contains(out, "fmt_Println") {
		t.Errorf("expected output to contain 'fmt_Println', got: %s", out)
	}
	if !strings.Contains(out, "hello") {
		t.Errorf("expected output to contain 'hello', got: %s", out)
	}
}

func TestArithmeticExpression(t *testing.T) {
	src := "package main\nfunc main() { x := 1 + 2 }"
	out, err := transpileSource(src)
	if err != nil {
		t.Errorf("unexpected error: %v", err)
		return
	}
	if out == "" {
		t.Errorf("expected non-empty output, got empty string")
	}
	if strings.Contains(out, "ERROR") {
		t.Errorf("output contains ERROR: %s", out)
	}
	if !strings.Contains(out, "1") || !strings.Contains(out, "2") {
		t.Errorf("expected output to contain '1' and '2', got: %s", out)
	}
	if !strings.Contains(out, "+") {
		t.Errorf("expected output to contain '+', got: %s", out)
	}
}

func TestErrorCaseEmptySource(t *testing.T) {
	src := ""
	_, err := transpileSource(src)
	if err == nil {
		t.Errorf("expected error for empty source, got nil")
	}
}

func TestErrorCaseInvalidGoSource(t *testing.T) {
	src := "this is not valid go source !!!"
	_, err := transpileSource(src)
	if err == nil {
		t.Errorf("expected error for invalid Go source, got nil")
	}
}

func TestIfElseStatement(t *testing.T) {
	src := `package main
func main() {
	x := 10
	if x > 5 {
		x = 1
	} else {
		x = 2
	}
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "if (") {
		t.Errorf("expected 'if (' in output, got:\n%s", out)
	}
	if !strings.Contains(out, "} else {") {
		t.Errorf("expected '} else {' in output, got:\n%s", out)
	}
	if !strings.Contains(out, "10") {
		t.Errorf("expected '10' in output, got:\n%s", out)
	}
}

func TestForLoop(t *testing.T) {
	src := `package main
func main() {
	for i := 0; i < 10; i++ {
		_ = i
	}
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "for (") {
		t.Errorf("expected 'for (' in output, got:\n%s", out)
	}
	if !strings.Contains(out, "10") {
		t.Errorf("expected '10' in output, got:\n%s", out)
	}
}

func TestStructType(t *testing.T) {
	src := `package main
type Point struct {
	X int
	Y int
}
func main() {}
`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "Point") {
		t.Errorf("expected 'Point' in output, got:\n%s", out)
	}
	if !strings.Contains(out, "struct") {
		t.Errorf("expected 'struct' in output, got:\n%s", out)
	}
	if !strings.Contains(out, "GoInt") {
		t.Errorf("expected 'GoInt' in output, got:\n%s", out)
	}
}

func TestStringConcatenation(t *testing.T) {
	src := `package main
func main() {
	a := "hello"
	b := " world"
	c := a + b
	_ = c
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "GoStringConcat") {
		t.Errorf("expected 'GoStringConcat' in output, got:\n%s", out)
	}
}

func TestMultipleReturnValues(t *testing.T) {
	src := `package main
func divide(a int, b int) (int, int) {
	return a / b, a % b
}
func main() {}
`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "divide") {
		t.Errorf("expected 'divide' in output, got:\n%s", out)
	}
	if !strings.Contains(out, "divide_result") {
		t.Errorf("expected 'divide_result' struct in output, got:\n%s", out)
	}
}

func TestSwitchStatement(t *testing.T) {
	src := `package main
func main() {
	x := 2
	switch x {
	case 1:
		x = 10
	case 2:
		x = 20
	default:
		x = 0
	}
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "switch (") {
		t.Errorf("expected 'switch (' in output, got:\n%s", out)
	}
	if !strings.Contains(out, "case ") {
		t.Errorf("expected 'case ' in output, got:\n%s", out)
	}
	if !strings.Contains(out, "default:") {
		t.Errorf("expected 'default:' in output, got:\n%s", out)
	}
}

func TestPointerType(t *testing.T) {
	src := `package main
func main() {
    x := 42
    p := &x
    _ = p
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Errorf("unexpected error: %v", err)
		return
	}
	if !strings.Contains(out, "&x") {
		t.Errorf("expected address-of operator '&x' in output, got: %s", out)
	}
}

func TestNilLiteral(t *testing.T) {
	src := `package main
func main() {
    var p *int = nil
    _ = p
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Errorf("unexpected error: %v", err)
		return
	}
	if !strings.Contains(out, "NULL") {
		t.Errorf("expected 'NULL' in output for nil literal, got: %s", out)
	}
}

func TestFmtSprintf(t *testing.T) {
	src := `package main
import "fmt"
func main() {
    s := fmt.Sprintf("hello %d", 42)
    _ = s
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Errorf("unexpected error: %v", err)
		return
	}
	if !strings.Contains(out, "GoSprintf") {
		t.Errorf("expected 'GoSprintf' in output, got: %s", out)
	}
}

func TestSliceLiteral(t *testing.T) {
	src := `package main
func main() {
    s := []int{1, 2, 3}
    _ = s
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "GoSlice") && !strings.Contains(out, "{1, 2, 3}") {
		t.Errorf("expected GoSlice or array initialization with {1, 2, 3} in output, got:\n%s", out)
	}
}

func TestMethodReceiver(t *testing.T) {
	src := `package main
type Person struct { Name string; Age int }
func (p Person) Greet() string { return p.Name }
`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "Person_Greet") {
		t.Errorf("expected 'Person_Greet' in output, got:\n%s", out)
	}
	if !strings.Contains(out, "Person*") && !strings.Contains(out, "Person ") {
		t.Errorf("expected 'Person*' or 'Person ' in output, got:\n%s", out)
	}
}

func TestGoroutineStub(t *testing.T) {
	src := `package main
func worker() {}
func main() {
    go worker()
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "goroutine") {
		t.Errorf("expected 'goroutine' comment in output, got:\n%s", out)
	}
	if !strings.Contains(out, "worker()") {
		t.Errorf("expected 'worker()' call in output, got:\n%s", out)
	}
}

func TestStringsPackage(t *testing.T) {
	src := `package main
import "strings"
func main() {
    s := strings.ToUpper("hello")
    _ = s
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "GoStringsToUpper") {
		t.Errorf("expected 'GoStringsToUpper' in output, got:\n%s", out)
	}
}

func TestStrconvPackage(t *testing.T) {
	src := `package main
import "strconv"
func main() {
    s := strconv.Itoa(42)
    _ = s
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "GoStrconvItoa") {
		t.Errorf("expected 'GoStrconvItoa' in output, got:\n%s", out)
	}
}

func TestMapDeclaration(t *testing.T) {
	src := `package main
func main() {
    m := map[string]int{"a": 1}
    _ = m
}`
	out, err := transpileSource(src)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !strings.Contains(out, "GoMap") && !strings.Contains(out, "GoMapNew") {
		t.Errorf("expected 'GoMap' or 'GoMapNew' in output, got:\n%s", out)
	}
}
