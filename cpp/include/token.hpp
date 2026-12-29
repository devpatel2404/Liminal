#pragma once

#include <cstddef>
#include <cstdint>
#include <ios>
#include <iostream>
#include <string>
#include <vector>

using std::string;
using std::vector;

namespace LiminalTokens {
enum TokenType {
  TOKEN_TYPE_INT8,
  TOKEN_TYPE_INT16,
  TOKEN_TYPE_INT24,
  TOKEN_TYPE_INT32,
  TOKEN_TYPE_INT48,
  TOKEN_TYPE_INT64,
  TOKEN_TYPE_UINT8,
  TOKEN_TYPE_UINT16,
  TOKEN_TYPE_UINT24,
  TOKEN_TYPE_UINT32,
  TOKEN_TYPE_UINT48,
  TOKEN_TYPE_UINT64,
  TOKEN_TYPE_BOOLEAN,
  TOKEN_TYPE_STRING,
  TOKEN_TYPE_CHARACTER,
  TOKEN_TYPE_FP64,
  TOKEN_TYPE_FP32,
  TOKEN_TYPE_FP16,
  TOKEN_TYPE_VOID,

  // Assignment
  TOKEN_EQU,
  TOKEN_XOREQ,
  TOKEN_ANDEQ,
  TOKEN_OREQ,
  TOKEN_PLUSEQ,
  TOKEN_MINUSEQ,
  TOKEN_MODULOEQ,
  TOKEN_ASTERISKEQ,
  TOKEN_BACKSLASHEQ,
  TOKEN_SHIFTRIGHTEQU,
  TOKEN_SHIFTLEFTEQU,

  // Bit / Logic
  TOKEN_SHIFTRIGHT,
  TOKEN_SHIFTLEFT,
  TOKEN_OR,
  TOKEN_XOR,
  TOKEN_AND,
  TOKEN_BIT_NOT, //
  TOKEN_GREATER,
  TOKEN_LESS,
  TOKEN_GREATEROREQ,
  TOKEN_LESSOREQ,
  TOKEN_EXCLAM,   //
  TOKEN_EXCLAMEQ, //
  TOKEN_EQEQ,
  TOKEN_OROR,
  TOKEN_ANDAND,

  // Math operations
  TOKEN_MODULO,
  TOKEN_PLUS,
  TOKEN_MINUS,
  TOKEN_ASTERISK,
  TOKEN_BACKSLASH,
  TOKEN_PLUSPLUS,
  TOKEN_MINUSMINUS,

  // Keywords
  TOKEN_SEMICOLON,
  TOKEN_WHILE,
  TOKEN_FOR,
  TOKEN_IF,
  TOKEN_ELSE,
  TOKEN_FUNCTION,
  TOKEN_RETURN,
  TOKEN_SWITCH,
  TOKEN_CASE,
  TOKEN_DEFAULT,
  TOKEN_BREAK,
  TOKEN_CONTINUE,
  TOKEN_STATIC,
  TOKEN_CONSTANT,
  TOKEN_TYPE,
  TOKEN_ENUM,

  // Puncutation
  TOKEN_LPAREN,
  TOKEN_RPAREN,
  TOKEN_LBRACE,
  TOKEN_RBRACE,
  TOKEN_LBRACKET,
  TOKEN_RBRACKET,
  TOKEN_APOST,
  TOKEN_QUOTE,
  TOKEN_QUESTION,
  TOKEN_COMMA,
  TOKEN_PERIOD,
  TOKEN_RIGHT_ARROW,
  TOKEN_COLON,

  // Literals
  TOKEN_LITERAL_STRING,
  TOKEN_LITERAL_CHARACTER,
  TOKEN_LITERAL_HEX,
  TOKEN_LITERAL_OCTAL,
  TOKEN_LITERAL_BINARY,
  TOKEN_LITERAL_NUMERIC,
  TOKEN_LITERAL_FLOAT,
  TOKEN_EOF,
  TOKEN_TRUE,
  TOKEN_FALSE,
  TOKEN_NULL,

  TOKEN_IDENT,
  TOKEN_ERROR,
};

class Token {
public:
  TokenType type;
  string value;
  uint32_t start;
  uint32_t end;

  Token(TokenType type, string value, uint32_t start, uint32_t end)
      : type(type), value(value), start(start), end(end) {}
};

static const char *token_type_to_string(TokenType type) {
  switch (type) {
  case TOKEN_TYPE_INT8:
    return "TOKEN_TYPE_INT8";
  case TOKEN_TYPE_INT16:
    return "TOKEN_TYPE_INT16";
  case TOKEN_TYPE_INT24:
    return "TOKEN_TYPE_INT24";
  case TOKEN_TYPE_INT32:
    return "TOKEN_TYPE_INT32";
  case TOKEN_TYPE_INT48:
    return "TOKEN_TYPE_INT48";
  case TOKEN_TYPE_INT64:
    return "TOKEN_TYPE_INT64";
  case TOKEN_TYPE_UINT8:
    return "TOKEN_TYPE_UINT8";
  case TOKEN_TYPE_UINT16:
    return "TOKEN_TYPE_UINT16";
  case TOKEN_TYPE_UINT24:
    return "TOKEN_TYPE_UINT24";
  case TOKEN_TYPE_UINT32:
    return "TOKEN_TYPE_UINT32";
  case TOKEN_TYPE_UINT48:
    return "TOKEN_TYPE_UINT48";
  case TOKEN_TYPE_UINT64:
    return "TOKEN_TYPE_UINT64";
  case TOKEN_TYPE_BOOLEAN:
    return "TOKEN_TYPE_BOOLEAN";
  case TOKEN_TYPE_STRING:
    return "TOKEN_TYPE_STRING";
  case TOKEN_TYPE_CHARACTER:
    return "TOKEN_TYPE_CHARACTER";
  case TOKEN_TYPE_FP64:
    return "TOKEN_TYPE_FP64";
  case TOKEN_TYPE_FP32:
    return "TOKEN_TYPE_FP32";
  case TOKEN_TYPE_FP16:
    return "TOKEN_TYPE_FP16";
  case TOKEN_TYPE_VOID:
    return "TOKEN_TYPE_VOID";
  case TOKEN_EQU:
    return "TOKEN_EQU";
  case TOKEN_XOREQ:
    return "TOKEN_XOREQ";
  case TOKEN_ANDEQ:
    return "TOKEN_ANDEQ";
  case TOKEN_OREQ:
    return "TOKEN_OREQ";
  case TOKEN_PLUSEQ:
    return "TOKEN_PLUSEQ";
  case TOKEN_MINUSEQ:
    return "TOKEN_MINUSEQ";
  case TOKEN_MODULOEQ:
    return "TOKEN_MODULOEQ";
  case TOKEN_ASTERISKEQ:
    return "TOKEN_ASTERISKEQ";
  case TOKEN_BACKSLASHEQ:
    return "TOKEN_BACKSLASHEQ";
  case TOKEN_SHIFTRIGHTEQU:
    return "TOKEN_SHIFTRIGHTEQU";
  case TOKEN_SHIFTLEFTEQU:
    return "TOKEN_SHIFTLEFTEQU";
  case TOKEN_SHIFTRIGHT:
    return "TOKEN_SHIFTRIGHT";
  case TOKEN_SHIFTLEFT:
    return "TOKEN_SHIFTLEFT";
  case TOKEN_OR:
    return "TOKEN_OR";
  case TOKEN_XOR:
    return "TOKEN_XOR";
  case TOKEN_AND:
    return "TOKEN_AND";
  case TOKEN_BIT_NOT:
    return "TOKEN_BIT_NOT";
  case TOKEN_GREATER:
    return "TOKEN_GREATER";
  case TOKEN_LESS:
    return "TOKEN_LESS";
  case TOKEN_GREATEROREQ:
    return "TOKEN_GREATEROREQ";
  case TOKEN_LESSOREQ:
    return "TOKEN_LESSOREQ";
  case TOKEN_EXCLAM:
    return "TOKEN_EXCLAM";
  case TOKEN_EXCLAMEQ:
    return "TOKEN_EXCLAMEQ";
  case TOKEN_EQEQ:
    return "TOKEN_EQEQ";
  case TOKEN_OROR:
    return "TOKEN_OROR";
  case TOKEN_ANDAND:
    return "TOKEN_ANDAND";
  case TOKEN_MODULO:
    return "TOKEN_MODULO";
  case TOKEN_PLUS:
    return "TOKEN_PLUS";
  case TOKEN_MINUS:
    return "TOKEN_MINUS";
  case TOKEN_ASTERISK:
    return "TOKEN_ASTERISK";
  case TOKEN_BACKSLASH:
    return "TOKEN_BACKSLASH";
  case TOKEN_PLUSPLUS:
    return "TOKEN_PLUSPLUS";
  case TOKEN_MINUSMINUS:
    return "TOKEN_MINUSMINUS";
  case TOKEN_SEMICOLON:
    return "TOKEN_SEMICOLON";
  case TOKEN_WHILE:
    return "TOKEN_WHILE";
  case TOKEN_FOR:
    return "TOKEN_FOR";
  case TOKEN_IF:
    return "TOKEN_IF";
  case TOKEN_ELSE:
    return "TOKEN_ELSE";
  case TOKEN_FUNCTION:
    return "TOKEN_FUNCTION";
  case TOKEN_RETURN:
    return "TOKEN_RETURN";
  case TOKEN_SWITCH:
    return "TOKEN_SWITCH";
  case TOKEN_CASE:
    return "TOKEN_CASE";
  case TOKEN_DEFAULT:
    return "TOKEN_DEFAULT";
  case TOKEN_BREAK:
    return "TOKEN_BREAK";
  case TOKEN_CONTINUE:
    return "TOKEN_CONTINUE";
  case TOKEN_STATIC:
    return "TOKEN_STATIC";
  case TOKEN_CONSTANT:
    return "TOKEN_CONSTANT";
  case TOKEN_TYPE:
    return "TOKEN_TYPE";
  case TOKEN_ENUM:
    return "TOKEN_ENUM";
  case TOKEN_LPAREN:
    return "TOKEN_LPAREN";
  case TOKEN_RPAREN:
    return "TOKEN_RPAREN";
  case TOKEN_LBRACE:
    return "TOKEN_LBRACE";
  case TOKEN_RBRACE:
    return "TOKEN_RBRACE";
  case TOKEN_LBRACKET:
    return "TOKEN_LBRACKET";
  case TOKEN_RBRACKET:
    return "TOKEN_RBRACKET";
  case TOKEN_APOST:
    return "TOKEN_APOST";
  case TOKEN_QUOTE:
    return "TOKEN_QUOTE";
  case TOKEN_QUESTION:
    return "TOKEN_QUESTION";
  case TOKEN_COMMA:
    return "TOKEN_COMMA";
  case TOKEN_PERIOD:
    return "TOKEN_PERIOD";
  case TOKEN_RIGHT_ARROW:
    return "TOKEN_RIGHT_ARROW";
  case TOKEN_COLON:
    return "TOKEN_COLON";
  case TOKEN_LITERAL_STRING:
    return "TOKEN_LITERAL_STRING";
  case TOKEN_LITERAL_CHARACTER:
    return "TOKEN_LITERAL_CHARACTER";
  case TOKEN_LITERAL_HEX:
    return "TOKEN_LITERAL_HEX";
  case TOKEN_LITERAL_OCTAL:
    return "TOKEN_LITERAL_OCTAL";
  case TOKEN_LITERAL_BINARY:
    return "TOKEN_LITERAL_BINARY";
  case TOKEN_LITERAL_NUMERIC:
    return "TOKEN_LITERAL_NUMERIC";
  case TOKEN_LITERAL_FLOAT:
    return "TOKEN_LITERAL_FLOAT";
  case TOKEN_EOF:
    return "TOKEN_EOF";
  case TOKEN_TRUE:
    return "TOKEN_TRUE";
  case TOKEN_FALSE:
    return "TOKEN_FALSE";
  case TOKEN_NULL:
    return "TOKEN_NULL";

  case TOKEN_IDENT:
    return "TOKEN_IDENT";
  case TOKEN_ERROR:
    return "TOKEN_ERROR";

  default:
    return "TOKEN_UNKNOWN";
  }
}

} // namespace LiminalTokens
