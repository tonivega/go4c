package main

import (
	"flag"
	"fmt"
	"os"
	"path/filepath"

	"github.com/tonivega/go4c/pkg/transpiler"
)

func main() {
	var (
		outputFile  string
		runtimePath string
		verbose     bool
	)

	flag.StringVar(&outputFile, "o", "", "output file (default: input filename with .c extension)")
	flag.StringVar(&runtimePath, "runtime", "runtime", "path to runtime directory")
	flag.BoolVar(&verbose, "verbose", false, "enable verbose output")

	flag.Usage = printUsage
	flag.Parse()

	args := flag.Args()
	if len(args) == 0 {
		printUsage()
		os.Exit(1)
	}

	inputFile := args[0]

	if outputFile == "" {
		base := filepath.Base(inputFile)
		ext := filepath.Ext(base)
		if ext != "" {
			base = base[:len(base)-len(ext)]
		}
		outputFile = base + ".c"
	}

	opts := transpiler.Options{
		Verbose:     verbose,
		RuntimePath: runtimePath,
		OutputFile:  outputFile,
	}

	if verbose {
		fmt.Printf("go4c: transpiling %s -> %s\n", inputFile, outputFile)
	}

	if err := transpiler.TranspileFile(inputFile, outputFile, opts); err != nil {
		fmt.Fprintf(os.Stderr, "go4c: error: %v\n", err)
		os.Exit(1)
	}

	fmt.Printf("go4c: successfully transpiled %s -> %s\n", inputFile, outputFile)
}

func printUsage() {
	fmt.Fprintf(os.Stderr, `go4c - Go to C transpiler

Usage:
  go4c [options] <input.go>

Options:
  -o <file>        Output file (default: input filename with .c extension)
  -runtime <path>  Path to the runtime directory (default: "runtime")
  -verbose         Enable verbose output

Examples:
  go4c hello.go
  go4c -o output.c hello.go
  go4c -runtime /usr/local/go4c/runtime -o hello.c hello.go

`)
}
