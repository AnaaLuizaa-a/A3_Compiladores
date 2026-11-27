#ifndef MACS_RUNTIME_H
#define MACS_RUNTIME_H

/* API do tempo de execução da MACSLang: dependências C11, sem C++.
 * O backend gera chamadas a estas funções a partir dos tipos já verificados. */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

void macs_runtime_init(void);

void macs_print_int(int64_t value);
void macs_print_float(double value);
void macs_print_char(char value);
void macs_print_bool(bool value);
void macs_print_string(const char *value);

void macs_input_int(int64_t *target);
void macs_input_float(double *target);
void macs_input_char(char *target);
void macs_input_bool(bool *target);
void macs_input_string(const char **target);

const char *macs_to_string_int(int64_t value);
const char *macs_to_string_float(double value);
const char *macs_to_string_char(char value);
const char *macs_to_string_bool(bool value);
const char *macs_concat(const char *left, const char *right);
#endif
