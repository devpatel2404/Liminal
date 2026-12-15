#include <stdbool.h>

#ifndef DIAGNOSTIC_H
#define DIAGNOSTIC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "../general/character_list.h"
#include "../general/line_list.h"
#include <stdint.h>

#define ANSI_BLACK "\x1b[30m"
#define ANSI_RED "\x1b[31m"
#define ANSI_GREEN "\x1b[32m"
#define ANSI_YELLOW "\x1b[33m"
#define ANSI_BLUE "\x1b[34m"
#define ANSI_MAGENTA "\x1b[35m"
#define ANSI_CYAN "\x1b[36m"
#define ANSI_WHITE "\x1b[37m"

#define ANSI_BRIGHT_BLACK "\x1b[90m"
#define ANSI_BRIGHT_RED "\x1b[91m"
#define ANSI_BRIGHT_GREEN "\x1b[92m"
#define ANSI_BRIGHT_YELLOW "\x1b[93m"
#define ANSI_BRIGHT_BLUE "\x1b[94m"
#define ANSI_BRIGHT_MAGENTA "\x1b[95m"
#define ANSI_BRIGHT_CYAN "\x1b[96m"
#define ANSI_BRIGHT_WHITE "\x1b[97m"

#define ANSI_BOLD "\x1b[1m"
#define ANSI_UNDERLINE "\x1b[4m"

#define ANSI_RESET "\x1b[0m"

typedef enum DiagnosticType {
  LIMINAL_WARNING,
  LIMINAL_ERROR,
} DiagnosticType;

typedef struct {
  DiagnosticType type;
  const char *msg;
  uint32_t line_val;
  uint32_t r_start; // for redef if need for other errors change name
  uint32_t r_end;
  uint32_t start;
  uint32_t end; // if end == start || 0 then it means this singular element
} DiagnosticElement;

typedef struct {
  uint32_t start;
  uint32_t end;
  const char *label;
} DiagnosticSpan;

typedef struct {
  char *file_name;
  LineList *lines;
  char *buf;
  uint32_t buf_size;
  List *elements;
  uint32_t warning;
  uint32_t errors;
} Diagnostic; //  change this

typedef enum DiagnisticStaticCode {
  DIAGNOSTIC_REDEFINITION
} DiagnisticStaticCode;

// have something to define warning vs errors
void print_diag_element(ArenaAlloc *alloc, LineList *list, char *buf,
                        DiagnosticElement *element, char *fpath);
void print_diag_elements(ArenaAlloc *alloc, Diagnostic *diagnostic);
void make_diagnostic(ArenaAlloc *alloc, Diagnostic *diagnostic,
                     LineList *line_list, char *file_path,
                     uint32_t init_capacity);

void diag_insert(ArenaAlloc *alloc, Diagnostic *diagnostic,
                 DiagnosticElement *element);
void diag_emit(ArenaAlloc *alloc, Diagnostic *diagnostic, DiagnosticType type,
               const char *msg, uint32_t start, uint32_t end, uint32_t r_start,
               uint32_t r_end);
void diag_emit_static(ArenaAlloc *alloc, Diagnostic *diagnostic,
                      DiagnosticType type, DiagnisticStaticCode code,
                      uint32_t start, uint32_t end, uint32_t r_start,
                      uint32_t r_end);
DiagnosticElement *diag_make(ArenaAlloc *alloc, Diagnostic *diagnostic,
                             DiagnosticType type, const char *msg,
                             uint32_t start, uint32_t end, uint32_t r_start,
                             uint32_t r_end);

char *get_line_by_idx(ArenaAlloc *alloc, char *buf, LineList *line,
                      uint32_t idx, uint32_t *leading_whitespace);
void increment_based_on_type(Diagnostic *diagnostic, DiagnosticType type);
bool check_for_errors(Diagnostic *diagnostic);
const char *diag_type_str(DiagnosticType type);
const char *diag_type_str_formatted(DiagnosticType type);
char *make_pointer(ArenaAlloc *alloc, uint32_t line_digits, uint32_t col,
                   uint32_t size, uint32_t leading_whitespace);
void print_diag_stats(Diagnostic *diagnostic);

uint32_t line_digits(uint32_t line);
char *get_spaces(ArenaAlloc *alloc, uint32_t spaces);

void print_all_lines(ArenaAlloc *alloc, Diagnostic *diagnostic);

#ifdef __cplusplus
}
#endif

#endif
