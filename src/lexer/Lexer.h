#include "../diagnostics/diagnostic.h"
#include "../general/arena_alloc.h"
#include "../include/token.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifndef LEXER_H
#define LEXER_H

// change line col to start and end uin32_t
// Turn turn this into a good types
#ifdef __cplusplus
extern "C" {
#endif

List *tokenize(ArenaAlloc *arena_alloc, char *fpath, char **buf, uint32_t *size,
               Diagnostic *diagnostic);
char *readFile(ArenaAlloc *arena_alloc, const char *path, uint32_t *out_len);

Token *read_string(ArenaAlloc *arena_alloc, char *buffer, uint32_t buf_size,
                   uint32_t current, uint32_t *end, char delimiter);
Token *read_number(ArenaAlloc *arena_alloc, char *buffer, uint32_t buf_size,
                   uint32_t current, uint32_t *end);
Token *read_identifier(ArenaAlloc *arena_alloc, char *buffer, uint32_t buf_size,
                       uint32_t current, uint32_t *end);
Token *read_extra(ArenaAlloc *arena_alloc, char *buffer, uint32_t buf_size,
                  uint32_t current, uint32_t *end);

void burn_rest_line(char *buffer, uint32_t bufsize, uint32_t *current);
Token *getToken(ArenaAlloc *arena_alloc, char *temp);
Token *getOneCharacterToken(ArenaAlloc *arena_alloc, char *character);
Token *getTwoCharacterToken(ArenaAlloc *arena_alloc, char *characters);
Token *getLongToken(ArenaAlloc *arena_alloc, char *characters, uint32_t len);
TokenType getNumberType(char *number);

bool isLetter(char c);
bool isValidInNumber(char c);
bool isDigit(char c);
bool notSecond(char c);
bool not_double(char c);

#ifdef __cplusplus
}
#endif

#endif
