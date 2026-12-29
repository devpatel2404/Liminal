#include "../include/token.hpp"
#include <iostream>

using namespace LiminalTokens;
using std::cout;
using std::endl;

void print_lexer_output(vector<Token> tokens) {
  cout << "Tokens: " << endl;
  for (Token t : tokens) {
    cout << "Token Start: " << t.start << ", End: " << t.end
         << ", Type: " << token_type_to_string(t.type) << ", Value: " << t.value
         << endl;
  }
}
