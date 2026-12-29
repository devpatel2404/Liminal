#include "./diagnostic/print_output.hpp"
#include "./lexer/lexer.hpp"
#include "./parser/parser.hpp"
#include "include/diagnostic.hpp"

using LiminalLexer::Lexer;
using LiminalParser::Parser;

int main(int argc, char **argv) {
  if (argc == 1) {
    printf("Need to type file names to compile.\n");
    return 1;
  }

  for (int i = 1; i < argc; i++) {
    Diagnostic diagnostic = Diagnostic(argv[i]);
    Lexer lex(argv[i], diagnostic);
    lex.tokenize();
    printf("Lexer finished.\n\n");
    print_lexer_output(lex.tokens);
    // print_line_list(line);
    Parser parse(lex.tokens);
    parse.parse();
  }
}
