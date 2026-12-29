#include "../include/diagnostic.hpp"
#include "../include/token.hpp"
#include <cstdint>
#include <fstream>
#include <sstream>

using namespace LiminalTokens;
using namespace LiminalDiagnostic;

namespace LiminalLexer {

class Lexer {
public:
  Diagnostic diag;
  string filename;
  vector<Token> tokens;

  Lexer(string name, Diagnostic diag) : diag(diag), filename(name) {
    std::ifstream file(name);
    if (!file) {
      std::cerr << "file could not open properly" << std::endl;
      exit(1);
    }

    std::stringstream stream;
    tokens = {};
    stream << file.rdbuf();
    buffer = stream.str();
    pos = 0;
  }

  void tokenize();

private:
  string buffer;
  string currentline;
  uint32_t pos;

  void advance();
  void read_string();
  void read_number();
  void read_identifier();
  void burn_rest_line();
  TokenType match_keyword(std::string value);
  TokenType get_token_type(string value);
  TokenType get_number_type(string number);
  bool valid_in_number(char c);
  bool valid_in_identifier(char c);
  bool is_ident_start(unsigned char ch) noexcept;
  bool is_letter(char c);
  bool is_digit(char c);
  bool not_second(char c);
  bool not_double(char c);
  bool at_end();
  void add_line_to_diag();
};

} // namespace LiminalLexer
