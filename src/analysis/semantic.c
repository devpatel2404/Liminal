#include "./semantic.h"
#include "../diagnostics/print_output.h"
#include "../general/checkallocation.h"
#include "../general/stack.h"
#include "./caster/cast.c"
#include "./checker/check.h"
#include "./inferencer/inference.h"
#include "./resolver/resolver.h"
#include <alloca.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void analysis(ArenaAlloc *alloc, ASTNode *node, Diagnostic *diagnostic) {
  if (node->as.program.decl->size == 0) {
    printf("Program node is empty check statements.\n");
    return;
  }

  Analyze *analyzer = arena_malloc(alloc, sizeof(Analyze));
  analyzer->alloc = alloc;
  analyzer->diagnostic = diagnostic;
  analyzer->current_function = arena_malloc(alloc, sizeof(CurrentFunction));
  analyzer->scope_stack = make_stack(analyzer->alloc, 16);
  analyzer->user_types = hashmap_new(sizeof(UserType *), 0, 0, 0, type_hash,
                                     type_compare, NULL, NULL);

  first_pass(analyzer, node);
  resolver(analyzer, node);
  inference(analyzer, node);
  check(analyzer, node);
  cast(analyzer, node);

  while (!is_empty(analyzer->scope_stack)) {
    exit_scope(analyzer);
  }
}

void first_pass(Analyze *analyzer, ASTNode *node) {
  enter_scope(analyzer);
  bool func_declared = false;
  List *children = node->as.program.decl;

  for (size_t i = 0; i < children->size; i++) {
    ASTNode *child = get_item(children, i);

    if (child->nodetype == TypeCreation) {
      resolve_type(analyzer, child);
    } else if (child->nodetype == EnumCreation) {
      resolve_enum(analyzer, child);
    } else if (child->nodetype == Declaration) {
      if (func_declared) {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "cannot have global delcarations after function declarations",
                  child->start, child->start, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
      }

      bool t = declare_symbol(analyzer, child);
      if (!t) {
        ASTNode *prev_def = lookup_symbol(analyzer, child, SCOPE_ALL);
        ASTNode *curr_def = child;
        uint32_t p_start, p_end, c_start, c_end;

        get_start_and_end_name(curr_def, &c_start, &c_end);
        get_start_and_end_name(prev_def, &p_start, &p_end);

        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "identifier was already defined", c_start, c_end - 1, p_start,
                  p_end);
      }
    } else if (child->nodetype == Func) {
      func_declared = true;
      bool t = declare_symbol(analyzer, child);
      if (child->type.base == TYPE_USER) {
        child->type.resolved_type = find_type(
            analyzer, &(UserType){.name = child->type.name->characters});
      }

      if (!t) {
        ASTNode *prev_def = lookup_symbol(analyzer, child, SCOPE_ALL);
        ASTNode *curr_def = child;
        uint32_t p_start, p_end, c_start, c_end;

        get_start_and_end_name(curr_def, &c_start, &c_end);
        get_start_and_end_name(prev_def, &p_start, &p_end);

        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "identifier was already defined", c_start, c_end - 1, p_start,
                  p_end);
      }
    }
  }
}

void resolve_type(Analyze *analyzer, ASTNode *node) {
  if (!node->as.tc.type_name || !node->as.tc.type_name->value) {
    return;
  }

  UserType *type = arena_malloc(analyzer->alloc, sizeof(UserType));
  type->name = node->as.tc.type_name->value;
  if (!declare_type(analyzer, type)) {
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
              "type was previously defined", node->start, node->end - 1,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    return;
  }

  type->type = USER_TYPE;
  type->field_map = hashmap_new(sizeof(Field *), 0, 0, 0, field_hash,
                                field_compare, NULL, NULL);
  size_t size = (node->as.tc.fields) ? node->as.tc.fields->size : 0;
  for (size_t i = 0; i < size; i++) {
    ASTNode *field = get_item(node->as.tc.fields, i);
    Field *type_field = arena_malloc(analyzer->alloc, sizeof(Field));
    type_field->offset = (uint32_t)i;
    type_field->name = field->as.decl.name->value;

    if (field->type.name != NULL && field->type.base == TYPE_USER) {
      field->type.resolved_type = find_type(
          analyzer, &(UserType){.name = field->type.name->characters});
    }

    type_field->type = field->type;
    if (!declare_field(type->field_map, type_field)) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "field with same name was previosuly defined", field->start,
                field->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      continue;
    }

    insert_item(analyzer->alloc, type->fields, type_field);
  }

  return;
}

void resolve_enum(Analyze *analyzer, ASTNode *node) {
  if (!node->as.ec.enum_name || !node->as.ec.enum_name->value) {
    return;
  }

  UserType *Enum = arena_malloc(analyzer->alloc, sizeof(UserType));
  Enum->name = node->as.ec.enum_name->value;
  Enum->type = USER_ENUM;
  if (!declare_type(analyzer, Enum)) {
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
              "type was previously defined", node->start, node->start,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
  }

  Enum->field_map = hashmap_new(sizeof(Field *), 0, 0, 0, field_hash,
                                field_compare, NULL, NULL);
  size_t size = (node->as.ec.enum_vals) ? node->as.ec.enum_vals->size : 0;
  for (size_t i = 0; i < size; i++) {
    ASTNode *ev = get_item(node->as.ec.enum_vals, i);
    Field *enum_val = arena_malloc(analyzer->alloc, sizeof(Field));
    ev->as.ev.val = i;
    enum_val->offset = (uint32_t)i;
    enum_val->type.resolved_type = Enum;
    enum_val->type.base = TYPE_USER;
    enum_val->name = ev->as.ev.val_str->value;
    if (!declare_field(Enum->field_map, enum_val)) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "enum value with same name was already defined", ev->start,
                ev->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      continue;
    }

    insert_item(analyzer->alloc, Enum->fields, enum_val);
  }

  return;
}
