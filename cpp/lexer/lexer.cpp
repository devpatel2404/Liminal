#include "./lexer.hpp"
#include <cstdint>

using namespace LiminalLexer;
using namespace LiminalTokens;

void Lexer::tokenize() {
  while (!at_end()) {
    if (buffer[pos] == ' ' || buffer[pos] == '\t' || buffer[pos] == '\r') {
      advance();
      continue;
    }

    if (buffer[pos] == '\0') {
      tokens.push_back(Token(TOKEN_EOF, "", pos, pos + 1));
    }

    if (buffer[pos] == '\n') {
      add_line_to_diag();
      pos++;
      diag.add_incipt(pos);
      continue;
    }

    if (is_digit(buffer[pos])) {
      read_number();
      continue;
    }

    if (is_letter(buffer[pos]) || buffer[pos] == '_') {
      read_identifier();
      continue;
    }

    if (buffer[pos] == '\'' || buffer[pos] == '\"') {
      read_string();
      continue;
    }

    if (pos + 1 < buffer.size() && !not_second(buffer[pos])) {
      if (buffer[pos] == buffer[pos + 1] && !not_double(buffer[pos])) {
        if (buffer[pos] == '/') {
          burn_rest_line();
          continue;
        }

        string s(2, buffer[pos]);

        if (buffer[pos] == '>' && pos + 2 < buffer.size() &&
            buffer[pos + 2] == '=') {
          s.push_back(buffer[pos + 2]);
        } else if (buffer[pos] == '<' && pos + 2 < buffer.size() &&
                   buffer[pos + 2] == '=') {
          s.push_back(buffer[pos + 2]);
        }

        Token tok = Token(get_token_type(s), s, pos, pos + (uint32_t)s.size());
        tokens.push_back(tok);
        for (uint32_t i = 0; i < s.size(); i++) {
          advance();
        }
      } else if (pos + 1 < buffer.size() && buffer[pos + 1] == '=') {
        string s = string(1, buffer[pos]) + "=";
        Token tok = Token(get_token_type(s), s, pos, pos + 2);
        tokens.push_back(tok);
        advance();
        advance();
      }
    }

    string val;
    val.push_back(buffer[pos]);
    Token tok = Token(get_token_type(val), val, pos, pos + 1);
    tokens.push_back(tok);
    advance();
  }

  if (tokens.size() > 0 && tokens.back().type != TOKEN_EOF) {
    tokens.push_back(Token(TOKEN_EOF, "", pos, pos + 1));
  }

  return;
}

void Lexer::advance() {
  if (!at_end()) {
    currentline.push_back(buffer[pos++]);
  }
}

void Lexer::read_string() {
  string str = "";
  bool term = false;
  uint32_t mode = 1, start = pos;
  char delimit = buffer[pos];
  advance();

  while (!at_end()) {
    if (mode == 1 && delimit == buffer[pos]) {
      term = true;
      break;
    }

    if (mode == 2) {
      // is multiple \\ possible idk
      if (buffer[pos] == '\n') {
        diag.add_incipt(pos + 1);
        add_line_to_diag();
        break;
      }

      str.push_back(buffer[pos]);
      advance();
      continue;
    }

    if (buffer[pos] == '\\') {
      // dont want to add this next character matters
      mode = 2;
      advance();
      continue;
    }

    if (buffer[pos] == '\n') {
      diag.add_incipt(pos + 1);
      add_line_to_diag();
      break;
    }

    str.push_back(buffer[pos]);
    advance();
  }

  if (!term) {
    // error
  }

  advance();
  Token t =
      Token(delimit == '\'' ? TOKEN_LITERAL_CHARACTER : TOKEN_LITERAL_STRING,
            str, start, pos);
}

void Lexer::read_number() {
  bool decimal = false;
  uint32_t start = pos;
  string numb;
  while (pos + 1 < buffer.size() && valid_in_number(buffer[pos + 1])) {
    if (buffer[pos + 1] == '.')
      decimal = true;

    numb.push_back(buffer[pos]);
    advance();
  }

  Token t = Token(decimal ? TOKEN_LITERAL_FLOAT : get_number_type(numb), numb,
                  start, pos);
  tokens.push_back(t);
  advance();
}

void Lexer::read_identifier() {
  uint32_t start = pos;
  string ident = "";
  while (pos + 1 < buffer.size() && valid_in_identifier(buffer[pos + 1])) {
    ident.push_back(buffer[pos]);
    advance();
  }

  ident.push_back(buffer[pos]);
  Token t = Token(get_token_type(ident), ident, start, pos);
  tokens.push_back(t);
  advance();
}

void Lexer::burn_rest_line() {
  while (pos < buffer.size() && buffer[pos] != '\0' && buffer[pos] != '\n') {
    pos++;
  }
}

TokenType Lexer::get_number_type(string number) {
  if (number.size() <= 2) {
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

bool Lexer::valid_in_number(char c) {
  if (is_letter(c) || is_digit(c) || c == '.') {
    return true;
  }

  return false;
}

bool Lexer::valid_in_identifier(char c) {
  return is_digit(c) || is_letter(c) || c == '_';
}

bool Lexer::is_letter(char c) {
  if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
    return true;
  }
  return false;
}

bool Lexer::is_digit(char c) {
  if (c >= '0' && c <= '9') {
    return true;
  }

  return false;
}

bool Lexer::not_second(char c) {
  if (c == '{' || c == '}' || c == '[' || c == ']' || c == '(' || c == ')' ||
      c == ':' || c == ';' || c == ',' || c == '.' || c == '?' || c == '~') {
    return true;
  }
  return false;
}

bool Lexer::is_ident_start(unsigned char ch) noexcept {
  return std::isalpha(ch) != 0 || ch == '_';
}

TokenType Lexer::match_keyword(std::string value) {
  static const std::unordered_map<std::string_view, TokenType> keywords = {
      {"if", TOKEN_IF},
      {"for", TOKEN_FOR},
      {"case", TOKEN_CASE},
      {"else", TOKEN_ELSE},
      {"enum", TOKEN_ENUM},
      {"fp16", TOKEN_TYPE_FP16},
      {"fp32", TOKEN_TYPE_FP32},
      {"fp64", TOKEN_TYPE_FP64},
      {"int8", TOKEN_TYPE_INT8},
      {"null", TOKEN_NULL},
      {"true", TOKEN_TRUE},
      {"type", TOKEN_TYPE},
      {"void", TOKEN_TYPE_VOID},
      {"break", TOKEN_BREAK},
      {"false", TOKEN_FALSE},
      {"int16", TOKEN_TYPE_INT16},
      {"int24", TOKEN_TYPE_INT24},
      {"int32", TOKEN_TYPE_INT32},
      {"int48", TOKEN_TYPE_INT48},
      {"int64", TOKEN_TYPE_INT64},
      {"uint8", TOKEN_TYPE_UINT8},
      {"while", TOKEN_WHILE},
      {"return", TOKEN_RETURN},
      {"uint16", TOKEN_TYPE_UINT16},
      {"uint24", TOKEN_TYPE_UINT24},
      {"uint32", TOKEN_TYPE_UINT32},
      {"uint48", TOKEN_TYPE_UINT48},
      {"uint64", TOKEN_TYPE_UINT64},
      {"string", TOKEN_TYPE_STRING},
      {"switch", TOKEN_SWITCH},
      {"boolean", TOKEN_TYPE_BOOLEAN},
      {"default", TOKEN_DEFAULT},
      {"continue", TOKEN_CONTINUE},
      {"constant", TOKEN_CONSTANT},
      {"function", TOKEN_FUNCTION},
      {"character", TOKEN_TYPE_CHARACTER},
  };

  if (auto it = keywords.find(value); it != keywords.end()) {
    return it->second;
  }
  return TOKEN_IDENT;
}

TokenType Lexer::get_token_type(string value) {
  if (value.empty()) {
    return TOKEN_ERROR;
  }

  if (value.size() >= 2) {
    const char a = value[0];
    const char b = value[1];

    if (a == '>' && b == '>')
      return TOKEN_SHIFTRIGHT;
    if (a == '>' && b == '=')
      return TOKEN_GREATEROREQ;
    if (a == '<' && b == '<')
      return TOKEN_SHIFTLEFT;
    if (a == '<' && b == '=')
      return TOKEN_LESSOREQ;
    if (a == '!' && b == '=')
      return TOKEN_EXCLAMEQ;
    if (a == '^' && b == '=')
      return TOKEN_XOREQ;
    if (a == '&' && b == '=')
      return TOKEN_ANDEQ;
    if (a == '|' && b == '=')
      return TOKEN_OREQ;
    if (a == '+' && b == '=')
      return TOKEN_PLUSEQ;
    if (a == '+' && b == '+')
      return TOKEN_PLUSPLUS;
    if (a == '-' && b == '=')
      return TOKEN_MINUSEQ;
    if (a == '-' && b == '-')
      return TOKEN_MINUSMINUS;
    if (a == '-' && b == '>')
      return TOKEN_RIGHT_ARROW;
    if (a == '*' && b == '=')
      return TOKEN_ASTERISKEQ;
    if (a == '/' && b == '=')
      return TOKEN_BACKSLASHEQ;
    if (a == '%' && b == '=')
      return TOKEN_MODULOEQ;
    if (a == '=' && b == '=')
      return TOKEN_EQEQ;
    if (a == '|' && b == '|')
      return TOKEN_OROR;
    if (a == '&' && b == '&')
      return TOKEN_ANDAND;
  }

  if (value.size() == 1) {
    switch (value[0]) {
    case '|':
      return TOKEN_OR;
    case '^':
      return TOKEN_XOR;
    case '&':
      return TOKEN_AND;
    case '%':
      return TOKEN_MODULO;
    case '+':
      return TOKEN_PLUS;
    case '-':
      return TOKEN_MINUS;
    case '/':
      return TOKEN_BACKSLASH;
    case '*':
      return TOKEN_ASTERISK;
    case '>':
      return TOKEN_GREATER;
    case '<':
      return TOKEN_LESS;
    case '!':
      return TOKEN_EXCLAM;
    case '=':
      return TOKEN_EQU;
    case ':':
      return TOKEN_COLON;
    case ';':
      return TOKEN_SEMICOLON;
    case '(':
      return TOKEN_LPAREN;
    case ')':
      return TOKEN_RPAREN;
    case '{':
      return TOKEN_LBRACE;
    case '}':
      return TOKEN_RBRACE;
    case '[':
      return TOKEN_LBRACKET;
    case ']':
      return TOKEN_RBRACKET;
    case '?':
      return TOKEN_QUESTION;
    case ',':
      return TOKEN_COMMA;
    case '.':
      return TOKEN_PERIOD;
    case '"':
      return TOKEN_QUOTE;
    case '\'':
      return TOKEN_APOST;
    case '~':
      return TOKEN_BIT_NOT;
    default:
      break;
    }
  }

  if (is_ident_start(static_cast<unsigned char>(value[0]))) {
    return match_keyword(value);
  }

  return TOKEN_ERROR;
}

bool Lexer::not_double(char c) {
  if (c == '^' || c == '%' || c == '*' || c == '!')
    return true;
  return false;
}

bool Lexer::at_end() { return pos >= buffer.size() - 1; }

// call only when you encounter a \n
void Lexer::add_line_to_diag() {
  diag.add_line(currentline);
  currentline = "";
}
