#include "go4c_runtime.h"

/* =========================================================================
 * GoString implementations
 * ====================================================================== */

GoString GoStringNew(const char* s) {
    GoString gs;
    if (s == NULL) {
        gs.data = NULL;
        gs.len  = 0;
        gs.cap  = 0;
        return gs;
    }
    size_t n = strlen(s);
    gs.data = (char*)malloc(n + 1);
    if (gs.data == NULL) {
        GoPanic("GoStringNew: malloc failed");
    }
    memcpy(gs.data, s, n + 1);
    gs.len = n;
    gs.cap = n;
    return gs;
}

GoString GoStringConcat(GoString a, GoString b) {
    GoString gs;
    size_t total = a.len + b.len;
    gs.data = (char*)malloc(total + 1);
    if (gs.data == NULL) {
        GoPanic("GoStringConcat: malloc failed");
    }
    if (a.len > 0 && a.data != NULL) {
        memcpy(gs.data, a.data, a.len);
    }
    if (b.len > 0 && b.data != NULL) {
        memcpy(gs.data + a.len, b.data, b.len);
    }
    gs.data[total] = '\0';
    gs.len = total;
    gs.cap = total;
    return gs;
}

void GoStringFree(GoString s) {
    if (s.data != NULL) {
        free(s.data);
    }
}

int GoStringLen(GoString s) {
    return (int)s.len;
}

bool GoStringEqual(GoString a, GoString b) {
    if (a.len != b.len) return false;
    if (a.data == NULL && b.data == NULL) return true;
    if (a.data == NULL || b.data == NULL) return false;
    return memcmp(a.data, b.data, a.len) == 0;
}

void GoStringPrint(GoString s) {
    printf("%.*s", (int)s.len, s.data);
}

/* =========================================================================
 * go_sprintf — sprintf returning a GoString
 * ====================================================================== */

GoString go_sprintf(const char* fmt, ...) {
    va_list args, args_copy;
    va_start(args, fmt);
    va_copy(args_copy, args);

    int needed = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    GoString gs;
    if (needed < 0) {
        gs.data = NULL;
        gs.len  = 0;
        gs.cap  = 0;
        va_end(args_copy);
        return gs;
    }

    gs.data = (char*)malloc((size_t)needed + 1);
    if (gs.data == NULL) {
        GoPanic("go_sprintf: malloc failed");
    }
    vsnprintf(gs.data, (size_t)needed + 1, fmt, args_copy);
    va_end(args_copy);
    gs.len = (size_t)needed;
    gs.cap = (size_t)needed;
    return gs;
}

/* =========================================================================
 * go_string_concat — concatenate n GoStrings passed as varargs
 * ====================================================================== */

GoString go_string_concat(int n, ...) {
    va_list args;
    va_start(args, n);

    size_t total = 0;
    GoString* parts = (GoString*)malloc((size_t)n * sizeof(GoString));
    if (parts == NULL) {
        GoPanic("go_string_concat: malloc failed");
    }
    for (int i = 0; i < n; i++) {
        parts[i] = va_arg(args, GoString);
        total += parts[i].len;
    }
    va_end(args);

    GoString result;
    result.data = (char*)malloc(total + 1);
    if (result.data == NULL) {
        free(parts);
        GoPanic("go_string_concat: malloc failed for result");
    }
    size_t offset = 0;
    for (int i = 0; i < n; i++) {
        if (parts[i].len > 0 && parts[i].data != NULL) {
            memcpy(result.data + offset, parts[i].data, parts[i].len);
            offset += parts[i].len;
        }
    }
    result.data[total] = '\0';
    result.len = total;
    result.cap = total;
    free(parts);
    return result;
}

/* =========================================================================
 * go_slice_make — allocate a typed slice
 * ====================================================================== */

GoSlice go_slice_make(size_t elem_size, int len, int cap) {
    GoSlice sl;
    if (cap < len) cap = len;
    if (cap == 0) cap = 1;
    sl.data = malloc(elem_size * (size_t)cap);
    if (sl.data == NULL) {
        GoPanic("go_slice_make: malloc failed");
    }
    memset(sl.data, 0, elem_size * (size_t)len);
    sl.len = (size_t)len;
    sl.cap = (size_t)cap;
    return sl;
}

/* =========================================================================
 * GoSlice implementations
 * ====================================================================== */

GoSlice GoSliceNew(size_t elem_size, size_t len, size_t cap) {
    GoSlice sl;
    if (cap == 0) cap = 1;
    sl.data = malloc(elem_size * cap);
    if (sl.data == NULL) {
        GoPanic("GoSliceNew: malloc failed");
    }
    sl.len = len;
    sl.cap = cap;
    return sl;
}

GoSlice GoSliceAppend(GoSlice s, void* elem, size_t elem_size) {
    if (s.len >= s.cap) {
        size_t new_cap = s.cap * 2;
        if (new_cap == 0) new_cap = 1;
        void* new_data = realloc(s.data, elem_size * new_cap);
        if (new_data == NULL) {
            GoPanic("GoSliceAppend: realloc failed");
        }
        s.data = new_data;
        s.cap  = new_cap;
    }
    memcpy((char*)s.data + s.len * elem_size, elem, elem_size);
    s.len++;
    return s;
}

void GoSliceFree(GoSlice s) {
    if (s.data != NULL) {
        free(s.data);
    }
}

/* =========================================================================
 * Typed slice append helpers
 * ====================================================================== */

GoSlice GoSliceAppend_int(GoSlice s, GoInt val) {
    if (s.len >= s.cap) {
        GoInt new_cap = (GoInt)s.cap == 0 ? 4 : (GoInt)s.cap * 2;
        void* new_data = realloc(s.data, (size_t)(new_cap * (GoInt)sizeof(GoInt)));
        if (new_data == NULL) {
            GoPanic("GoSliceAppend_int: realloc failed");
        }
        s.data = new_data;
        s.cap = (size_t)new_cap;
    }
    ((GoInt*)s.data)[s.len] = val;
    s.len++;
    return s;
}

GoSlice GoSliceAppend_string(GoSlice s, GoString val) {
    if (s.len >= s.cap) {
        GoInt new_cap = (GoInt)s.cap == 0 ? 4 : (GoInt)s.cap * 2;
        void* new_data = realloc(s.data, (size_t)(new_cap * (GoInt)sizeof(GoString)));
        if (new_data == NULL) {
            GoPanic("GoSliceAppend_string: realloc failed");
        }
        s.data = new_data;
        s.cap = (size_t)new_cap;
    }
    ((GoString*)s.data)[s.len] = val;
    s.len++;
    return s;
}

GoInt GoSliceLen(GoSlice s) { return (GoInt)s.len; }
GoInt GoSliceCap(GoSlice s) { return (GoInt)s.cap; }

GoInt GoSliceGetInt(GoSlice s, GoInt idx) {
    return ((GoInt*)s.data)[idx];
}

GoString GoSliceGetString(GoSlice s, GoInt idx) {
    return ((GoString*)s.data)[idx];
}

void GoSliceSetInt(GoSlice* s, GoInt idx, GoInt val) {
    ((GoInt*)s->data)[idx] = val;
}

void GoSliceSetString(GoSlice* s, GoInt idx, GoString val) {
    ((GoString*)s->data)[idx] = val;
}

/* =========================================================================
 * fmt package implementations
 * ====================================================================== */

void fmt_Println(GoString s) {
    printf("%.*s\n", (int)s.len, s.data);
}

void fmt_Printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
}

void fmt_Print(GoString s) {
    printf("%.*s", (int)s.len, s.data);
}

GoString fmt_Sprintf(const char* fmt, ...) {
    va_list args, args_copy;
    va_start(args, fmt);
    va_copy(args_copy, args);

    int needed = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    GoString gs;
    if (needed < 0) {
        gs.data = NULL;
        gs.len  = 0;
        gs.cap  = 0;
        va_end(args_copy);
        return gs;
    }

    gs.data = (char*)malloc((size_t)needed + 1);
    if (gs.data == NULL) {
        GoPanic("fmt_Sprintf: malloc failed");
    }
    vsnprintf(gs.data, (size_t)needed + 1, fmt, args_copy);
    va_end(args_copy);

    gs.len = (size_t)needed;
    gs.cap = (size_t)needed;
    return gs;
}

/* =========================================================================
 * fmt extras — go4c mapped names
 * ====================================================================== */

GoString GoSprintf(const char* fmt, ...) {
    va_list args, args_copy;
    va_start(args, fmt);
    va_copy(args_copy, args);

    int needed = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    GoString gs;
    if (needed < 0) {
        gs.data = NULL;
        gs.len  = 0;
        gs.cap  = 0;
        va_end(args_copy);
        return gs;
    }

    gs.data = (char*)malloc((size_t)needed + 1);
    if (gs.data == NULL) {
        GoPanic("GoSprintf: malloc failed");
    }
    vsnprintf(gs.data, (size_t)needed + 1, fmt, args_copy);
    va_end(args_copy);
    gs.len = (size_t)needed;
    gs.cap = (size_t)needed;
    return gs;
}

void GoPrintf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
}

GoError GoErrorf(const char* fmt, ...) {
    va_list args, args_copy;
    va_start(args, fmt);
    va_copy(args_copy, args);

    int needed = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    char* buf = NULL;
    if (needed >= 0) {
        buf = (char*)malloc((size_t)(needed + 1));
        if (buf == NULL) {
            GoPanic("GoErrorf: malloc failed");
        }
        vsnprintf(buf, (size_t)(needed + 1), fmt, args_copy);
    }
    va_end(args_copy);

    GoError e;
    e.msg    = buf;
    e.is_nil = 0;
    return e;
}

/* =========================================================================
 * os package implementations
 * ====================================================================== */

void os_Exit(int code) {
    exit(code);
}

GoString os_Getenv(const char* name) {
    const char* val = getenv(name);
    if (val == NULL) {
        return GoStringNew("");
    }
    return GoStringNew(val);
}

/* =========================================================================
 * GoMap implementations
 * ====================================================================== */

/* djb2 hash for a string */
static unsigned long go_map_hash(GoString key) {
    unsigned long hash = 5381;
    if (key.data == NULL) return hash;
    for (size_t i = 0; i < key.len; i++) {
        hash = ((hash << 5) + hash) + (unsigned char)key.data[i];
    }
    return hash;
}

#define GOMAP_DEFAULT_CAPACITY 16

GoMap* GoMapNew(void) {
    GoMap* m = (GoMap*)malloc(sizeof(GoMap));
    if (m == NULL) {
        GoPanic("GoMapNew: malloc failed");
    }
    m->capacity = GOMAP_DEFAULT_CAPACITY;
    m->size = 0;
    m->buckets = (GoMapEntry**)calloc((size_t)m->capacity, sizeof(GoMapEntry*));
    if (m->buckets == NULL) {
        free(m);
        GoPanic("GoMapNew: calloc failed");
    }
    return m;
}

void GoMapFree(GoMap* m) {
    if (m == NULL) return;
    for (GoInt i = 0; i < m->capacity; i++) {
        GoMapEntry* e = m->buckets[i];
        while (e != NULL) {
            GoMapEntry* next = e->next;
            free(e->value);
            free(e);
            e = next;
        }
    }
    free(m->buckets);
    free(m);
}

static GoMapEntry* go_map_find(GoMap* m, GoString key) {
    unsigned long h = go_map_hash(key) % (unsigned long)m->capacity;
    GoMapEntry* e = m->buckets[h];
    while (e != NULL) {
        if (GoStringEqual(e->key, key)) return e;
        e = e->next;
    }
    return NULL;
}

void GoMapSetInt(GoMap* m, GoString key, GoInt val) {
    if (m == NULL) return;
    unsigned long h = go_map_hash(key) % (unsigned long)m->capacity;
    GoMapEntry* e = go_map_find(m, key);
    if (e != NULL) {
        *(GoInt*)e->value = val;
        return;
    }
    e = (GoMapEntry*)malloc(sizeof(GoMapEntry));
    if (e == NULL) GoPanic("GoMapSetInt: malloc failed");
    e->key = key;
    e->value = malloc(sizeof(GoInt));
    if (e->value == NULL) GoPanic("GoMapSetInt: malloc value failed");
    *(GoInt*)e->value = val;
    e->next = m->buckets[h];
    m->buckets[h] = e;
    m->size++;
}

GoInt GoMapGetInt(GoMap* m, GoString key) {
    if (m == NULL) return 0;
    GoMapEntry* e = go_map_find(m, key);
    if (e == NULL) return 0;
    return *(GoInt*)e->value;
}

void GoMapSetString(GoMap* m, GoString key, GoString val) {
    if (m == NULL) return;
    unsigned long h = go_map_hash(key) % (unsigned long)m->capacity;
    GoMapEntry* e = go_map_find(m, key);
    if (e != NULL) {
        *(GoString*)e->value = val;
        return;
    }
    e = (GoMapEntry*)malloc(sizeof(GoMapEntry));
    if (e == NULL) GoPanic("GoMapSetString: malloc failed");
    e->key = key;
    e->value = malloc(sizeof(GoString));
    if (e->value == NULL) GoPanic("GoMapSetString: malloc value failed");
    *(GoString*)e->value = val;
    e->next = m->buckets[h];
    m->buckets[h] = e;
    m->size++;
}

GoString GoMapGetString(GoMap* m, GoString key) {
    if (m == NULL) return GoStringNew("");
    GoMapEntry* e = go_map_find(m, key);
    if (e == NULL) return GoStringNew("");
    return *(GoString*)e->value;
}

/* =========================================================================
 * strings package implementations
 * ====================================================================== */

GoBool GoStringsContains(GoString s, GoString substr) {
    if (substr.len == 0) return true;
    if (s.len == 0) return false;
    if (s.data == NULL || substr.data == NULL) return false;
    /* Use memmem-like search */
    if (substr.len > s.len) return false;
    for (size_t i = 0; i <= s.len - substr.len; i++) {
        if (memcmp(s.data + i, substr.data, substr.len) == 0) return true;
    }
    return false;
}

GoString GoStringsToUpper(GoString s) {
    if (s.data == NULL || s.len == 0) return GoStringNew("");
    char* buf = (char*)malloc(s.len + 1);
    if (buf == NULL) GoPanic("GoStringsToUpper: malloc failed");
    for (size_t i = 0; i < s.len; i++) {
        buf[i] = (char)toupper((unsigned char)s.data[i]);
    }
    buf[s.len] = '\0';
    GoString result;
    result.data = buf;
    result.len = s.len;
    result.cap = s.len;
    return result;
}

GoString GoStringsToLower(GoString s) {
    if (s.data == NULL || s.len == 0) return GoStringNew("");
    char* buf = (char*)malloc(s.len + 1);
    if (buf == NULL) GoPanic("GoStringsToLower: malloc failed");
    for (size_t i = 0; i < s.len; i++) {
        buf[i] = (char)tolower((unsigned char)s.data[i]);
    }
    buf[s.len] = '\0';
    GoString result;
    result.data = buf;
    result.len = s.len;
    result.cap = s.len;
    return result;
}

GoString GoStringsTrimSpace(GoString s) {
    if (s.data == NULL || s.len == 0) return GoStringNew("");
    size_t start = 0;
    while (start < s.len && isspace((unsigned char)s.data[start])) start++;
    size_t end = s.len;
    while (end > start && isspace((unsigned char)s.data[end - 1])) end--;
    size_t newlen = end - start;
    char* buf = (char*)malloc(newlen + 1);
    if (buf == NULL) GoPanic("GoStringsTrimSpace: malloc failed");
    memcpy(buf, s.data + start, newlen);
    buf[newlen] = '\0';
    GoString result;
    result.data = buf;
    result.len = newlen;
    result.cap = newlen;
    return result;
}

GoBool GoStringsHasPrefix(GoString s, GoString prefix) {
    if (prefix.len == 0) return true;
    if (s.len < prefix.len) return false;
    if (s.data == NULL || prefix.data == NULL) return false;
    return memcmp(s.data, prefix.data, prefix.len) == 0;
}

GoBool GoStringsHasSuffix(GoString s, GoString suffix) {
    if (suffix.len == 0) return true;
    if (s.len < suffix.len) return false;
    if (s.data == NULL || suffix.data == NULL) return false;
    return memcmp(s.data + s.len - suffix.len, suffix.data, suffix.len) == 0;
}

/* =========================================================================
 * strconv package implementations
 * ====================================================================== */

GoString GoStrconvItoa(GoInt n) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%lld", (long long)n);
    return GoStringNew(buf);
}

GoInt GoStrconvAtoi(GoString s) {
    if (s.data == NULL || s.len == 0) return 0;
    /* atoi requires null-terminated string — GoString is null-terminated */
    return (GoInt)atoi(s.data);
}

/* =========================================================================
 * math package helpers
 * ====================================================================== */

GoFloat GoMathAbs(GoFloat x)          { return fabs(x); }
GoFloat GoMathSqrt(GoFloat x)         { return sqrt(x); }
GoFloat GoMathMax(GoFloat a, GoFloat b) { return fmax(a, b); }
GoFloat GoMathMin(GoFloat a, GoFloat b) { return fmin(a, b); }

/* =========================================================================
 * os package extras
 * ====================================================================== */

void GoOsExit(GoInt code) {
    exit((int)code);
}

/* Global argv storage for GoOsArgs */
static int    _go4c_argc = 0;
static char** _go4c_argv = NULL;

/* Call this from main() if you want os.Args to work */
void GoOsArgsInit(int argc, char** argv) {
    _go4c_argc = argc;
    _go4c_argv = argv;
}

GoString GoOsArgs_get(GoInt idx) {
    if (_go4c_argv == NULL || idx < 0 || idx >= _go4c_argc) {
        return GoStringNew("");
    }
    return GoStringNew(_go4c_argv[(int)idx]);
}

GoSlice GoOsArgs(void) {
    GoSlice sl = GoSliceNew(sizeof(GoString), (size_t)_go4c_argc, (size_t)_go4c_argc > 0 ? (size_t)_go4c_argc : 1);
    for (int i = 0; i < _go4c_argc; i++) {
        ((GoString*)sl.data)[i] = GoStringNew(_go4c_argv[i]);
    }
    return sl;
}


void fmt_Println_int(GoInt v) {
    printf("%lld\n", (long long)v);
}


void fmt_Println_float(GoFloat64 v) {
    printf("%g\n", v);
}


void fmt_Println_bool(GoBool v) {
    printf("%s\n", v ? "true" : "false");
}
