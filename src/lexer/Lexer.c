#include "./Lexer.h"
#include "../diagnostics/diagnostic.h"
#include "../general/checkallocation.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// eventually handle utf-8 files
//   to do this change the way that characters are received
List *tokenize(ArenaAlloc *arena_alloc, char *fpath, char **buf, uint32_t *size,
               Diagnostic *diagnostic) {
  uint32_t bufsize;
  char *buffer = readFile(arena_alloc, fpath, &bufsize);
  *buf = buffer;
  *size = bufsize;
  List *tokens = arena_malloc(arena_alloc, sizeof(List));
  make_list(arena_alloc, tokens, 64);
  diagnostic->buf = buffer;
  diagnostic->buf_size = bufsize;

  uint32_t current = 0;
  while (current < bufsize) {
    char c = buffer[current];
    if (c == ' ') {
      current++;
      continue;
    }

    if (c == '\n') {
      current++;
      insert_line_into_list(arena_alloc, diagnostic->lines, current);
      continue;
    }

    Token *token = NULL;
    if (c == '\0') {
      token = arena_malloc(arena_alloc, sizeof(Token));
      token->value = arena_malloc(arena_alloc, 1);
      token->value[0] = '\0';
      token->start = current;
      token->end = current + 1;
      token->type = TOKEN_EOF;
      insert_item(arena_alloc, tokens, token);
      break;
    }

    if (isLetter(c) || c == '_') {
      uint32_t start = current;
      uint32_t end;
      token = read_identifier(arena_alloc, buffer, bufsize, current, &end);
      insert_item(arena_alloc, tokens, token);
      current = end + 1;
      token->start = start;
      token->end = current;
      continue;
    }

    if (isDigit(c)) {
      uint32_t start = current;
      uint32_t end;
      token = read_number(arena_alloc, buffer, bufsize, current, &end);
      current = end + 1;
      insert_item(arena_alloc, tokens, token);
      token->start = start;
      token->end = current;
      continue;
    }

    if (c == '\'' || c == '\"') {
      uint32_t start = current;
      current++;
      uint32_t end = start;
      token = read_string(arena_alloc, buffer, bufsize, current, &end, c);
      current = end + 1;
      token->start = start;
      token->end = current;
      insert_item(arena_alloc, tokens, token);

      // get the size using start - end
      if (c == '\'' && token->end - token->start > 3) {
        // character constant too long will (big decision on characters here)
      }
      continue;
    }

    if (notSecond(c)) {
      char temp[2] = {c, '\0'};
      token = getToken(arena_alloc, temp);
      token->start = current;
      current++;
      token->end = current;
      insert_item(arena_alloc, tokens, token);
      continue;
    }

    if (current + 1 < bufsize) {

      if ((buffer[current + 1] == c && c != '/') ||
          buffer[current + 1] == '=' ||
          (c == '-' && buffer[current + 1] == '>')) {
        if (current + 2 < bufsize && buffer[current + 2] == '=' &&
            c == buffer[current + 1] && c == '>') {
          token = arena_malloc(arena_alloc, sizeof(Token));
          token->type = TOKEN_SHIFTRIGHTEQU;
          token->value = arena_malloc(arena_alloc, sizeof(char) * 4);
          strncpy(token->value, ">>=", 3);
          token->value[3] = '\0';
          token->start = current;
          token->end = current + 2;
          current += 3;
          insert_item(arena_alloc, tokens, token);
          continue;
        }

        if (current + 2 < bufsize && buffer[current + 2] == '=' &&
            c == buffer[current + 1] && c == '<') {
          token = arena_malloc(arena_alloc, sizeof(Token));
          token->type = TOKEN_SHIFTLEFTEQU;
          token->value = arena_malloc(arena_alloc, sizeof(char) * 4);
          strncpy(token->value, "<<=", 3);
          token->value[3] = '\0';
          token->start = current;
          token->end = current + 2;
          current += 3;
          insert_item(arena_alloc, tokens, token);
          continue;
        }

        if (buffer[current] == '*' && buffer[current + 1] == '*') {
          char curr[2] = {c, '\0'};
          token = getToken(arena_alloc, curr);
          token->start = current;
          current++;
          token->end = current;
          insert_item(arena_alloc, tokens, token);
          continue;
        }

        char curr[3] = {c, buffer[current + 1], '\0'};
        token = getToken(arena_alloc, curr);
        token->start = current;
        current += 2;
        token->end = current;
        insert_item(arena_alloc, tokens, token);
        continue;
      }

      if (buffer[current + 1] == '/' && c == '/') {
        uint32_t res = current + 1;
        burn_rest_line(buffer, bufsize, &res);
        current = res + 1;
        continue;
      }

      char curr[2] = {c, '\0'};
      token = getToken(arena_alloc, curr);
      token->start = current;
      current++;
      token->end = current;
      insert_item(arena_alloc, tokens, token);
      continue;
    }

    if (c < 0) {
      const char *msg = "found a character not recognized by parser";
      diag_emit(arena_alloc, diagnostic, LIMINAL_ERROR, msg, current, current,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    }

    token = arena_malloc(arena_alloc, sizeof(Token));
    char curr[2] = {c, '\0'};
    token = getToken(arena_alloc, curr);
    token->start = current;
    current++;
    token->end = current;

    insert_item(arena_alloc, tokens, token);
    continue;
  }

  return tokens;
}

char *readFile(ArenaAlloc *arena_alloc, const char *path, uint32_t *out_len) {
  FILE *fp = fopen(path, "r");
  if (fp == NULL) {
    perror("fopen");
    exit(1);
  }

  if (fseek(fp, 0L, SEEK_END) == 0) {
    long bufsize = ftell(fp);
    if (bufsize == -1) {
      printf("Error while seeking the end.\n");
      exit(1);
    }

    uint32_t size = (uint32_t)bufsize;
    char *source = arena_malloc(arena_alloc, size * sizeof(char) + 1);
    rewind(fp);

    uint32_t newLen = (uint32_t)fread(source, sizeof(char), size, fp);
    if (ferror(fp) != 0) {
      printf("Error reading file");
      exit(1);
    }

    source[newLen++] = '\0';
    *out_len = newLen;
    return source;
  } else {
    exit(1);
  }

  return NULL;
}

Token *getToken(ArenaAlloc *arena_alloc, char *temp) {
  Token *tok;
  uint32_t token_len = (uint32_t)strlen(temp);

  if (token_len == 1) {
    tok = getOneCharacterToken(arena_alloc, temp);
  } else if (token_len == 2) {
    tok = getTwoCharacterToken(arena_alloc, temp);
  } else {
    tok = getLongToken(arena_alloc, temp, token_len);
  }

  return tok;
}

Token *getOneCharacterToken(ArenaAlloc *arena_alloc, char *character) {
  Token *t = arena_malloc(arena_alloc, sizeof(Token));
  t->value = arena_malloc(arena_alloc, 2 * sizeof(char));
  strcpy(t->value, character);
  if (*character == '|') {
    t->type = TOKEN_OR;
  } else if (*character == '^') {
    t->type = TOKEN_XOR;
  } else if (*character == '&') {
    t->type = TOKEN_AND;
  } else if (*character == '%') {
    t->type = TOKEN_MODULO;
  } else if (*character == '+') {
    t->type = TOKEN_PLUS;
  } else if (*character == '-') {
    t->type = TOKEN_MINUS;
  } else if (*character == '/') {
    t->type = TOKEN_BACKSLASH;
  } else if (*character == '*') {
    t->type = TOKEN_ASTERISK;
  } else if (*character == '>') {
    t->type = TOKEN_GREATER;
  } else if (*character == '<') {
    t->type = TOKEN_LESS;
  } else if (*character == '!') {
    t->type = TOKEN_EXCLAM;
  } else if (*character == '=') {
    t->type = TOKEN_EQU;
  } else if (*character == ';') {
    t->type = TOKEN_SEMICOLON;
  } else if (*character == '(') {
    t->type = TOKEN_LPAREN;
  } else if (*character == ')') {
    t->type = TOKEN_RPAREN;
  } else if (*character == '{') {
    t->type = TOKEN_LBRACE;
  } else if (*character == '}') {
    t->type = TOKEN_RBRACE;
  } else if (*character == '[') {
    t->type = TOKEN_LBRACKET;
  } else if (*character == ']') {
    t->type = TOKEN_RBRACKET;
  } else if (*character == '?') {
    t->type = TOKEN_QUESTION;
  } else if (*character == ',') {
    t->type = TOKEN_COMMA;
  } else if (*character == '.') {
    t->type = TOKEN_PERIOD;
  } else if (*character == '\"') {
    t->type = TOKEN_QUOTE;
  } else if (*character == '\'') {
    t->type = TOKEN_APOST;
  } else if (*character == '~') {
    t->type = TOKEN_BIT_NOT;
  } else {
    t->type = TOKEN_IDENT;
  }

  return t;
}

Token *getTwoCharacterToken(ArenaAlloc *arena_alloc, char *characters) {
  Token *t = arena_malloc(arena_alloc, sizeof(Token));
  t->value = arena_malloc(arena_alloc, 3 * sizeof(char));
  strcpy(t->value, characters);

  if (characters[0] == '>') {
    if (characters[1] == '>') {
      t->type = TOKEN_SHIFTRIGHT;
    } else if (characters[1] == '=') {
      t->type = TOKEN_GREATEROREQ;
    } else {
      t->type = TOKEN_IDENT;
    }
  } else if (characters[0] == '<') {
    if (characters[1] == '<') {
      t->type = TOKEN_SHIFTLEFT;
    } else if (characters[1] == '=') {
      t->type = TOKEN_LESSOREQ;
    } else {
      t->type = TOKEN_IDENT;
    }
  } else if (characters[0] == '!' && characters[1] == '=') {
    t->type = TOKEN_EXCLAMEQ;
  } else if (characters[0] == '^' && characters[1] == '=') {
    t->type = TOKEN_XOREQ;
  } else if (characters[0] == '&' && characters[1] == '=') {
    t->type = TOKEN_ANDEQ;
  } else if (characters[0] == '|' && characters[1] == '=') {
    t->type = TOKEN_OREQ;
  } else if (characters[0] == '+' && characters[1] == '=') {
    t->type = TOKEN_PLUSEQ;
  } else if (characters[0] == '+' && characters[1] == '+') {
    t->type = TOKEN_PLUSPLUS;
  } else if (characters[0] == '-' && characters[1] == '=') {
    t->type = TOKEN_MINUSEQ;
  } else if (characters[0] == '-' && characters[1] == '-') {
    t->type = TOKEN_MINUSMINUS;
  } else if (characters[0] == '*' && characters[1] == '=') {
    t->type = TOKEN_ASTERISKEQ;
  } else if (characters[0] == '/' && characters[1] == '=') {
    t->type = TOKEN_BACKSLASHEQ;
  } else if (characters[0] == '%' && characters[1] == '=') {
    t->type = TOKEN_MODULOEQ;
  } else if (characters[0] == '=' && characters[1] == '=') {
    t->type = TOKEN_EQEQ;
  } else if (characters[0] == '|' && characters[1] == '|') {
    t->type = TOKEN_OROR;
  } else if (characters[0] == '&' && characters[1] == '&') {
    t->type = TOKEN_ANDAND;
  } else if (characters[0] == 'i' && characters[1] == 'f') {
    t->type = TOKEN_IF;
  } else {
    t->type = TOKEN_IDENT;
  }

  return t;
}

Token *getLongToken(ArenaAlloc *arena_alloc, char *characters, uint32_t len) {
  Token *t = arena_malloc(arena_alloc, sizeof(Token));
  t->value = arena_malloc(arena_alloc, (len + 1) * sizeof(char));
  strcpy(t->value, characters);

  // case switch and default

  if (len == 3 && strncmp(characters, "for", 3) == 0) {
    t->type = TOKEN_FOR;
  } else if (len == 4 && strncmp(characters, "case", 4) == 0) {
    t->type = TOKEN_CASE;
  } else if ((len == 4 && strncmp(characters, "else", 4) == 0)) {
    t->type = TOKEN_ELSE;
  } else if ((len == 4 && strncmp(characters, "enum", 4) == 0)) {
    t->type = TOKEN_ENUM;
  } else if (len == 4 && strncmp(characters, "fp16", 4) == 0) {
    t->type = TOKEN_TYPE_FP16;
  } else if (len == 4 && strncmp(characters, "fp32", 4) == 0) {
    t->type = TOKEN_TYPE_FP32;
  } else if (len == 4 && strncmp(characters, "fp64", 4) == 0) {
    t->type = TOKEN_TYPE_FP64;
  } else if (len == 4 && strncmp(characters, "int8", 4) == 0) {
    t->type = TOKEN_TYPE_INT8;
  } else if (len == 4 && strncmp(characters, "null", 4) == 0) {
    t->type = TOKEN_NULL;
  } else if (len == 4 && strncmp(characters, "true", 4) == 0) {
    t->type = TOKEN_TRUE;
  } else if (len == 4 && strncmp(characters, "type", 4) == 0) {
    t->type = TOKEN_TYPE;
  } else if (len == 4 && strncmp(characters, "void", 4) == 0) {
    t->type = TOKEN_TYPE_VOID;
  } else if (len == 5 && strncmp(characters, "break", 5) == 0) {
    t->type = TOKEN_BREAK;
  } else if (len == 5 && strncmp(characters, "false", 5) == 0) {
    t->type = TOKEN_FALSE;
  } else if (len == 5 && strncmp(characters, "int16", 5) == 0) {
    t->type = TOKEN_TYPE_INT16;
  } else if (len == 5 && strncmp(characters, "int24", 5) == 0) {
    t->type = TOKEN_TYPE_INT24;
  } else if (len == 5 && strncmp(characters, "int32", 5) == 0) {
    t->type = TOKEN_TYPE_INT32;
  } else if (len == 5 && strncmp(characters, "int48", 5) == 0) {
    t->type = TOKEN_TYPE_INT48;
  } else if (len == 5 && strncmp(characters, "int64", 5) == 0) {
    t->type = TOKEN_TYPE_INT64;
  } else if (len == 5 && strncmp(characters, "swtich", 5) == 0) {
    t->type = TOKEN_DEFAULT;
  } else if (len == 5 && strncmp(characters, "uint8", 5) == 0) {
    t->type = TOKEN_TYPE_UINT8;
  } else if ((len == 5 && strncmp(characters, "while", 5) == 0)) {
    t->type = TOKEN_WHILE;
  } else if (len == 6 && strncmp(characters, "return", 6) == 0) {
    t->type = TOKEN_RETURN;
  } else if (len == 6 && strncmp(characters, "uint16", 6) == 0) {
    t->type = TOKEN_TYPE_UINT16;
  } else if (len == 6 && strncmp(characters, "uint24", 6) == 0) {
    t->type = TOKEN_TYPE_UINT24;
  } else if (len == 6 && strncmp(characters, "uint32", 6) == 0) {
    t->type = TOKEN_TYPE_UINT32;
  } else if (len == 6 && strncmp(characters, "uint48", 6) == 0) {
    t->type = TOKEN_TYPE_UINT48;
  } else if (len == 6 && strncmp(characters, "uint64", 6) == 0) {
    t->type = TOKEN_TYPE_UINT64;
  } else if (len == 6 && strncmp(characters, "string", 6) == 0) {
    t->type = TOKEN_TYPE_STRING;
  } else if (len == 6 && strncmp(characters, "switch", 6) == 0) {
    t->type = TOKEN_SWITCH;
  } else if ((len == 7 && strncmp(characters, "boolean", 7) == 0)) {
    t->type = TOKEN_TYPE_BOOLEAN;
  } else if (len == 8 && strncmp(characters, "continue", 7) == 0) {
    t->type = TOKEN_CONTINUE;
  } else if ((len == 7 && strncmp(characters, "default", 7) == 0)) {
    t->type = TOKEN_DEFAULT;
  } else if ((len == 8 && strncmp(characters, "constant", 8) == 0)) {
    t->type = TOKEN_FUNCTION;
  } else if ((len == 8 && strncmp(characters, "function", 8) == 0)) {
    t->type = TOKEN_FUNCTION;
  } else if ((len == 9 && strncmp(characters, "character", 9) == 0)) {
    t->type = TOKEN_TYPE_CHARACTER;
  } else {
    t->type = TOKEN_IDENT;
  }

  return t;
}

void burn_rest_line(char *buffer, uint32_t bufsize, uint32_t *current) {
  uint32_t head = *current;
  while (head + 1 < bufsize && buffer[head + 1] != 0x0A) {
    head++;
  }

  if (head != *current) {
    *current = head;
  }
  return;
}

TokenType getNumberType(char *number) {
  if (strlen(number) <= 2) {
    return TOKEN_LITERAL_NUMERIC;
  }

  if (number[0] == '0' && number[1] == 'o') {
    return TOKEN_LITERAL_OCTAL;
  }

  if (number[0] == '0' && number[1] == 'b') {
    return TOKEN_LITERAL_BINARY;
  }

  if (number[0] == '0' && number[1] == 'x') {
    return TOKEN_LITERAL_HEX;
  }

  return TOKEN_LITERAL_NUMERIC;
}

bool isLetter(char c) {
  if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
    return true;
  }
  return false;
}

bool isValidInNumber(char c) {
  if (isLetter(c) || isDigit(c) || c == '.') {
    return true;
  }

  return false;
}

bool isDigit(char c) {
  if (c >= '0' && c <= '9') {
    return true;
  }

  return false;
}

bool notSecond(char c) {
  if (c == '{' || c == '}' || c == '[' || c == ']' || c == '(' || c == ')' ||
      c == ':' || c == ';' || c == ',' || c == '.' || c == '?' || c == '~') {
    return true;
  }
  return false;
}

Token *read_identifier(ArenaAlloc *arena_alloc, char *buffer, uint32_t buf_size,
                       uint32_t current, uint32_t *end) {
  uint32_t ident_end = current;
  while (ident_end + 1 < buf_size &&
         (isLetter(buffer[ident_end + 1]) || isDigit(buffer[ident_end + 1]) ||
          buffer[ident_end + 1] == '_')) {
    ident_end++;
  }

  char string[ident_end - current + 2];
  strncpy(string, buffer + current, ident_end - current + 1);
  string[ident_end - current + 1] = '\0';
  *end = ident_end;
  return getToken(arena_alloc, string);
}

Token *read_number(ArenaAlloc *arena_alloc, char *buffer, uint32_t buf_size,
                   uint32_t current, uint32_t *end) {
  bool found_decimal = false;
  uint32_t start = current;
  uint32_t num_end = start;
  while (num_end + 1 < buf_size && (isValidInNumber(buffer[num_end + 1]))) {
    if (buffer[num_end + 1] == '.') {
      if (found_decimal) {
        break;
      }

      found_decimal = true;
    }
    num_end++;
  }

  Token *tok = arena_malloc(arena_alloc, sizeof(Token));
  tok->value = arena_malloc(arena_alloc, sizeof(char) * (num_end - start + 2));
  strncpy(tok->value, buffer + start, num_end - start + 1);
  tok->value[num_end - start + 1] = '\0';
  tok->type = found_decimal ? TOKEN_LITERAL_FLOAT : getNumberType(tok->value);
  *end = num_end;
  return tok;
}

Token *read_string(ArenaAlloc *arena_alloc, char *buffer, uint32_t buf_size,
                   uint32_t current, uint32_t *end, char delimiter) {
  uint32_t mode = 1;
  uint32_t start = current;
  uint32_t str_end = start;
  while (str_end < buf_size) {
    if (mode == 1 && delimiter == buffer[str_end]) {
      break;
    }

    if (mode == 2) {
      mode = 1;
      str_end++;
      continue;
    }

    if (buffer[str_end] == '\\') {
      mode = 2;
    }

    str_end++;
  }

  Token *tok = arena_malloc(arena_alloc, sizeof(Token));
  tok = arena_malloc(arena_alloc, sizeof(Token));
  tok->value = arena_malloc(arena_alloc, sizeof(char) * (str_end - start + 1));
  strncpy(tok->value, buffer + start, str_end - start);
  tok->value[str_end - start] = '\0';

  tok->type =
      (delimiter == '\'') ? TOKEN_LITERAL_CHARACTER : TOKEN_LITERAL_STRING;
  *end = str_end;
  return tok;
}
