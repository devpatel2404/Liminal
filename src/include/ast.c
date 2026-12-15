#include "./ast.h"

LiminalBaseType token_type_to_liminal(TokenType type) {
  switch (type) {
  case TOKEN_TYPE_INT8:
    return TYPE_INT8;
  case TOKEN_TYPE_INT16:
    return TYPE_INT16;
  case TOKEN_TYPE_INT24:
    return TYPE_INT24;
  case TOKEN_TYPE_INT32:
    return TYPE_INT32;
  case TOKEN_TYPE_INT48:
    return TYPE_INT48;
  case TOKEN_TYPE_INT64:
    return TYPE_INT64;
  case TOKEN_TYPE_UINT8:
    return TYPE_UINT8;
  case TOKEN_TYPE_UINT16:
    return TYPE_UINT16;
  case TOKEN_TYPE_UINT24:
    return TYPE_UINT24;
  case TOKEN_TYPE_UINT32:
    return TYPE_UINT32;
  case TOKEN_TYPE_UINT48:
    return TYPE_UINT48;
  case TOKEN_TYPE_UINT64:
    return TYPE_INT64;
  case TOKEN_TYPE_BOOLEAN:
    return TYPE_BOOLEAN;
  case TOKEN_TYPE_STRING:
    return TYPE_STRING;
  case TOKEN_TYPE_CHARACTER:
    return TYPE_CHARACTER;
  case TOKEN_TYPE_FP16:
    return TYPE_FP16;
  case TOKEN_TYPE_FP32:
    return TYPE_FP32;
  case TOKEN_TYPE_FP64:
    return TYPE_FP64;
  case TOKEN_TYPE_VOID:
    return TYPE_VOID;
  case TOKEN_LITERAL_STRING:
  case TOKEN_TRUE:
  case TOKEN_FALSE:
    return TYPE_BOOLEAN;
  case TOKEN_LITERAL_BINARY:
  case TOKEN_LITERAL_HEX:
  case TOKEN_LITERAL_NUMERIC:
  case TOKEN_LITERAL_OCTAL:
    return TYPE_INT32;
  default:
    return TYPE_INVALID;
  }
}

char *get_name_from_node(ASTNode *node) {
  if (!node) {
    return NULL;
  }

  if (node->nodetype == Declaration && node->as.decl.name) {
    return node->as.decl.name->value;
  }

  if (node->nodetype == Func && node->as.func.name) {
    return node->as.func.name->value;
  }

  if (node->nodetype == FunctionCall && node->as.func_call.func_name) {
    return node->as.func_call.func_name->value;
  }

  if (node->nodetype == Reference && node->as.ref.name) {
    return node->as.ref.name->value;
  }

  if (node->nodetype == TypeCreation && node->as.tc.type_name) {
    return node->as.tc.type_name->value;
  }

  if (node->nodetype == EnumCreation && node->as.ec.enum_name) {
    return node->as.ec.enum_name->value;
  }

  if (node->nodetype == EnumValue && node->as.ev.val_str) {
    return node->as.ev.val_str->value;
  }

  if (node->nodetype == Phi) {
    return get_name_from_node(node->as.phi.node);
  }

  return NULL;
}

const char *get_ast_type(ASTNode *node) {
  if (!node) {
    return "NULL";
  }

  switch (node->nodetype) {
  case Program:
    return "Program";
  case Func:
    return "Function";
  case Block:
    return "Block";
  case TypeCreation:
    return "TypeCreation";
  case EnumCreation:
    return "EnumCreation";
  case EnumValue:
    return "EnumValue";
  case DeclarationList:
    return "Declaration";
  case Declaration:
    return "Declaration";
  case Reference:
    return "Reference";
  case ForLoop:
    return "For";
  case WhileLoop:
    return "While";
  case Switch:
    return "Switch";
  case Case:
    return "Case";
  case Break:
    return "Break";
  case Continue:
    return "Continue";
  case If:
    return "If";
  case ElseBlock:
    return "ElseBlock";
  case Return:
    return "Return";
  case ExprStmt:
    return "ExprStmt";
  case Binary:
    return "Binary";
  case Unary:
    return "Unary";
  case FunctionCall:
    return "FunctionCall";
  case Literal:
    return "Literal";
  case ArrayLiteral:
    return "ArrayLiteral";
  case Instance:
    return "Instance";
  case InstanceField:
    return "InstanceField";
  case Cast:
    return "Cast";
  case Error:
    return "Error";
  case Phi:
    return "PHI";
  case ConstantValue:
    return "Constant";
  }
}

size_t liminal_type_size(LiminalBaseType type) {
  switch (type) {
  case TYPE_BOOLEAN:
  case TYPE_INT8:
  case TYPE_UINT8:
    return 1;
  case TYPE_INT16:
  case TYPE_UINT16:
  case TYPE_FP16:
    return 2;
  case TYPE_INT24:
  case TYPE_UINT24:
    return 3;
  case TYPE_INT32:
  case TYPE_UINT32:
  case TYPE_CHARACTER:
  case TYPE_FP32:
    return 4;
  case TYPE_INT48:
  case TYPE_UINT48:
    return 6;
  case TYPE_INT64:
  case TYPE_UINT64:
  case TYPE_FP64:
    return 8;
  case TYPE_STRING:
    return 9;
  default:
    return 0;
  }
}

bool is_float_type(LiminalType type) {
  switch (type.base) {
  case TYPE_FP16:
  case TYPE_FP32:
  case TYPE_FP64:
    return true;
  default:
    return false;
  }
}

bool is_integer_type(LiminalBaseType type) {
  switch (type) {
  case TYPE_BOOLEAN:
  case TYPE_INT8:
  case TYPE_UINT8:
  case TYPE_INT16:
  case TYPE_UINT16:
  case TYPE_INT24:
  case TYPE_UINT24:
  case TYPE_INT32:
  case TYPE_UINT32:
  case TYPE_CHARACTER:
  case TYPE_INT48:
  case TYPE_UINT48:
  case TYPE_INT64:
  case TYPE_UINT64:
    return true;
  default:
    return false;
  }
}

bool is_type_signed(LiminalBaseType type) {
  switch (type) {
  case TYPE_INT8:
  case TYPE_INT16:
  case TYPE_INT24:
  case TYPE_INT32:
  case TYPE_INT48:
  case TYPE_INT64:
    return true;
  default:
    return false;
  }
}

const char *liminal_type_to_string(LiminalBaseType lim_type) {
  switch (lim_type) {
  case TYPE_BOOLEAN:
    return "BOOLEAN";
  case TYPE_CHARACTER:
    return "CHARACTER";
  case TYPE_STRING:
    return "STRING";
  case TYPE_FP16:
    return "FP16";
  case TYPE_FP32:
    return "FP32";
  case TYPE_FP64:
    return "FP64";
  case TYPE_INT8:
    return "INT8";
  case TYPE_INT16:
    return "INT16";
  case TYPE_INT24:
    return "INT24";
  case TYPE_INT32:
    return "INT32";
  case TYPE_INT48:
    return "INT48";
  case TYPE_INT64:
    return "INT64";
  case TYPE_UINT8:
    return "UINT8";
  case TYPE_UINT16:
    return "UINT16";
  case TYPE_UINT24:
    return "UINT24";
  case TYPE_UINT32:
    return "UINT32";
  case TYPE_UINT48:
    return "UINT48";
  case TYPE_UINT64:
    return "UINT64";
  case TYPE_VOID:
    return "VOID";
  case TYPE_INVALID:
    return "INVALID";
  case TYPE_UNRESOLVED:
    return "UNRESOLVED";
  case TYPE_USER:
    return "USER";
  case TYPE_NULL:
    return "NULL";
  }

  return "";
}

char *make_type_string(ArenaAlloc *alloc, LiminalType type) {
  CharacterList *list;
  if (type.base == TYPE_USER) {
    list = create_character_list(alloc, 20);
    if (type.resolved_type) {
      append_string(alloc, list, type.resolved_type->name);
    } else {
      append_const_string(alloc, list, "user type not resolved");
    }

  } else {
    list = create_character_list(alloc, 20);
    append_const_string(alloc, list, liminal_type_to_string(type.base));
  }

  if (type.depth > 0) {
    insert_character(alloc, list, ' ');
    if (type.dimensions && type.dimensions->size > 0) {
      insert_character(alloc, list, '(');
    }

    for (uint8_t i = 0; i < type.depth; i++) {
      insert_character(alloc, list, '*');
    }

    if (type.dimensions && type.dimensions->size > 0) {
      insert_character(alloc, list, '(');
    }
  }

  if (type.dimensions && type.dimensions > 0) {
    for (size_t i = 0; i < type.dimensions->size; i++) {
      ASTNode *dim = get_item(type.dimensions, i);
      insert_character(alloc, list, '[');
      if (dim->nodetype == ConstantValue) {
        ConstantNode val = dim->as.constant;
        // print here
      }
      insert_character(alloc, list, ']');
    }
  }

  return list->characters;
}

// maybe use evaluator and make a more complex string

uint32_t type_val(LiminalBaseType type) {
  switch (type) {
  case TYPE_BOOLEAN:
    return 1;
  case TYPE_CHARACTER:
  case TYPE_UINT8:
  case TYPE_UINT16:
  case TYPE_UINT24:
  case TYPE_UINT32:
  case TYPE_UINT48:
  case TYPE_UINT64:
    return 3;
  case TYPE_INT8:
  case TYPE_INT16:
  case TYPE_INT24:
  case TYPE_INT32:
  case TYPE_INT48:
  case TYPE_INT64:
    return 4;
  case TYPE_FP16:
  case TYPE_FP32:
  case TYPE_FP64:
    return 5;
  case TYPE_STRING:
    return 6;
  case TYPE_VOID:
    return 7;
  case TYPE_USER:
    return 8;
  default:
    return 0;
  }
}

// are they of the same general family of types
bool is_intra_type(LiminalBaseType type1, LiminalBaseType type2) {
  return type_val(type1) == type_val(type2);
}
