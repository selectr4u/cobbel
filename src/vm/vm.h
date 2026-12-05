#pragma once

#include "types.h"

#define COBBEL_MAX_BYTECODE_SIZE 1024 * 1024
#define COBBEL_MAX_STACK_SIZE 1024 * 1024

enum cobbel_run_status {
  COBBEL_OK,
  COBBEL_ERROR,
};

/* forward declaration so can be used by the foreign func */
struct cobbel_vm;

typedef int (*cobbel_vm_foreign_func)(struct cobbel_vm *vm, unsigned int nargs);

/* cobbel vm structure that holds all current data */
struct cobbel_vm {
  u32 pc;
  int stack_capacity;
  int stack_top;
  int stack_restricted_bottom;
  cobbel_object *stack;
  char error[256];
  int halt;
  /* for the bytecode that gets ran */
  u8 *bytecode;
  u64 bytecode_size;
  /* for the labels */
  u32 *label_ids;
  u32 label_size;
  /* for the foreign functions */
  cobbel_vm_foreign_func *foreign_funcs;
  u32 foreign_funcs_size;
};

typedef struct cobbel_vm cobbel_vm;

cobbel_vm *cobbel_vm_new(unsigned int stack_capacity,
                         unsigned int label_capacity,
                         unsigned int foreign_func_capacity);
/* register foreign function */
enum cobbel_run_status cobbel_vm_register_ffunc(
    cobbel_vm *cobbel_vm, unsigned int id,
    cobbel_vm_foreign_func function); // TODO -> change to enforce function spec
enum cobbel_run_status cobbel_vm_run_bytecode(cobbel_vm *cobbel_vm,
                                              u8 *bytecode, u64 size);
char *cobbel_vm_get_error(cobbel_vm *cobbel_vm);
void cobbel_vm_free(cobbel_vm *cobbel_vm);
int cobbel_stack_pop(cobbel_vm *vm, cobbel_object *out);
int cobbel_stack_push(cobbel_vm *vm, cobbel_object object);
