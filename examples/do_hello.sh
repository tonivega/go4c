go run ../cmd/go4c hello.go
gcc -I../runtime hello.c ../runtime/go4c_runtime.c -lm -o hello 
