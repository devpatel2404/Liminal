#include "../include/ast.hpp"
#include "../include/token.hpp"
#include <cstdint>
#include <map>
#include <stack>
#include <stdexcept>
#include <vector>

using namespace LiminalAst;
using namespace LiminalTokens;
using std::map;
using std::vector;

namespace LiminalAnalysis {

class Evaluator {};

// split {resolution, inferencing, (checking | casting)} and {CFG}
// can you have resolution just be recursive ?
class Analyzer {
  NodePtr root;

  Analyzer(NodePtr root) : root(std::move(root)) {
    if (!root->holds<Program>()) {
      std::invalid_argument("Analysis did not receive the root node");
    }

    analyze();
  }

  void analyze();

private:
  // add cfg
  uint32_t scope_level = 0;
  vector<map<string, NodePtr>> scope_stack;
  map<string, UserType> utypes; // holds enums and type names
  map<string, NodePtr> utypemembers;
  // holds typename::typefield and enummembers
  // typename::typefield allows for types to share the same field mostly for
  // inferencer

  // what can be casted (function call, expression, array, binary, unary,
  // CastExpr, LiteralExpr, InstanceExpr, Reference, Constant)
  bool is_fp(BaseType type);
  bool is_uint(BaseType type);
  bool is_int(BaseType type);
  bool valid_binary(TypeInfo ltype, TypeInfo rtype, TokenType op);
  bool valid_unary(TypeInfo utype, TokenType op);
  bool has_field(string name);
  void add_cast(TypeInfo casted_type, NodePtr castee);
  TypeInfo field_type(string name);
  void enter_scope();
  void exit_scope();
  void add_symbol(string name, NodePtr node); // will error its own errors
  NodePtr get_symbol(string name);
  NodePtr get_function_symbol(string name);
  void resolution();
  void inference();
  void check();
};

} // namespace LiminalAnalysis
