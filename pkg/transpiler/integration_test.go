package transpiler

import (
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"strings"
	"testing"
)

func TestIntegrationGCC(t *testing.T) {
	// Check gcc is available
	if _, err := exec.LookPath("gcc"); err != nil {
		t.Skip("gcc not available, skipping integration test")
	}

	// Find the project root's runtime directory using runtime.Caller
	_, thisFile, _, ok := runtime.Caller(0)
	if !ok {
		t.Fatal("could not determine test file path")
	}
	// thisFile is something like /app/go4c/pkg/transpiler/integration_test.go
	// Go up two directories to get to go4c/, then into runtime/
	pkgDir := filepath.Dir(thisFile)
	projectRoot := filepath.Join(pkgDir, "..", "..")
	runtimeDir := filepath.Join(projectRoot, "runtime")

	// Verify runtime files exist
	runtimeH := filepath.Join(runtimeDir, "go4c_runtime.h")
	runtimeC := filepath.Join(runtimeDir, "go4c_runtime.c")
	if _, err := os.Stat(runtimeH); os.IsNotExist(err) {
		t.Skipf("runtime header not found at %s, skipping", runtimeH)
	}
	if _, err := os.Stat(runtimeC); os.IsNotExist(err) {
		t.Skipf("runtime source not found at %s, skipping", runtimeC)
	}

	// Simple Go program to transpile
	goSrc := `package main

import "fmt"

func add(a int, b int) int {
	return a + b
}

func main() {
	result := add(3, 4)
	fmt.Println(result)
}
`

	// Transpile Go -> C
	tr := NewTranspiler(Options{})
	cCode, err := transpileSource(goSrc)
	if err != nil {
		t.Fatalf("transpilation failed: %v", err)
	}
	_ = tr

	// The generated C should include go4c_runtime.h (bare filename)
	if !strings.Contains(cCode, `#include "go4c_runtime.h"`) {
		t.Errorf("expected '#include \"go4c_runtime.h\"' in generated C, got:\n%s", cCode)
	}

	// Create a temp directory
	tmpDir, err := os.MkdirTemp("", "TestIntegrationGCC")
	if err != nil {
		t.Fatalf("could not create temp dir: %v", err)
	}
	defer os.RemoveAll(tmpDir)

	// Write the generated C file to tmpDir
	cFile := filepath.Join(tmpDir, "test.c")
	if err := os.WriteFile(cFile, []byte(cCode), 0644); err != nil {
		t.Fatalf("could not write C file: %v", err)
	}

	// Copy runtime files to tmpDir
	for _, fname := range []string{"go4c_runtime.h", "go4c_runtime.c"} {
		src := filepath.Join(runtimeDir, fname)
		dst := filepath.Join(tmpDir, fname)
		data, err := os.ReadFile(src)
		if err != nil {
			t.Fatalf("could not read runtime file %s: %v", fname, err)
		}
		if err := os.WriteFile(dst, data, 0644); err != nil {
			t.Fatalf("could not write runtime file %s to temp dir: %v", fname, err)
		}
	}

	// Compile: gcc test.c go4c_runtime.c -I. -o test_bin -lm
	outBin := filepath.Join(tmpDir, "test_bin")
	runtimeCSrc := filepath.Join(tmpDir, "go4c_runtime.c")
	cmd := exec.Command("gcc", cFile, runtimeCSrc, "-I", tmpDir, "-o", outBin, "-lm")
	cmd.Dir = tmpDir
	out, err := cmd.CombinedOutput()
	if err != nil {
		t.Fatalf("gcc compilation failed: %v\nOutput:\n%s\n\nGenerated C:\n%s", err, string(out), cCode)
	}

	// Run the compiled binary
	runCmd := exec.Command(outBin)
	runOut, err := runCmd.CombinedOutput()
	if err != nil {
		t.Fatalf("binary execution failed: %v\nOutput: %s", err, string(runOut))
	}

	// The output should contain 7 (3+4)
	if !strings.Contains(strings.TrimSpace(string(runOut)), "7") {
		t.Errorf("expected output to contain '7', got: %s", string(runOut))
	}
	t.Logf("Integration test passed. Binary output: %s", strings.TrimSpace(string(runOut)))
}
