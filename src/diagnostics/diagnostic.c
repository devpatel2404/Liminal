#include "./diagnostic.h"
#include <_stdlib.h>
#include <alloca.h>
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// multiple lines etc need to really work on this
void print_diag_element(ArenaAlloc *alloc, LineList *list, char *buf,
                        DiagnosticElement *element, char *fpath) {
  if (!element) {
    return;
  }

  const char *get_type = diag_type_str_formatted(element->type);
  if (element->r_start != LIMINAL_INVALID_POSITION) {
    uint32_t extra;
    uint32_t line = element->line_val;
    uint32_t line_digit = line_digits(line);
    uint32_t line_start = get_start_by_idx(list, line);
    uint32_t col = element->start - line_start;
    char *line_str = get_line_by_idx(alloc, buf, list, line, &extra);

    uint32_t r_extra;
    uint32_t r_line = get_line_by_offset(list, element->r_start);
    uint32_t r_line_start = get_start_by_idx(list, r_line);
    uint32_t r_line_digit = line_digits(r_line);
    uint32_t r_col = element->r_start - r_line_start;
    char *r_line_str = get_line_by_idx(alloc, buf, list, r_line, &r_extra);

    uint32_t tilda_sz = (element->start == element->end)
                            ? 0
                            : element->end - element->start - 1;
    uint32_t r_tilda_sz = (element->r_start == element->r_end)
                              ? 0
                              : element->r_end - element->r_start - 1;
    uint32_t max_line_digit =
        (line_digit > r_line_digit) ? line_digit : r_line_digit;
    char *ptr = make_pointer(alloc, max_line_digit, col, tilda_sz, extra);
    char *r_ptr =
        make_pointer(alloc, max_line_digit, r_col, r_tilda_sz, r_extra);

    printf("%s:%d:%d %s: %s.\n", fpath, line + 1, col, get_type, element->msg);
    printf("Previous Definition.\n");
    printf("\t%s%d | %s\n", get_spaces(alloc, max_line_digit - r_line_digit),
           r_line + 1, r_line_str);
    printf("%s\n", r_ptr);
    printf("New Definition.\n");
    printf("\t%s%d | %s\n", get_spaces(alloc, max_line_digit - line_digit),
           line + 1, line_str);
    printf("%s\n", ptr);
  } else {
    uint32_t extra;
    uint32_t line = element->line_val;
    uint32_t line_start = get_start_by_idx(list, line);
    uint32_t col = element->start - line_start;
    char *line_str = get_line_by_idx(alloc, buf, list, line, &extra);
    char *ptr = make_pointer(alloc, line_digits(line), col,
                             element->end - element->start, extra);

    printf("%s:%d:%d %s: %s.\n", fpath, line + 1, col, get_type, element->msg);
    printf("\t%d | %s\n", line + 1, line_str);
    printf("%s\n", ptr);
  }

  return;

  ArenaAlloc *c;
  c = arena_malloc(alloc, sizeof(ArenaAlloc));

  if (c) {
    printf("");
  }
}

// warning and then errors? first come first print
void print_diag_elements(ArenaAlloc *alloc, Diagnostic *diagnostic) {
  if (!diagnostic || !diagnostic->elements) {
    return;
  }

  if (diagnostic->elements->size == 0) {
    return;
  }

  for (size_t idx = 0; idx < diagnostic->elements->size; idx++) {
    DiagnosticElement *elem = get_item(diagnostic->elements, idx);
    print_diag_element(alloc, diagnostic->lines, diagnostic->buf, elem,
                       diagnostic->file_name);
  }

  return;
}

void make_diagnostic(ArenaAlloc *alloc, Diagnostic *diagnostic,
                     LineList *line_list, char *file_path,
                     uint32_t init_capacity) {
  if (!diagnostic) {
    return;
  }

  char *path = realpath(file_path, NULL); // make this more compatible
  size_t path_size = strlen(path) + 1;
  char *absolute_path = arena_malloc(alloc, sizeof(char) * path_size);
  strcpy(absolute_path, path);
  absolute_path[path_size] = '\0';
  free(path);

  diagnostic->errors = 0;
  diagnostic->warning = 0;
  diagnostic->lines = line_list;
  diagnostic->file_name = absolute_path;
  diagnostic->elements = arena_malloc(alloc, sizeof(List));
  make_list(alloc, diagnostic->elements, init_capacity);
}

void diag_insert(ArenaAlloc *alloc, Diagnostic *diagnostic,
                 DiagnosticElement *element) {
  if (!diagnostic || !diagnostic->elements) {
    return;
  }

  increment_based_on_type(diagnostic, element->type);
  insert_item(alloc, diagnostic->elements, element);
}

void diag_emit(ArenaAlloc *alloc, Diagnostic *diagnostic, DiagnosticType type,
               const char *msg, uint32_t start, uint32_t end, uint32_t r_start,
               uint32_t r_end) {
  if (!diagnostic) {
    return;
  }

  DiagnosticElement *elem =
      diag_make(alloc, diagnostic, type, msg, start, end, r_start, r_end);
  diag_insert(alloc, diagnostic, elem);
}

DiagnosticElement *diag_make(ArenaAlloc *alloc, Diagnostic *diagnostic,
                             DiagnosticType type, const char *msg,
                             uint32_t start, uint32_t end, uint32_t r_start,
                             uint32_t r_end) {
  if (!diagnostic || !diagnostic->elements) {
    return NULL;
  }

  DiagnosticElement *elem = arena_malloc(alloc, sizeof(DiagnosticElement));
  elem->msg = msg;
  elem->type = type;
  elem->start = start;
  elem->end = end;
  elem->r_start = r_start;
  elem->r_end = r_end;
  elem->line_val = get_line_by_offset(diagnostic->lines, start);
  return elem;
}

char *get_line_by_idx(ArenaAlloc *alloc, char *buf, LineList *line,
                      uint32_t idx, uint32_t *leading_whitespace) {
  if (!alloc || !line) {
    return NULL;
  }

  uint32_t start = get_start_by_idx(line, idx);
  if (start == LIMINAL_INVALID_POSITION) {
    return NULL;
  }

  uint32_t cap = 80;
  uint32_t size = 0;
  uint32_t leading = 0;
  char *line_str = arena_malloc(alloc, sizeof(char) * cap);
  while (buf[start] != '\n' && buf[start] != '\0') {
    if (size == 0 && buf[start] == ' ') {
      start++;
      leading++;
      continue;
    }

    line_str[size++] = buf[start];
    start++;

    if (size == cap) {
      line_str = arena_realloc(alloc, line_str, sizeof(char) * cap * 2,
                               sizeof(char) * cap);
      cap *= 2;
    }
  }

  line_str[size] = '\0';
  if (leading_whitespace != NULL) {
    *leading_whitespace = leading;
  }

  return line_str;
}

void increment_based_on_type(Diagnostic *diagnostic, DiagnosticType type) {
  if (!diagnostic) {
    return;
  }

  switch (type) {
  case LIMINAL_ERROR:
    diagnostic->errors++;
    return;
  default:
    diagnostic->warning++;
    return;
  }
}

bool check_for_errors(Diagnostic *diagnostic) {
  if (!diagnostic) {
    return false;
  }

  return diagnostic->errors > 0;
}

const char *diag_type_str(DiagnosticType type) {
  switch (type) {
  case LIMINAL_ERROR:
    return "Error";
  case LIMINAL_WARNING:
    return "Warning";
  }
}

const char *diag_type_str_formatted(DiagnosticType type) {
  switch (type) {
  case LIMINAL_ERROR:
    return ANSI_RED "Error" ANSI_RESET;
  case LIMINAL_WARNING:
    return ANSI_MAGENTA "Warning" ANSI_RESET;
  }
}

// check for bad input
char *make_pointer(ArenaAlloc *alloc, uint32_t line_digits, uint32_t col,
                   uint32_t size, uint32_t leading_whitespace) {
  uint32_t c = col - leading_whitespace;
  const char *p = ANSI_BRIGHT_CYAN "|" ANSI_RESET;
  const char *marker = ANSI_BRIGHT_CYAN "_" ANSI_RESET;
  size_t caret_len = strlen(p);
  size_t tilda_len = strlen(marker);

  size_t str_size = 0;
  size_t capacity = 1 + line_digits + 3 + c + caret_len + tilda_len * size + 1;
  char *ptr = arena_malloc(alloc, sizeof(char) * capacity);
  ptr[str_size++] = '\t';

  for (size_t i = 0; i < line_digits; i++) {
    ptr[str_size++] = ' ';
  }

  ptr[str_size++] = ' ';
  ptr[str_size++] = '|';
  ptr[str_size++] = ' ';

  for (uint32_t i = 0; i < c; i++) {
    ptr[str_size++] = ' ';
  }

  memcpy(ptr + str_size, p, caret_len);
  str_size += caret_len;

  for (uint32_t i = 0; i < size; i++) {
    memcpy(ptr + str_size, marker, tilda_len);
    str_size += tilda_len;
  }

  ptr[str_size++] = '\0';
  return ptr;
}

void print_diag_stats(Diagnostic *diagnostic) {
  if (!diagnostic) {
    printf("There is no diagnostic to print information from.\n");
    return;
  }

  int64_t lines = (diagnostic->lines) ? diagnostic->lines->size : -1;
  int64_t elements =
      (diagnostic->elements) ? (int64_t)diagnostic->elements->size : -1;

  printf("File %s: | Lines: %lld | Elements: %lld | Warnings: %d | Errors: "
         "%d.\n",
         diagnostic->file_name, lines, elements, diagnostic->warning,
         diagnostic->errors);
}

void print_all_lines(ArenaAlloc *alloc, Diagnostic *diagnostic) {
  assert(diagnostic != NULL);

  for (uint32_t i = 0; i < diagnostic->lines->size; i++) {
    char *line =
        get_line_by_idx(alloc, diagnostic->buf, diagnostic->lines, i, NULL);
    printf(" %d | %s\n", i, line);
  }

  return;
}

uint32_t line_digits(uint32_t line) {
  if (line < 10) {
    return 1;
  }
  if (line < 100) {
    return 2;
  }
  if (line < 1000) {
    return 3;
  }
  if (line < 10000) {
    return 4;
  }
  if (line < 100000) {
    return 5;
  }
  if (line < 1000000) {
    return 6;
  }
  if (line < 10000000) {
    return 7;
  }
  if (line < 100000000) {
    return 8;
  }
  if (line < 1000000000) {
    return 9;
  }
  return 10;
}

char *get_spaces(ArenaAlloc *alloc, uint32_t spaces) {
  if (spaces > 100 || spaces == 0) {
    char *c = arena_malloc(alloc, sizeof(char));
    c[0] = '\0';
    return c;
  }

  char *c = arena_malloc(alloc, sizeof(char) * spaces + 1);
  memset(c, ' ', spaces);
  c[spaces] = '\0';
  return c;
}
