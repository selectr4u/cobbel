/* all possible cobbel vm operations */
#include "vm.h"
#include "../debug.h"
#include "types.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEBUG

enum operations {
  /* pop */
  OP_POP,
  /* duplicating */
  OP_DUP,
  /* halt */
  OP_HALT,
  /* display */
  OP_PRINT,
  /* label and branching */
  OP_LABEL,
  OP_GOTO,
  OP_JGZ,
  OP_JEZ,
  OP_JLZ,
  OP_JGEZ,
  /* get stack top */
  OP_GET_STACK_TOP,
  OP_GET_STACK_RESTRICTION,
  /* restrict stack and restore */
  OP_RESTRICT_STACK,
  OP_RESTORE_STACK,
  /* no op */
  OP_NOOP,
  /* operate on stacks */
  OP_ADD,
  OP_MUL,
  OP_SUB,
  OP_DIV,
  /* foreign call */
  OP_FCALL,
  /* all push types */
  OP_PUSH_U8,
  OP_PUSH_U16,
  OP_PUSH_U32,
  OP_PUSH_U64,
  OP_PUSH_S8,
  OP_PUSH_S16,
  OP_PUSH_S32,
  OP_PUSH_S64,
  OP_PUSH_F32,
  OP_PUSH_F64,
};

enum running_status {
  RUNNING,
  HALT,
};

typedef int (*vm_op_handler)(cobbel_vm *vm);

/* [--internal functions used by the VM--] */

/* sets the error + null terminates it [incase] */
static inline void vm_set_error(cobbel_vm *vm, char *err) {
  strncpy(vm->error, err, 255);
  vm->error[255] = '\0';
}

/* fetches byte */
static inline u8 fetch_u8(u8 *bytecode, int n) {
  /*printf("0x%02x\n", bytecode[n]);*/
  return bytecode[n];
}

/* fetches 2 bytes (LE) */
static inline u16 fetch_u16_le(u8 *bytecode, int n) {
  u8 b1, b2;
  u16 result;

  b1 = fetch_u8(bytecode, n);
  b2 = fetch_u8(bytecode, n + 1);

  result = ((u16)(b2 << 8) | (u16)(b1));

  return result;
};

/* fetches 4 bytes (LE) */
static inline u32 fetch_u32_le(u8 *bytecode, int n) {
  u8 b1, b2, b3, b4;
  u32 result;

  b1 = fetch_u8(bytecode, n);
  b2 = fetch_u8(bytecode, n + 1);
  b3 = fetch_u8(bytecode, n + 2);
  b4 = fetch_u8(bytecode, n + 3);

  result =
      ((u32)(b4 << 8 * 3) | (u32)(b3 << 8 * 2) | (u32)(b2 << 8) | (u32)(b1));

  return result;
};

/* fetches 8 bytes (LE) */
static inline u64 fetch_u64_le(u8 *bytecode, int n) {
  u8 b1, b2, b3, b4, b5, b6, b7, b8;
  u32 result;

  b1 = fetch_u8(bytecode, n);
  b2 = fetch_u8(bytecode, n + 1);
  b3 = fetch_u8(bytecode, n + 2);
  b4 = fetch_u8(bytecode, n + 3);
  b5 = fetch_u8(bytecode, n + 4);
  b6 = fetch_u8(bytecode, n + 5);
  b7 = fetch_u8(bytecode, n + 6);
  b8 = fetch_u8(bytecode, n + 7);

  result = ((u64)(b8) << 8 * 7) | ((u64)(b7) << 8 * 6) | ((u64)(b6) << 8 * 5) |
           ((u64)(b5) << 8 * 4) | (u64)(b4 << 8 * 3) | (u64)(b3 << 8 * 2) |
           (u64)(b2 << 8) | (u64)(b1);

  return result;
};

/* adds label w/ associated pc */
static inline int vm_add_label_association(cobbel_vm *vm, u32 id, u32 pc) {
  RT_WARNING("vm_add_label_association is untested");

  if (id >= vm->label_size) {
    /* not enough space for this */
    vm_set_error(
        vm, "ids should be at least 1 less than the total size for labels");
    return COBBEL_ERROR;
  }

  /* we overwrite */
  vm->label_ids[id] = pc;

  return COBBEL_OK;
}

/* FUTURE: consider nesting restricted regions?? */
void stack_restrict_top(cobbel_vm *vm, int n) {
  RT_WARNING("does not nest restricted regions");
  int floor = vm->stack_top - n;
  if (floor < 0) {
    floor = 0;
  }
  vm->stack_restricted_bottom = floor;
}

void stack_unrestrict(cobbel_vm *vm) { vm->stack_restricted_bottom = 0; }

/* [--the specific operations--] */
int vm_op_pop(cobbel_vm *vm) {
  if (cobbel_stack_pop(vm, NULL) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc++;

  return COBBEL_OK;
}

int vm_op_halt(cobbel_vm *vm) {
  vm->halt = HALT;
  return COBBEL_OK;
}

int vm_op_goto(cobbel_vm *vm) {
  RT_WARNING("does not check if label id exists");
  /* next 4 bytes are our identifier */
  u32 id = fetch_u32_le(vm->bytecode, vm->pc);

  /* then we grab id */
  u32 new_pc = vm->label_ids[id];

  vm->pc = new_pc;

  return COBBEL_OK;
}

int vm_op_print(cobbel_vm *vm) {
  cobbel_object obj = vm->stack[vm->stack_top];

  if (vm->stack_top <= 0) {
    printf("EMPTY STACK\n");
    vm->pc++;
    return COBBEL_OK;
  }

  cobbel_object val = vm->stack[vm->stack_top - 1];

  switch (val.type) {
  case cobbel_u8:
    printf("%" PRIu8 "\n", val.item.u8);
    break;
  case cobbel_u16:
    printf("%" PRIu16 "\n", val.item.u16);
    break;
  case cobbel_u32:
    printf("%" PRIu32 "\n", val.item.u32);
    break;
  case cobbel_u64:
    printf("%" PRIu64 "\n", val.item.u64);
    break;
  case cobbel_s8:
    printf("%" PRId8 "\n", val.item.s8);
    break;
  case cobbel_s16:
    printf("%" PRId16 "\n", val.item.s16);
    break;
  case cobbel_s32:
    printf("%" PRId32 "\n", val.item.s32);
    break;
  case cobbel_s64:
    printf("%" PRId64 "\n", val.item.s64);
    break;
  case cobbel_f32:
    printf("%f\n", val.item.f32);
    break;
  case cobbel_f64:
    printf("%f\n", val.item.f64);
    break;
  default:
    vm_set_error(vm, "unknown item on stack!");
    return COBBEL_ERROR;
  }
  fflush(stdout);
  vm->pc++;
  return COBBEL_OK;
}

int vm_op_fcall(cobbel_vm *vm) {
  RT_WARNING("vm_op_fcall is untested");
  /* next 4 bytes are our identifier */
  vm->pc++;
  u32 id = fetch_u32_le(vm->bytecode, vm->pc);
  /* and the other 4 indicate number of args provided */
  u32 nargs = fetch_u32_le(vm->bytecode, vm->pc + 4);

  if (id >= vm->foreign_funcs_size) {
    vm_set_error(vm, "foreign function id does not exist");
    return COBBEL_ERROR;
  }

  /* then we grab id */
  cobbel_vm_foreign_func ffunc = vm->foreign_funcs[id];

  vm->pc += 8;

  if (ffunc == NULL) {
    /* just ignore for now */
    return COBBEL_OK;
  }

  /* make sure we restrict top so it doesn't try access outside its nargs */
  stack_restrict_top(vm, nargs);
  int status = ffunc(vm, nargs);
  stack_unrestrict(vm);

  /* return the status */
  return status;
}

int vm_op_dup(cobbel_vm *vm) {
  RT_WARNING("vm_op_dup is untested");
  /* duplicates the item at provided stack idx */

  /* takes at MOST a u16 OFF the stack as an argument */
  cobbel_object arg1;
  s32 stack_num;
  if (cobbel_stack_pop(vm, &arg1) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  if (arg1.type == cobbel_u16) {
    stack_num = arg1.item.u16;
  } else if (arg1.type == cobbel_u8) {
    stack_num = arg1.item.u8;
  } else if (arg1.type == cobbel_s16) {
    stack_num = arg1.item.s16;
  } else if (arg1.type == cobbel_s8) {
    stack_num = arg1.item.s8;
  } else {
    vm_set_error(vm, "expected u16, u8, s16, or s8");
    return COBBEL_ERROR;
  }

  /* see if we have a negative */
  if (stack_num < 0) {
    /* means we are doing it based off of stack top */
    stack_num = vm->stack_top - 1 - stack_num;
  } else if (stack_num == 0) {
    /* do nothing */
    return COBBEL_OK;
  }

  if (vm->stack_top < stack_num) {
    vm_set_error(vm, "stack position doesn't exist");
    return COBBEL_ERROR;
  }

  /* make a copy */
  cobbel_object new;
  new = vm->stack[stack_num];

  if (cobbel_stack_push(vm, new) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc++;

  return COBBEL_OK;
}

int vm_op_noop(cobbel_vm *vm) {
  vm->pc++;
  return COBBEL_OK;
}

int vm_op_label(cobbel_vm *vm) {
  /* advance 5 since label is <byte><4 bytes> */
  vm->pc += 5;
  return COBBEL_OK;
}

int vm_op_pushu8(cobbel_vm *vm) {
  vm->pc++;

  u8 operand = fetch_u8(vm->bytecode, vm->pc);

  cobbel_object obj;
  obj.item.u8 = operand;
  obj.type = cobbel_u8;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc++;
  return COBBEL_OK;
}

int vm_op_pushu16(cobbel_vm *vm) {
  vm->pc++;

  u16 operand = fetch_u16_le(vm->bytecode, vm->pc);

  cobbel_object obj;
  obj.item.u16 = operand;
  obj.type = cobbel_u16;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc += 2;
  return COBBEL_OK;
}

int vm_op_pushu32(cobbel_vm *vm) {
  vm->pc++;

  u32 operand = fetch_u32_le(vm->bytecode, vm->pc);

  cobbel_object obj;
  obj.item.u32 = operand;
  obj.type = cobbel_u32;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc += 4;
  return COBBEL_OK;
}

int vm_op_pushu64(cobbel_vm *vm) {
  vm->pc++;

  u32 operand = fetch_u64_le(vm->bytecode, vm->pc);

  cobbel_object obj;
  obj.item.u64 = operand;
  obj.type = cobbel_u64;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc += 8;
  return COBBEL_OK;
}

int vm_op_pushs8(cobbel_vm *vm) {
  vm->pc++;

  u8 bits = fetch_u8(vm->bytecode, vm->pc);
  s8 operand;
  memcpy(&operand, &bits, sizeof(operand));

  cobbel_object obj;
  obj.item.s8 = operand;
  obj.type = cobbel_s8;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc++;
  return COBBEL_OK;
}

int vm_op_pushs16(cobbel_vm *vm) {
  vm->pc++;

  u16 bits = fetch_u16_le(vm->bytecode, vm->pc);
  s16 operand;
  memcpy(&operand, &bits, sizeof(operand));

  cobbel_object obj;
  obj.item.s16 = operand;
  obj.type = cobbel_s16;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc += 2;
  return COBBEL_OK;
}

int vm_op_pushs32(cobbel_vm *vm) {
  vm->pc++;

  u32 bits = fetch_u32_le(vm->bytecode, vm->pc);
  s32 operand;
  memcpy(&operand, &bits, sizeof(operand));

  cobbel_object obj;
  obj.item.s32 = operand;
  obj.type = cobbel_s32;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc += 4;
  return COBBEL_OK;
}

int vm_op_pushs64(cobbel_vm *vm) {
  vm->pc++;

  u64 bits = fetch_u64_le(vm->bytecode, vm->pc);
  s64 operand;
  memcpy(&operand, &bits, sizeof(operand));

  cobbel_object obj;
  obj.item.s64 = operand;
  obj.type = cobbel_s64;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc += 8;
  return COBBEL_OK;
}

int vm_op_pushf32(cobbel_vm *vm) {
  vm->pc++;

  u32 bits = fetch_u32_le(vm->bytecode, vm->pc);
  f32 operand;
  memcpy(&operand, &bits, sizeof(operand));

  cobbel_object obj;
  obj.item.f32 = operand;
  obj.type = cobbel_f32;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc += 4;
  return COBBEL_OK;
}

int vm_op_pushf64(cobbel_vm *vm) {
  vm->pc++;

  u64 bits = fetch_u64_le(vm->bytecode, vm->pc);
  f64 operand;
  memcpy(&operand, &bits, sizeof(operand));

  cobbel_object obj;
  obj.item.f64 = operand;
  obj.type = cobbel_f64;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc += 8;
  return COBBEL_OK;
}

int vm_op_get_stack_top(cobbel_vm *vm) {
  RT_WARNING("vm_op_get_stack_top is untested");
  cobbel_object obj;
  obj.item.u16 = vm->stack_top;
  obj.type = cobbel_u16;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc++;
  return COBBEL_OK;
}

int vm_op_get_stack_restriction(cobbel_vm *vm) {
  cobbel_object obj;
  obj.item.u16 = vm->stack_restricted_bottom;
  obj.type = cobbel_u16;

  if (cobbel_stack_push(vm, obj) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  vm->pc++;
  return COBBEL_OK;
}

int vm_op_restrict_stack(cobbel_vm *vm) {
  RT_WARNING("vm_op_restrict_stack is untested");

  if (vm->stack_top < 1) {
    vm_set_error(vm, "not enough arguments on stack");
    return COBBEL_ERROR;
  }

  /* takes at MOST a u16 OFF the stack as an argument */
  cobbel_object arg1;
  u64 stack_num;
  if (cobbel_stack_pop(vm, &arg1) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  switch (arg1.type) {
  case cobbel_u8:
    stack_num = arg1.item.u8;
    break;
  case cobbel_u16:
    stack_num = arg1.item.u16;
    break;
  case cobbel_u32:
    stack_num = arg1.item.u32;
    break;
  case cobbel_u64:
    stack_num = arg1.item.u64;
    break;
  case cobbel_s8:
    stack_num = arg1.item.s8;
    break;
  case cobbel_s16:
    stack_num = arg1.item.s16;
    break;
  case cobbel_s32:
    stack_num = arg1.item.s32;
    break;
  case cobbel_s64:
    stack_num = arg1.item.s64;
    break;
  default:
    vm_set_error(vm, "expected unsigned or signed, integer type");
    return COBBEL_ERROR;
  }

  if (stack_num >= vm->stack_top) {
    vm_set_error(vm, "cannot set restricted stack to stack top or above");
    return COBBEL_ERROR;
  }

  vm->stack_restricted_bottom = stack_num;

  vm->pc++;

  return COBBEL_OK;
}

int vm_op_restore_stack(cobbel_vm *vm) {
  vm->stack_restricted_bottom = 0;

  vm->pc++;

  return COBBEL_OK;
}

int vm_op_jgz(cobbel_vm *vm) {
  RT_WARNING("vm_op_jgz not tested");

  vm->pc++;
  /* here we take a label which is a u32 */
  u32 id = fetch_u32_le(vm->bytecode, vm->pc);
  vm->pc += 4;

  cobbel_object arg1;
  if (cobbel_stack_pop(vm, &arg1) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  int jump = 0;

  switch (arg1.type) {
  case cobbel_u8:
    if (arg1.item.u8 > 0)
      jump = 1;
    break;
  case cobbel_u16:
    if (arg1.item.u16 > 0)
      jump = 1;
    break;
  case cobbel_u32:
    if (arg1.item.u32 > 0)
      jump = 1;
    break;
  case cobbel_u64:
    if (arg1.item.u64 > 0)
      jump = 1;
    break;
  case cobbel_s8:
    if (arg1.item.s8 > 0)
      jump = 1;
    break;
  case cobbel_s16:
    if (arg1.item.s16 > 0)
      jump = 1;
    break;
  case cobbel_s32:
    if (arg1.item.s32 > 0)
      jump = 1;
    break;
  case cobbel_s64:
    if (arg1.item.s64 > 0)
      jump = 1;
    break;
  case cobbel_f32:
    if (arg1.item.f32 > 0)
      jump = 1;
    break;
  case cobbel_f64:
    if (arg1.item.f64 > 0)
      jump = 1;
    break;
  default:
    break;
  }

  if (jump == 1) {
    RT_WARNING("does not check if id exists");
    /* then we grab id */
    u32 new_pc = vm->label_ids[id];

    vm->pc = new_pc;
  }

  return COBBEL_OK;
}

int vm_op_jez(cobbel_vm *vm) {
  RT_WARNING("vm_op_jez not tested");

  vm->pc++;
  /* here we take a label which is a u32 */
  u32 id = fetch_u32_le(vm->bytecode, vm->pc);
  vm->pc += 4;

  cobbel_object arg1;
  if (cobbel_stack_pop(vm, &arg1) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  int jump = 0;

  switch (arg1.type) {
  case cobbel_u8:
    if (arg1.item.u8 == 0)
      jump = 1;
    break;
  case cobbel_u16:
    if (arg1.item.u16 == 0)
      jump = 1;
    break;
  case cobbel_u32:
    if (arg1.item.u32 == 0)
      jump = 1;
    break;
  case cobbel_u64:
    if (arg1.item.u64 == 0)
      jump = 1;
    break;
  case cobbel_s8:
    if (arg1.item.s8 == 0)
      jump = 1;
    break;
  case cobbel_s16:
    if (arg1.item.s16 == 0)
      jump = 1;
    break;
  case cobbel_s32:
    if (arg1.item.s32 == 0)
      jump = 1;
    break;
  case cobbel_s64:
    if (arg1.item.s64 == 0)
      jump = 1;
    break;
  case cobbel_f32:
    if (arg1.item.f32 == 0)
      jump = 1;
    break;
  case cobbel_f64:
    if (arg1.item.f64 == 0)
      jump = 1;
    break;
  default:
    break;
  }

  if (jump == 1) {
    RT_WARNING("does not check if id exists");
    /* then we grab id */
    u32 new_pc = vm->label_ids[id];

    vm->pc = new_pc;
  }

  return COBBEL_OK;
}

int vm_op_jlz(cobbel_vm *vm) {
  RT_WARNING("vm_op_jlz not tested");

  vm->pc++;
  /* here we take a label which is a u32 */
  u32 id = fetch_u32_le(vm->bytecode, vm->pc);
  vm->pc += 4;

  cobbel_object arg1;
  if (cobbel_stack_pop(vm, &arg1) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  int jump = 0;

  switch (arg1.type) {
  case cobbel_u8:
    if (arg1.item.u8 < 0)
      jump = 1;
    break;
  case cobbel_u16:
    if (arg1.item.u16 < 0)
      jump = 1;
    break;
  case cobbel_u32:
    if (arg1.item.u32 < 0)
      jump = 1;
    break;
  case cobbel_u64:
    if (arg1.item.u64 < 0)
      jump = 1;
    break;
  case cobbel_s8:
    if (arg1.item.s8 < 0)
      jump = 1;
    break;
  case cobbel_s16:
    if (arg1.item.s16 < 0)
      jump = 1;
    break;
  case cobbel_s32:
    if (arg1.item.s32 < 0)
      jump = 1;
    break;
  case cobbel_s64:
    if (arg1.item.s64 < 0)
      jump = 1;
    break;
  case cobbel_f32:
    if (arg1.item.f32 < 0)
      jump = 1;
    break;
  case cobbel_f64:
    if (arg1.item.f64 < 0)
      jump = 1;
    break;
  default:
    break;
  }

  if (jump == 1) {
    RT_WARNING("does not check if id exists");
    /* then we grab id */
    u32 new_pc = vm->label_ids[id];

    vm->pc = new_pc;
  }

  return COBBEL_OK;
}

int vm_op_jgez(cobbel_vm *vm) {
  RT_WARNING("vm_op_jgez not tested");

  vm->pc++;
  /* here we take a label which is a u32 */
  u32 id = fetch_u32_le(vm->bytecode, vm->pc);
  vm->pc += 4;

  cobbel_object arg1;
  if (cobbel_stack_pop(vm, &arg1) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  int jump = 0;

  switch (arg1.type) {
  case cobbel_u8:
    if (arg1.item.u8 >= 0)
      jump = 1;
    break;
  case cobbel_u16:
    if (arg1.item.u16 >= 0)
      jump = 1;
    break;
  case cobbel_u32:
    if (arg1.item.u32 >= 0)
      jump = 1;
    break;
  case cobbel_u64:
    if (arg1.item.u64 >= 0)
      jump = 1;
    break;
  case cobbel_s8:
    if (arg1.item.s8 >= 0)
      jump = 1;
    break;
  case cobbel_s16:
    if (arg1.item.s16 >= 0)
      jump = 1;
    break;
  case cobbel_s32:
    if (arg1.item.s32 >= 0)
      jump = 1;
    break;
  case cobbel_s64:
    if (arg1.item.s64 >= 0)
      jump = 1;
    break;
  case cobbel_f32:
    if (arg1.item.f32 >= 0)
      jump = 1;
    break;
  case cobbel_f64:
    if (arg1.item.f64 >= 0)
      jump = 1;
    break;
  default:
    break;
  }

  if (jump == 1) {
    RT_WARNING("does not check if id exists");
    /* then we grab id */
    u32 new_pc = vm->label_ids[id];

    vm->pc = new_pc;
  }

  return COBBEL_OK;
}

/* going to search for a better way to do operations like this */

int vm_op_add(cobbel_vm *vm) {
  RT_WARNING("vm_op_add not tested");

  cobbel_object arg1;
  cobbel_object arg2;
  cobbel_object sum;

  if (cobbel_stack_pop(vm, &arg1) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  if (cobbel_stack_pop(vm, &arg2) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  if (arg1.type != arg2.type) {
    vm_set_error(vm, "type mismatch on addition");
    return COBBEL_ERROR;
  }

  int status = COBBEL_OK;

  switch (arg1.type) {
  case cobbel_u8:
    sum.type = cobbel_u8;
    sum.item.u8 = arg1.item.u8 + arg2.item.u8;
    status = cobbel_stack_push(vm, sum);
    break;
  case cobbel_u16:
    sum.type = cobbel_u16;
    sum.item.u16 = arg1.item.u16 + arg2.item.u16;
    status = cobbel_stack_push(vm, sum);
    break;
  case cobbel_u32:
    sum.type = cobbel_u32;
    sum.item.u32 = arg1.item.u32 + arg2.item.u32;
    status = cobbel_stack_push(vm, sum);
    break;
  case cobbel_u64:
    sum.type = cobbel_u64;
    sum.item.u64 = arg1.item.u64 + arg2.item.u64;
    status = cobbel_stack_push(vm, sum);
    break;
  case cobbel_s8:
    sum.type = cobbel_s8;
    sum.item.s8 = arg1.item.s8 + arg2.item.s8;
    status = cobbel_stack_push(vm, sum);
    break;
  case cobbel_s16:
    sum.type = cobbel_s16;
    sum.item.s16 = arg1.item.s16 + arg2.item.s16;
    status = cobbel_stack_push(vm, sum);
    break;
  case cobbel_s32:
    sum.type = cobbel_s32;
    sum.item.s32 = arg1.item.s32 + arg2.item.s32;
    status = cobbel_stack_push(vm, sum);
    break;
  case cobbel_s64:
    sum.type = cobbel_s64;
    sum.item.s64 = arg1.item.s64 + arg2.item.s64;
    status = cobbel_stack_push(vm, sum);
    break;
  case cobbel_f32:
    sum.type = cobbel_f32;
    sum.item.f32 = arg1.item.f32 + arg2.item.f32;
    status = cobbel_stack_push(vm, sum);
    break;
  case cobbel_f64:
    sum.type = cobbel_f64;
    sum.item.f64 = arg1.item.f64 + arg2.item.f64;
    status = cobbel_stack_push(vm, sum);
    break;
  default:
    vm_set_error(vm, "unknown type");
    status = COBBEL_ERROR;
    break;
  }

  return status;
}

int vm_op_mul(cobbel_vm *vm) {
  RT_WARNING("vm_op_mul not tested");

  cobbel_object arg1;
  cobbel_object arg2;
  cobbel_object prod;

  if (cobbel_stack_pop(vm, &arg1) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  if (cobbel_stack_pop(vm, &arg2) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  if (arg1.type != arg2.type) {
    vm_set_error(vm, "type mismatch on multiplication");
    return COBBEL_ERROR;
  }

  int status = COBBEL_OK;

  switch (arg1.type) {
  case cobbel_u8:
    prod.type = cobbel_u8;
    prod.item.u8 = arg1.item.u8 * arg2.item.u8;
    status = cobbel_stack_push(vm, prod);
    break;
  case cobbel_u16:
    prod.type = cobbel_u16;
    prod.item.u16 = arg1.item.u16 * arg2.item.u16;
    status = cobbel_stack_push(vm, prod);
    break;
  case cobbel_u32:
    prod.type = cobbel_u32;
    prod.item.u32 = arg1.item.u32 * arg2.item.u32;
    status = cobbel_stack_push(vm, prod);
    break;
  case cobbel_u64:
    prod.type = cobbel_u64;
    prod.item.u64 = arg1.item.u64 * arg2.item.u64;
    status = cobbel_stack_push(vm, prod);
    break;
  case cobbel_s8:
    prod.type = cobbel_s8;
    prod.item.s8 = arg1.item.s8 * arg2.item.s8;
    status = cobbel_stack_push(vm, prod);
    break;
  case cobbel_s16:
    prod.type = cobbel_s16;
    prod.item.s16 = arg1.item.s16 * arg2.item.s16;
    status = cobbel_stack_push(vm, prod);
    break;
  case cobbel_s32:
    prod.type = cobbel_s32;
    prod.item.s32 = arg1.item.s32 * arg2.item.s32;
    status = cobbel_stack_push(vm, prod);
    break;
  case cobbel_s64:
    prod.type = cobbel_s64;
    prod.item.s64 = arg1.item.s64 * arg2.item.s64;
    status = cobbel_stack_push(vm, prod);
    break;
  case cobbel_f32:
    prod.type = cobbel_f32;
    prod.item.f32 = arg1.item.f32 * arg2.item.f32;
    status = cobbel_stack_push(vm, prod);
    break;
  case cobbel_f64:
    prod.type = cobbel_f64;
    prod.item.f64 = arg1.item.f64 * arg2.item.f64;
    status = cobbel_stack_push(vm, prod);
    break;
  default:
    vm_set_error(vm, "unknown type");
    status = COBBEL_ERROR;
    break;
  }

  return status;
}

int vm_op_sub(cobbel_vm *vm) {
  RT_WARNING("vm_op_sub not tested");

  cobbel_object arg1;
  cobbel_object arg2;
  cobbel_object diff;

  if (cobbel_stack_pop(vm, &arg1) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  if (cobbel_stack_pop(vm, &arg2) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  if (arg1.type != arg2.type) {
    vm_set_error(vm, "type mismatch on subtraction");
    return COBBEL_ERROR;
  }

  int status = COBBEL_OK;

  switch (arg1.type) {
  case cobbel_u8:
    diff.type = cobbel_u8;
    diff.item.u8 = arg2.item.u8 - arg1.item.u8;
    status = cobbel_stack_push(vm, diff);
    break;
  case cobbel_u16:
    diff.type = cobbel_u16;
    diff.item.u16 = arg2.item.u16 - arg1.item.u16;
    status = cobbel_stack_push(vm, diff);
    break;
  case cobbel_u32:
    diff.type = cobbel_u32;
    diff.item.u32 = arg2.item.u32 - arg1.item.u32;
    status = cobbel_stack_push(vm, diff);
    break;
  case cobbel_u64:
    diff.type = cobbel_u64;
    diff.item.u64 = arg2.item.u64 - arg1.item.u64;
    status = cobbel_stack_push(vm, diff);
    break;
  case cobbel_s8:
    diff.type = cobbel_s8;
    diff.item.s8 = arg2.item.s8 - arg1.item.s8;
    status = cobbel_stack_push(vm, diff);
    break;
  case cobbel_s16:
    diff.type = cobbel_s16;
    diff.item.s16 = arg2.item.s16 - arg1.item.s16;
    status = cobbel_stack_push(vm, diff);
    break;
  case cobbel_s32:
    diff.type = cobbel_s32;
    diff.item.s32 = arg2.item.s32 - arg1.item.s32;
    status = cobbel_stack_push(vm, diff);
    break;
  case cobbel_s64:
    diff.type = cobbel_s64;
    diff.item.s64 = arg2.item.s64 - arg1.item.s64;
    status = cobbel_stack_push(vm, diff);
    break;
  case cobbel_f32:
    diff.type = cobbel_f32;
    diff.item.f32 = arg2.item.f32 - arg1.item.f32;
    status = cobbel_stack_push(vm, diff);
    break;
  case cobbel_f64:
    diff.type = cobbel_f64;
    diff.item.f64 = arg2.item.f64 - arg1.item.f64;
    status = cobbel_stack_push(vm, diff);
    break;
  default:
    vm_set_error(vm, "unknown type");
    status = COBBEL_ERROR;
    break;
  }

  return status;
}

int vm_op_div(cobbel_vm *vm) {
  RT_WARNING("vm_op_div not tested");

  cobbel_object arg1;
  cobbel_object arg2;
  cobbel_object quot;

  if (cobbel_stack_pop(vm, &arg1) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  if (cobbel_stack_pop(vm, &arg2) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  if (arg1.type != arg2.type) {
    vm_set_error(vm, "type mismatch on division");
    return COBBEL_ERROR;
  }

  int status = COBBEL_OK;

  switch (arg1.type) {
  case cobbel_u8:
    if (arg1.item.u8 == 0) {
      vm_set_error(vm, "division by zero");
      return COBBEL_ERROR;
    }
    quot.type = cobbel_u8;
    quot.item.u8 = arg2.item.u8 / arg1.item.u8;
    status = cobbel_stack_push(vm, quot);
    break;
  case cobbel_u16:
    if (arg1.item.u16 == 0) {
      vm_set_error(vm, "division by zero");
      return COBBEL_ERROR;
    }
    quot.type = cobbel_u16;
    quot.item.u16 = arg2.item.u16 / arg1.item.u16;
    status = cobbel_stack_push(vm, quot);
    break;
  case cobbel_u32:
    if (arg1.item.u32 == 0) {
      vm_set_error(vm, "division by zero");
      return COBBEL_ERROR;
    }
    quot.type = cobbel_u32;
    quot.item.u32 = arg2.item.u32 / arg1.item.u32;
    status = cobbel_stack_push(vm, quot);
    break;
  case cobbel_u64:
    if (arg1.item.u64 == 0) {
      vm_set_error(vm, "division by zero");
      return COBBEL_ERROR;
    }
    quot.type = cobbel_u64;
    quot.item.u64 = arg2.item.u64 / arg1.item.u64;
    status = cobbel_stack_push(vm, quot);
    break;
  case cobbel_s8:
    if (arg1.item.s8 == 0) {
      vm_set_error(vm, "division by zero");
      return COBBEL_ERROR;
    }
    quot.type = cobbel_s8;
    quot.item.s8 = arg2.item.s8 / arg1.item.s8;
    status = cobbel_stack_push(vm, quot);
    break;
  case cobbel_s16:
    if (arg1.item.s16 == 0) {
      vm_set_error(vm, "division by zero");
      return COBBEL_ERROR;
    }
    quot.type = cobbel_s16;
    quot.item.s16 = arg2.item.s16 / arg1.item.s16;
    status = cobbel_stack_push(vm, quot);
    break;
  case cobbel_s32:
    if (arg1.item.s32 == 0) {
      vm_set_error(vm, "division by zero");
      return COBBEL_ERROR;
    }
    quot.type = cobbel_s32;
    quot.item.s32 = arg2.item.s32 / arg1.item.s32;
    status = cobbel_stack_push(vm, quot);
    break;
  case cobbel_s64:
    if (arg1.item.s64 == 0) {
      vm_set_error(vm, "division by zero");
      return COBBEL_ERROR;
    }
    quot.type = cobbel_s64;
    quot.item.s64 = arg2.item.s64 / arg1.item.s64;
    status = cobbel_stack_push(vm, quot);
    break;
  case cobbel_f32:
    if (arg1.item.f32 == 0.0f) {
      vm_set_error(vm, "division by zero");
      return COBBEL_ERROR;
    }
    quot.type = cobbel_f32;
    quot.item.f32 = arg2.item.f32 / arg1.item.f32;
    status = cobbel_stack_push(vm, quot);
    break;
  case cobbel_f64:
    if (arg1.item.f64 == 0.0) {
      vm_set_error(vm, "division by zero");
      return COBBEL_ERROR;
    }
    quot.type = cobbel_f64;
    quot.item.f64 = arg2.item.f64 / arg1.item.f64;
    status = cobbel_stack_push(vm, quot);
    break;
  default:
    vm_set_error(vm, "unknown type");
    status = COBBEL_ERROR;
    break;
  }

  return status;
}

/* --the dispatch table-- */
/* order MUST match the order in which the operations are declared in the
 * operations enum to ensure consistency */
const vm_op_handler op_table[] = {vm_op_pop,
                                  vm_op_dup,
                                  vm_op_halt,
                                  vm_op_print,
                                  vm_op_label,
                                  vm_op_goto,
                                  vm_op_jgz,
                                  vm_op_jez,
                                  vm_op_jlz,
                                  vm_op_jgez,
                                  vm_op_get_stack_top,
                                  vm_op_get_stack_restriction,
                                  vm_op_restrict_stack,
                                  vm_op_restore_stack,
                                  vm_op_noop,
                                  vm_op_add,
                                  vm_op_mul,
                                  vm_op_sub,
                                  vm_op_div,
                                  vm_op_fcall,
                                  vm_op_pushu8,
                                  vm_op_pushu16,
                                  vm_op_pushu32,
                                  vm_op_pushu64,
                                  vm_op_pushs8,
                                  vm_op_pushs16,
                                  vm_op_pushs32,
                                  vm_op_pushs64,
                                  vm_op_pushf32,
                                  vm_op_pushf64};

const int op_table_size = sizeof(op_table) / sizeof(vm_op_handler);

/* loads bytecode into VM 'memory' and also registers labels & functions
 * bytecode is presented in the format of 1 byte then a dynamic amount of
 * bytes after, dependent on the instruction. this means there are approx
 * 255 possible operations the vm can have. here we are only focused on
 * loading the bytecode. we also register our labels here. a label is
 * identified by an id which is an integer. this id is used in goto
 * operations.
 */
int load_bytecode(cobbel_vm *vm, u8 *bytecode, u64 size) {

  u32 pc = 0;
  while (pc < size) {
    u8 opcode = fetch_u8(bytecode, pc);

    pc++; /* account for the one opcode byte */
    if (opcode == OP_LABEL) {
      /* next 4 bytes is the identifer */
      u32 id = fetch_u32_le(bytecode, pc);
      pc += 4; /* to account for the 4 bytes */
      /* we then define the label to start at the next instruction which is
       * where the pc is now */
      vm_add_label_association(vm, id, pc);
    }
  }

  RT_WARNING("MUST MAKE SURE BELOW CODE WORKS! (THE BYTECODE COPYING ETC)");

  if (vm->bytecode_size > 0) {
    /* bytecode is already there so we free to allow overwrite */
    free(vm->bytecode);
  }

  u8 *bytecode_copy = malloc(sizeof(u8) * size);
  if (bytecode_copy == NULL) {
    vm_set_error(vm, "could not allocate memory for the bytecode copy");
    return COBBEL_ERROR;
  }

  /* then copy all of bytecode to bytecode copy */
  memcpy(bytecode_copy, bytecode, sizeof(u8) * size);

  vm->bytecode = bytecode_copy;
  vm->bytecode_size = size;

  return COBBEL_OK;
}

/* runs bytecode currently loaded into VM memory
 * here we iterate over each singular byte. dependent on the instruction we
 * call a specific function which is incharge of the operation. it is up to
 * the function to advance the program counter by the appropriate amount
 * dependent on how many bytes the function reads after it.
 */
int run_bytecode(cobbel_vm *vm) {
  vm->pc = 0;

  u8 *bytecode = vm->bytecode;
  unsigned int bytecode_size = vm->bytecode_size;
  int status = COBBEL_OK;
  vm->halt = RUNNING;

  while (vm->halt != HALT && status != COBBEL_ERROR) {
    if (vm->pc >= bytecode_size) {
      vm->halt = HALT;
      break;
    }

    u8 opcode = fetch_u8(bytecode, vm->pc);
    if (opcode >= op_table_size) {
      /* indicates invalid op */
      vm_set_error(vm, "encountered invalid operation");
      vm->halt = HALT;
      status = COBBEL_ERROR;
      break;
    }

    DEBUG_OPCODE(opcode);

    int op_status = op_table[opcode](vm);
    if (op_status == COBBEL_ERROR) {
      vm->halt = HALT;
      status = COBBEL_ERROR;
      break;
    }

    /* at this point we delegate program incrementing to the op codes */
  }

  if (status == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  return COBBEL_OK;
}

/* [--external functions--] */

cobbel_vm *cobbel_vm_new(unsigned int stack_capacity,
                         unsigned int label_capacity,
                         unsigned int foreign_func_capacity) {
  cobbel_vm *new_vm = malloc(sizeof(cobbel_vm));
  if (new_vm == NULL) {
    fprintf(stderr, "failed to allocate memory for the cobbel vm");
    return NULL;
  }

  new_vm->halt = RUNNING;
  new_vm->stack_top = 0;
  new_vm->stack_restricted_bottom = 0;
  new_vm->bytecode_size = 0;

  /* make sure we allocate for label ids */
  u32 *label_ids_arr = malloc(sizeof(u32) * label_capacity);
  if (label_ids_arr == NULL) {
    fprintf(stderr, "failed to allocate memory for the cobbel vm's label ids");
    return NULL;
  }

  new_vm->label_ids = label_ids_arr;
  new_vm->label_size = label_capacity;

  /* and allocate stack capacity */
  cobbel_object *stack = malloc(sizeof(cobbel_object) * stack_capacity);
  if (stack == NULL) {
    fprintf(stderr, "failed to allocate memory for the cobbel vm's stack");
    return NULL;
  }

  new_vm->stack = stack;
  new_vm->stack_capacity = stack_capacity;

  /* and FINALLY... we allocate foreign func capacity */
  cobbel_vm_foreign_func *foreign_func_arr =
      malloc(sizeof(cobbel_vm_foreign_func) * foreign_func_capacity);
  if (foreign_func_arr == NULL) {
    fprintf(stderr,
            "failed to allocate memory for the cobbel vm's foreign functons");
    return NULL;
  }

  new_vm->foreign_funcs = foreign_func_arr;
  new_vm->foreign_funcs_size = foreign_func_capacity;

  return new_vm;
}

enum cobbel_run_status cobbel_vm_run_bytecode(cobbel_vm *vm, u8 *bytecode,
                                              u64 size) {

  if (load_bytecode(vm, bytecode, size) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  if (run_bytecode(vm) == COBBEL_ERROR) {
    return COBBEL_ERROR;
  }

  return COBBEL_OK;
}

char *cobbel_vm_get_error(cobbel_vm *vm) { return vm->error; }

void cobbel_vm_free(cobbel_vm *vm) {
  if (vm->bytecode_size > 0) {
    free(vm->bytecode);
  }

  if (vm->label_size > 0) {
    free(vm->label_ids);
  }

  free(vm);
}

enum cobbel_run_status
cobbel_vm_register_ffunc(cobbel_vm *vm, unsigned int id,
                         cobbel_vm_foreign_func function) {

  RT_WARNING("TEST FOREIGN FUNCS WORKS");

  if (id >= vm->foreign_funcs_size) {
    /* not enough space for this */
    vm_set_error(vm, "ids should be at least 1 less than the total size for "
                     "foreign functions");
    return COBBEL_ERROR;
  }

  /* we overwrite */
  vm->foreign_funcs[id] = function;

  return COBBEL_OK;
}

int cobbel_stack_push(cobbel_vm *vm, cobbel_object object) {
  if (vm->stack_top >= vm->stack_capacity) {
    vm_set_error(vm, "stack overflow");
    return COBBEL_ERROR;
  }

  vm->stack[vm->stack_top] = object;
  vm->stack_top++;
  return COBBEL_OK;
}

int cobbel_stack_pop(cobbel_vm *vm, cobbel_object *out) {
  if (vm->stack_top <= vm->stack_restricted_bottom) {
    vm_set_error(vm, "hit restricted bottom or empty");
    return COBBEL_ERROR;
  }

  vm->stack_top--;
  if (out) {
    *out = vm->stack[vm->stack_top];
  }
  return COBBEL_OK;
}
