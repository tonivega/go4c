#ifndef GO4C_RUNTIME_H
#define GO4C_RUNTIME_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include <ctype.h>
#include <math.h>

/* -------------------------------------------------------------------------
 * Go primitive type mappings
 * ---------------------------------------------------------------------- */
typedef int64_t   GoInt;
typedef uint64_t  GoUint;
typedef int32_t   GoInt32;
typedef uint32_t  GoUint32;
typedef int64_t   GoInt64;
typedef uint64_t  GoUint64;
typedef float     GoFloat32;
typedef double    GoFloat64;
typedef double    GoFloat;
typedef bool      GoBool;
typedef uint8_t   GoByte;
typedef int32_t   GoRune;

/* -------------------------------------------------------------------------
 * GoString — heap-allocated immutable string
 * ---------------------------------------------------------------------- */
typedef struct {
    char*  data;
    size_t len;
    size_t cap;
} GoString;

/* -------------------------------------------------------------------------
 * GoSlice — dynamic array
 * ---------------------------------------------------------------------- */
typedef struct {
    void*  data;
    size_t len;
    size_t cap;
} GoSlice;

/* -------------------------------------------------------------------------
 * GoError — error type
 * ---------------------------------------------------------------------- */
typedef struct {
    char* msg;
    int   is_nil;
} GoError;

/* -------------------------------------------------------------------------
 * GoMap — hash map
 * ---------------------------------------------------------------------- */
typedef struct GoMapEntry {
    GoString           key;
    void*              value;
    struct GoMapEntry* next;
} GoMapEntry;

typedef struct {
    GoMapEntry** buckets;
    GoInt        size;
    GoInt        capacity;
} GoMap;

/* -------------------------------------------------------------------------
 * GoInterface — type-erased value pair
 * ---------------------------------------------------------------------- */
typedef struct {
    void* data;
    void* type_info;
} GoInterface_t;

/* Keep GoInterface as void* for backward compatibility with simpler casts */
typedef void* GoInterface;

/* -------------------------------------------------------------------------
 * Constants / sentinel values
 * ---------------------------------------------------------------------- */
#define GoNil   NULL
#define GoTrue  true
#define GoFalse false

/* -------------------------------------------------------------------------
 * Slice helper macros
 * ---------------------------------------------------------------------- */
#define GO_SLICE_LEN(s)           ((int)(s).len)
#define GO_SLICE_CAP(s)           ((int)(s).cap)
#define GO_SLICE_GET(type, s, i)  (((type*)(s).data)[i])

/* -------------------------------------------------------------------------
 * Multiple-return helpers
 * ---------------------------------------------------------------------- */
#define DEFINE_RESULT2(name, T0, T1) \
    typedef struct { T0 v0; T1 v1; } name##_result;

#define DEFINE_RESULT3(name, T0, T1, T2) \
    typedef struct { T0 v0; T1 v1; T2 v2; } name##_result;

/* -------------------------------------------------------------------------
 * Panic / recover support
 * ---------------------------------------------------------------------- */
#define GoPanic(msg) do { fprintf(stderr, "panic: %s\n", (msg)); exit(1); } while(0)

/* -------------------------------------------------------------------------
 * GoString utility functions
 * ---------------------------------------------------------------------- */
GoString GoStringNew(const char* s);
GoString GoStringConcat(GoString a, GoString b);
void     GoStringFree(GoString s);
int      GoStringLen(GoString s);
bool     GoStringEqual(GoString a, GoString b);
void     GoStringPrint(GoString s);

/* -------------------------------------------------------------------------
 * GoSlice utility functions
 * ---------------------------------------------------------------------- */
GoSlice GoSliceNew(size_t elem_size, size_t len, size_t cap);
GoSlice GoSliceAppend(GoSlice s, void* elem, size_t elem_size);
void    GoSliceFree(GoSlice s);

/* -------------------------------------------------------------------------
 * Typed slice append helpers
 * ---------------------------------------------------------------------- */
GoSlice  GoSliceAppend_int(GoSlice s, GoInt val);
GoSlice  GoSliceAppend_string(GoSlice s, GoString val);
GoInt    GoSliceLen(GoSlice s);
GoInt    GoSliceCap(GoSlice s);
GoInt    GoSliceGetInt(GoSlice s, GoInt idx);
GoString GoSliceGetString(GoSlice s, GoInt idx);

/* -------------------------------------------------------------------------
 * GoSlice set helpers
 * ---------------------------------------------------------------------- */
void GoSliceSetInt(GoSlice* s, GoInt idx, GoInt val);
void GoSliceSetString(GoSlice* s, GoInt idx, GoString val);

/* -------------------------------------------------------------------------
 * go_sprintf — sprintf wrapper returning GoString
 * ---------------------------------------------------------------------- */
GoString go_sprintf(const char* fmt, ...);

/* -------------------------------------------------------------------------
 * go_string_concat — concatenate N GoStrings
 * ---------------------------------------------------------------------- */
GoString go_string_concat(int n, ...);

/* -------------------------------------------------------------------------
 * go_slice_make — typed slice allocation helper
 * ---------------------------------------------------------------------- */
GoSlice go_slice_make(size_t elem_size, int len, int cap);

/* -------------------------------------------------------------------------
 * fmt package stubs
 * ---------------------------------------------------------------------- */
void     fmt_Println(GoString s);
void     fmt_Printf(const char* fmt, ...);
void     fmt_Print(GoString s);
GoString fmt_Sprintf(const char* fmt, ...);

/* -------------------------------------------------------------------------
 * fmt extras (go4c mapped names)
 * ---------------------------------------------------------------------- */
GoString GoSprintf(const char* fmt, ...);
void     GoPrintf(const char* fmt, ...);
GoError  GoErrorf(const char* fmt, ...);

/* -------------------------------------------------------------------------
 * os package stubs
 * ---------------------------------------------------------------------- */
void     os_Exit(int code);
GoString os_Getenv(const char* name);

/* -------------------------------------------------------------------------
 * GoMap functions
 * ---------------------------------------------------------------------- */
GoMap*   GoMapNew(void);
void     GoMapFree(GoMap* m);
void     GoMapSetInt(GoMap* m, GoString key, GoInt val);
GoInt    GoMapGetInt(GoMap* m, GoString key);
void     GoMapSetString(GoMap* m, GoString key, GoString val);
GoString GoMapGetString(GoMap* m, GoString key);

/* -------------------------------------------------------------------------
 * strings package
 * ---------------------------------------------------------------------- */
GoBool   GoStringsContains(GoString s, GoString substr);
GoString GoStringsToUpper(GoString s);
GoString GoStringsToLower(GoString s);
GoString GoStringsTrimSpace(GoString s);
GoBool   GoStringsHasPrefix(GoString s, GoString prefix);
GoBool   GoStringsHasSuffix(GoString s, GoString suffix);

/* -------------------------------------------------------------------------
 * strconv package
 * ---------------------------------------------------------------------- */
GoString GoStrconvItoa(GoInt n);
GoInt    GoStrconvAtoi(GoString s);

/* -------------------------------------------------------------------------
 * math package helpers
 * ---------------------------------------------------------------------- */
GoFloat  GoMathAbs(GoFloat x);
GoFloat  GoMathSqrt(GoFloat x);
GoFloat  GoMathMax(GoFloat a, GoFloat b);
GoFloat  GoMathMin(GoFloat a, GoFloat b);

/* -------------------------------------------------------------------------
 * os package extras
 * ---------------------------------------------------------------------- */
void     GoOsExit(GoInt code);
GoString GoOsArgs_get(GoInt idx);
GoSlice  GoOsArgs(void);


void fmt_Println_int(GoInt n);
void fmt_Println_float(GoFloat64 f);
void fmt_Println_bool(GoBool b);
#endif /* GO4C_RUNTIME_H */
