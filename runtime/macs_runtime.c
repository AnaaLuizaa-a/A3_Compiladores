#include "macs_runtime.h"
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

/* Estratégia didática de memória: strings transitórias pertencem a uma
 * arena simples. Cada alocação é registrada e liberada no fim do processo.
 * Evita dangling pointers quando uma função retorna string concatenada. */
typedef struct MacsAlloc {
    void *data;
    struct MacsAlloc *next;
} MacsAlloc;
static MacsAlloc *allocations = NULL;
static bool initialized = false;

static void macs_cleanup(void) {
    while (allocations) {
        MacsAlloc *next = allocations->next;
        free(allocations->data);
        free(allocations);
        allocations = next;
    }
}
void macs_runtime_init(void) {
    if (!initialized) {
        if (atexit(macs_cleanup) != 0) {
            fputs("MACSLang runtime: falha em atexit\n", stderr);
            exit(EXIT_FAILURE);
        }
#ifdef _WIN32
        // Literal C11 compilado em UTF-8 e terminal Windows na mesma codepage.
        // Se redirecionado para arquivo/pipe, os bytes UTF-8 são preservados.
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
#endif
        initialized = true;
    }
}
static void *macs_alloc(size_t bytes) {
    macs_runtime_init();
    void *data = malloc(bytes ? bytes : 1);
    MacsAlloc *node = malloc(sizeof(*node));
    if (!data || !node) {
        free(data); free(node);
        fputs("MACSLang runtime: memória insuficiente\n", stderr);
        exit(EXIT_FAILURE);
    }
    node->data = data;
    node->next = allocations;
    allocations = node;
    return data;
}
static void input_fail(const char *type) {
    fprintf(stderr, "MACSLang runtime: entrada inválida para %s\n", type);
    exit(EXIT_FAILURE);
}
/* Lê a linha inteira, inclusive espaços. Remove CR/LF de fim de linha. */
static char *read_line(void) {
    size_t cap = 64, size = 0;
    char *buffer = macs_alloc(cap);
    int c;
    while ((c = getchar()) != EOF && c != '\n') {
        if (size + 1 >= cap) {
            if (cap > SIZE_MAX / 2) input_fail("string");
            size_t newcap = cap * 2;
            /* Alocador em arena: buffer anterior é liberado no encerramento. */
            char *larger = macs_alloc(newcap);
            memcpy(larger, buffer, size);
            buffer = larger; cap = newcap;
        }
        buffer[size++] = (char)c;
    }
    if (c == EOF && size == 0) {
        fputs("MACSLang runtime: fim inesperado de entrada\n", stderr);
        exit(EXIT_FAILURE);
    }
    if (size > 0 && buffer[size - 1] == '\r') --size;
    buffer[size] = '\0';
    return buffer;
}
static char *skip_space(char *text) {
    while (isspace((unsigned char)*text)) ++text;
    return text;
}
static bool trailing_space_only(const char *text) {
    while (*text && isspace((unsigned char)*text)) ++text;
    return *text == '\0';
}
void macs_print_int(int64_t v) { printf("%" PRId64 "\n", v); }
void macs_print_float(double v) { printf("%.15g\n", v); }
void macs_print_char(char v) { printf("%c\n", v); }
void macs_print_bool(bool v) { puts(v ? "true" : "false"); }
void macs_print_string(const char *v) { puts(v ? v : ""); }

void macs_input_int(int64_t *target) {
    char *s = skip_space(read_line()), *end = NULL;
    errno = 0;
    long long value = strtoll(s, &end, 10);
    if (s == end || errno == ERANGE || !trailing_space_only(end)) input_fail("int");
    *target = (int64_t)value;
}
void macs_input_float(double *target) {
    char *s = skip_space(read_line()), *end = NULL;
    errno = 0;
    double value = strtod(s, &end);
    if (s == end || errno == ERANGE || !trailing_space_only(end)) input_fail("float");
    *target = value;
}
void macs_input_char(char *target) {
    const char *s = read_line();
    if (s[0] == '\0' || s[1] != '\0' || (unsigned char)s[0] >= 128) input_fail("char ASCII");
    *target = s[0];
}
void macs_input_bool(bool *target) {
    char *s = skip_space(read_line());
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    if (strcmp(s, "true") == 0 || strcmp(s, "1") == 0) *target = true;
    else if (strcmp(s, "false") == 0 || strcmp(s, "0") == 0) *target = false;
    else input_fail("bool (true, false, 1 ou 0)");
}
void macs_input_string(const char **target) { *target = read_line(); }
const char *macs_to_string_int(int64_t v) {
    char *buffer = macs_alloc(32);
    snprintf(buffer, 32, "%" PRId64, v);
    return buffer;
}
const char *macs_to_string_float(double v) {
    char *buffer = macs_alloc(64);
    snprintf(buffer, 64, "%.15g", v);
    return buffer;
}
const char *macs_to_string_char(char v) {
    char *buffer = macs_alloc(2);
    buffer[0] = v; buffer[1] = '\0';
    return buffer;
}
const char *macs_to_string_bool(bool v) { return v ? "true" : "false"; }
const char *macs_concat(const char *left, const char *right) {
    const size_t a = strlen(left), b = strlen(right);
    if (a > SIZE_MAX - b - 1) {
        fputs("MACSLang runtime: string muito grande\n", stderr);
        exit(EXIT_FAILURE);
    }
    char *result = macs_alloc(a + b + 1);
    memcpy(result, left, a);
    memcpy(result + a, right, b + 1);
    return result;
}
