#include "../diagnostics/diagnostic.h"
#include "../general/character_list.h"
#include "../general/hashmap.h"
#include "../general/list.h"
#include "./token.h"
#include <stdbool.h>
#include <stdint.h>

#ifndef AST_H
#define AST_H

#ifdef __cplusplus
extern "C" {
#endif

// variables
#define STATIC_FLAG 0x80
#define USED_FLAG 0x40
#define CONSTANT_MODIFIER_FLAG 0x20
#define CONSTANT_VALUE_FLAG 0x10
#define INLINE_INIT_FLAG 0x08
#define INITALIZED_FLAG 0x04
#define GLOBAL_FLAG 0x02

#define pointer_size sizeof(void *)

typedef struct LiminalType LiminalType;
typedef struct ASTNode ASTNode;
typedef struct SSAValue SSAValue;

typedef struct hashmap Hashmap;

// typedef this
enum RecoveryContext {
  LIMINAL_PARSER_STATEMENT_CONTEXT,
  LIMINAL_PARSER_ARRAY_CONTEXT,
  LIMINAL_PARSER_IF_CONTEXT,
  LIMINAL_PARSER_RETURN_CONTEXT,
  LIMINAL_PARSER_FUNCTION_CALL_CONTEXT,
  LIMINAL_PARSER_FUNCTION_DEFINITION_CONTEXT,
  LIMINAL_PARSER_DECLARATION_CONTEXT,
  LIMINAL_PARSER_BLOCK_CONTEXT,
  LIMINAL_PARSER_EXPRESSION_CONTEXT,
  LIMINAL_PARSER_PARAMETER_LIST_CONTEXT,
  LIMINAL_PARSER_CALL_LIST_CONTEXT,
  LIMINAL_PARSER_BINARY_CONTEXT,
  LIMINAL_PARSER_UNARY_CONTEXT,
  LIMINAL_FOR_LOOP_ITERATION_CONTEXT,
};

typedef enum LiminalTypes {
  TYPE_BOOLEAN,
  TYPE_UINT8,
  TYPE_UINT16,
  TYPE_UINT24,
  TYPE_UINT32,
  TYPE_UINT48,
  TYPE_UINT64,
  TYPE_INT8,
  TYPE_INT16,
  TYPE_INT24,
  TYPE_INT32,
  TYPE_INT48,
  TYPE_INT64,
  TYPE_FP16, // new
  TYPE_FP32, // new
  TYPE_FP64, // new
  TYPE_STRING,
  TYPE_CHARACTER,
  TYPE_VOID,

  TYPE_INVALID,
  TYPE_UNRESOLVED,
  TYPE_NULL,
  TYPE_USER, // this is user generated
} LiminalBaseType;

typedef enum {
  USER_ENUM,
  USER_TYPE,
  USER_ENUM_MEMBER,
} LiminalUserTypes;

typedef struct UserType UserType;

struct LiminalType {
  LiminalBaseType base;
  uint8_t depth;
  CharacterList *name;
  UserType *resolved_type; //  change this
  List *dimensions;
};

typedef struct {
  char *name;
  LiminalType type;
  uint32_t offset;
} Field;

struct UserType {
  LiminalUserTypes type;
  char *name;
  List *fields;
  Hashmap *field_map;
};

// Declarelist node
typedef enum LiminalASTType {
  Program,
  Func,
  Block,
  TypeCreation,    // dont
  EnumCreation,    // dont
  EnumValue,       // dont
  DeclarationList, // dont
  Declaration,     //
  Reference,
  If,
  ElseBlock, // dont
  Return,    //
  ExprStmt,  // dont
  Binary,
  Unary,
  FunctionCall,
  Literal,
  ArrayLiteral,  // need to add
  Instance,      // dont ? check on my usage
  InstanceField, // dont
  Cast,
  Error,         // Dont
  ConstantValue, // dont
  ForLoop,       // dont
  WhileLoop,     // dont
  Switch,        // dont
  Case,          // dont
  Break,         // dont
  Continue,      // dont
  Phi
} LiminalASTType;

// change instance to something else
typedef struct {
  ASTNode *node;
  List *merge_vals;
  SSAValue *value;
} PhiNode;

typedef struct {
  List *field;
} InstanceNode;

typedef struct {
  Token *field_name;
  ASTNode *val;
} InstanceFieldNode;

typedef struct {
  Token *type_name;
  List *fields;
} TypeCreationNode;

typedef struct {
  Token *enum_name;
  List *enum_vals;
} EnumCreationNode;

typedef struct {
  Token *val_str;
  uint64_t val;
} EnumValueNode;

typedef struct {
  List *inits;
  ASTNode *cond;
  List *iteration;
  ASTNode *block;
  uint32_t clause_end;
} ForNode;

typedef struct {
  List *expr;
} ExprStmtNode;

typedef struct {
  List *decls;
} DeclarationListNode;

typedef struct {
  ASTNode *cond;
  ASTNode *block;
  size_t cond_end;
} WhileNode;

typedef struct {
  ASTNode *cond;
  ASTNode *block;
} CaseNode;

// cases ->
typedef struct {
  ASTNode *cond;
  List *cases;
  ASTNode *dft; // seperate default
} SwitchNode;

typedef struct {
  uint64_t val;
} ConstantNode;
//  for the constant folding phase

typedef struct {
  ASTNode *condition;
  ASTNode *block;
  ASTNode *else_part;
} IfNode;

typedef struct {
  ASTNode *left;
  ASTNode *right;
  Token *op;
} BinaryNode;

typedef struct {
  ASTNode *operand;
  Token *op;
  bool order;
} UnaryNode;

typedef struct {
  List *statements;
  uint8_t flags; // has return, break, continue
} BlockNode;

typedef struct {
  Token *literal;
} LiteralNode;

typedef struct {
  List *elements;
} ArrayLiteralNode;

typedef struct {
  List *elements;
  uint32_t rows;
  uint32_t cols;
} MatrixLiteral;

typedef struct {
  List *elements;
  List *dimensions;
} NDMatrixLiteral;

typedef struct {
  ASTNode *expr;
  bool is_explicit;
} CastNode;

typedef struct {
  Token *name;
  uint8_t flags;
  ASTNode *init;

  uint16_t scope_level;
} DeclarationNode;

typedef struct {
  Token *name;
  ASTNode *dec_node;
  SSAValue *val;
} ReferenceNode;

typedef struct {
  bool is_phantom;
} ErrorNode;

typedef struct {
  Token *name;
  uint32_t decl_end;
  List *param_list;
  ASTNode *func_block; //
} FunctionNode;

typedef struct {
  ASTNode *return_val;
} ReturnNode;

typedef struct {
  ASTNode *func_ref;
  Token *func_name;
  List *arguments; //
} FunctionCallNode;

typedef struct {
  List *decl;
} ProgramNode;

struct ASTNode {
  LiminalASTType nodetype;
  LiminalType type;
  ASTNode *parent;
  uint32_t start;
  uint32_t end;

  union {
    // change names, minor
    ProgramNode program;
    FunctionNode func;
    TypeCreationNode tc;
    EnumCreationNode ec;
    EnumValueNode ev;
    BlockNode block;
    DeclarationListNode decls;
    DeclarationNode decl;
    ReferenceNode ref;
    IfNode if_stmt;
    ForNode for_loop;
    WhileNode while_loop;
    SwitchNode switch_stmt;
    CaseNode case_stmt;
    ExprStmtNode expr_stmt;
    ReturnNode ret;
    BinaryNode binary;
    UnaryNode unary;
    InstanceNode inst;
    InstanceFieldNode inst_field;
    FunctionCallNode func_call;
    LiteralNode lit;
    ArrayLiteralNode arr_lit;
    MatrixLiteral mat_lit;
    CastNode cast;
    ErrorNode error;
    ConstantNode constant;
    NDMatrixLiteral nd_mat_lit;
    PhiNode phi;
  } as;
};

LiminalBaseType token_type_to_liminal(TokenType type);

char *get_name_from_node(ASTNode *node);
const char *get_ast_type(ASTNode *node);

size_t liminal_type_size(LiminalBaseType type);
bool is_float_type(LiminalType type);

bool is_integer_type(LiminalBaseType type); // ast.c
bool is_type_signed(LiminalBaseType type);  // ast.c

const char *liminal_type_to_string(LiminalBaseType lim_type);
char *make_type_string(ArenaAlloc *alloc, LiminalType type);

uint32_t type_val(LiminalBaseType type);
bool is_intra_type(LiminalBaseType type1, LiminalBaseType type2);

/*
char *make_type_string_deep(ArenaAlloc *alloc, Diagnostic *diagnostic,
                            LiminalType type);
*/

#ifdef __cplusplus
}
#endif

#endif
