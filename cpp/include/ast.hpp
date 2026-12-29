#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

using std::string;
using std::vector;

namespace LiminalAst {

inline constexpr uint32_t invalid_pos = std::numeric_limits<uint32_t>::max();

struct Node;
struct SSAValue;
struct UserType;

struct Span {
  uint32_t start = invalid_pos;
  uint32_t end = invalid_pos;
};

enum class DeclFlags : uint8_t {
  none = 0,
  global = 1 << 1,
  initialized = 1 << 2,
  inline_init = 1 << 3,
  constant_value = 1 << 4,
  constant_modifier = 1 << 5,
  used = 1 << 6,
  static_storage = 1 << 7,
};

constexpr DeclFlags operator|(DeclFlags a, DeclFlags b) noexcept {
  return static_cast<DeclFlags>(static_cast<uint8_t>(a) |
                                static_cast<uint8_t>(b));
}

constexpr DeclFlags operator&(DeclFlags a, DeclFlags b) noexcept {
  return static_cast<DeclFlags>(static_cast<uint8_t>(a) &
                                static_cast<uint8_t>(b));
}

constexpr DeclFlags &operator|=(DeclFlags &a, DeclFlags b) noexcept {
  a = a | b;
  return a;
}

constexpr bool has_flag(DeclFlags flags, DeclFlags test) noexcept {
  return (flags & test) != DeclFlags::none;
}

enum class BaseType : uint8_t {
  boolean,
  uint8,
  uint16,
  uint24,
  uint32,
  uint48,
  uint64,
  int8,
  int16,
  int24,
  int32,
  int48,
  int64,
  fp16,
  fp32,
  fp64,
  string,
  character,
  void_type,
  invalid,
  unresolved,
  null_type,
  user,
};

enum class Qualifier : uint8_t {
  regular,
  const_qual,
  static_qual,
  async_qual,
  volatile_qual,
  thread_local_qual,
  private_qual,
};

enum class UserTypeKind : uint8_t {
  enum_type,
  struct_type,
  enum_member,
};

enum class ErrorKind : uint8_t {
  unexpected_token,
  missing_token,
  max_depth,
  recovered,
};

using NodePtr = std::unique_ptr<Node>;
using NodeList = vector<NodePtr>;

struct TypeInfo {
  BaseType base = BaseType::unresolved;
  vector<Qualifier> qualifiers = {}; // have multiple 0 == regular
  uint8_t pointer_depth = 0;
  string name;
  const UserType *resolved_type = nullptr;
  NodeList dimensions;
};

struct Field {
  string name;
  TypeInfo type;
  uint32_t offset = 0;
  // init value ?
};

struct UserType {
  UserTypeKind kind = UserTypeKind::struct_type;
  string name;
  vector<Field> fields;
};

struct Program {
  NodeList declarations;
};

struct Parameter {
  TypeInfo type;
  string name;
  Span name_span;
};

struct Function {
  TypeInfo return_type;
  string name;
  Span name_span;
  vector<Parameter> params;
  NodePtr body;
  bool is_declaration = false;
};

struct Block {
  NodeList statements;
  uint8_t flags;
};

struct TypeDecl {
  string name;
  Span name_span;
  vector<Field> fields;
};

struct EnumMember {
  string name;
  Span name_span;
  std::optional<uint64_t> explicit_value;
};

struct EnumDecl {
  string name;
  Span name_span;
  vector<EnumMember> members;
};

struct Declarator {
  TypeInfo type;
  string name;
  Span name_span;
  DeclFlags flags = DeclFlags::none;
  uint16_t scope_level = 0;
  NodePtr initializer;
};

struct VarDeclStmt {
  NodeList declarators;
};

struct ExprStmt {
  NodeList expressions;
};

struct EmptyStmt {};

struct ReturnStmt {
  TypeInfo type; // filled in analysis
  NodePtr value;
};

struct IfStmt {
  NodePtr condition;
  NodePtr then_branch;
  NodePtr else_branch;
};

struct ForStmt {
  NodeList initializers;
  NodePtr condition;
  NodeList updates;
  NodePtr body;
};

struct WhileStmt {
  NodePtr condition;
  NodePtr body;
};

struct CaseArm {
  NodePtr label; // nullptr for `default` errornode for case with no label
  NodeList statements;
  Span span;
};

struct SwitchStmt {
  NodePtr condition;
  vector<CaseArm> arms;
};

struct BreakStmt {};

struct ContinueStmt {};

struct BinaryExpr {
  TypeInfo type; // analysis else how would type checking work
  string op;
  NodePtr lhs;
  NodePtr rhs;
};

struct UnaryExpr {
  TypeInfo type;
  string op;
  NodePtr operand;
  bool postfix = false;
};

struct MemberExpr {
  TypeInfo info;
  NodePtr object;
  string member;
  Span member_span;
  bool arrow = false;
};

struct IndexExpr {
  TypeInfo info;
  NodePtr target;
  NodePtr index;
};

struct CallExpr {
  TypeInfo info;
  string func_name;
  NodePtr callee;
  NodeList arguments;
};

struct CastExpr {
  TypeInfo target_type;
  NodePtr expr;
  bool explicit_cast = true;
};

struct LiteralExpr {
  TypeInfo info;
  string raw;
};

struct ArrayLiteralExpr {
  TypeInfo info;
  NodeList elements;
};

// type matching ?
struct FieldInit {
  TypeInfo info; // when matching it to a type
  std::optional<string> name;
  NodePtr value;
  Span span;
};

struct InstanceExpr {
  TypeInfo info; // need to match it to a type
  vector<FieldInit> fields;
};

struct RefExpr {
  TypeInfo info;
  string name;
  const Node *declaration = nullptr;
  const SSAValue *ssa_value = nullptr;
};

struct ConstantExpr {
  TypeInfo info;
  uint64_t value = 0; // uint64_t is just for getting the max possible size
};

struct PhiNode {
  vector<NodePtr> incoming;
  const SSAValue *value = nullptr;
};

struct ErrorNode {
  ErrorKind kind = ErrorKind::unexpected_token;
  bool phantom = false;
  string message;
};

using Payload =
    std::variant<Program, Function, Block, TypeDecl, EnumDecl, Declarator,
                 VarDeclStmt, EmptyStmt, ExprStmt, ReturnStmt, IfStmt, ForStmt,
                 WhileStmt, SwitchStmt, BreakStmt, ContinueStmt, BinaryExpr,
                 UnaryExpr, MemberExpr, IndexExpr, CallExpr, CastExpr,
                 LiteralExpr, ArrayLiteralExpr, InstanceExpr, RefExpr,
                 ConstantExpr, PhiNode, ErrorNode>;

struct Node {
  Span span;
  Node *parent = nullptr;
  Payload payload;

  template <typename T> [[nodiscard]] T *get_if() noexcept {
    return std::get_if<T>(&payload);
  }

  template <typename T> [[nodiscard]] const T *get_if() const noexcept {
    return std::get_if<T>(&payload);
  }

  template <typename T> [[nodiscard]] bool holds() const noexcept {
    return std::holds_alternative<T>(payload);
  }
};

template <typename T, typename... Args>
[[nodiscard]] NodePtr make_node(Span span, Node *parent, Args &&...args) {
  auto node = std::make_unique<Node>();
  node->span = span;
  node->parent = parent;
  node->payload.template emplace<T>(std::forward<Args>(args)...);
  if (auto *fn = node->get_if<Function>(); fn && fn->body) {
    fn->body->parent = node.get();
  }
  return node;
}

[[nodiscard]] std::string_view to_string(BaseType type) noexcept;
[[nodiscard]] std::string_view node_kind_name(const Node &node) noexcept;
[[nodiscard]] std::optional<size_t> size_bytes(BaseType type) noexcept;
[[nodiscard]] bool is_floating(BaseType type) noexcept;
[[nodiscard]] bool is_integral(BaseType type) noexcept;
[[nodiscard]] bool is_signed(BaseType type) noexcept;
[[nodiscard]] string format_type(const TypeInfo &type);

} // namespace LiminalAst
