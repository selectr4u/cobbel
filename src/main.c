#include "debug.h"
#include "utils.h"
#include "vm/types.h"
#include "vm/vm.h"
#include <stdio.h>
#include <stdlib.h>

int test(cobbel_vm *vm, u32 nargs) {
  printf("CALLED FOREIGNLY!\nWITH PC AT: %d\n", vm->stack_top);
  printf("GOT NARGS OF %d\n", nargs);
  RT_WARNING("MUST TEST THE RESTRICTED STACK HERE IN THE FOREIGN FUNCTION");
  return COBBEL_OK;
}

int main(int argc, char **argv) {
  RT_WARNING("vm not finished");
  // check if file has been provided
  u8 *bytecode;
  unsigned int size = 0;
  if (argc < 2) {
    // no file provided so use stdin
    bytecode = read_fd(stdin, &size);

    if (bytecode == NULL) {
      fprintf(stderr, "failed to read stdin\n");
      return EXIT_FAILURE;
    }
  } else {
    // file provided
    char *file_name = argv[1];
    bytecode = (u8 *)read_file(file_name, &size);

    if (bytecode == NULL) {
      fprintf(stderr, "failed to open file %s\n", file_name);
      return EXIT_FAILURE;
    }
  }

  RT_WARNING("cobbel_vm_new code needs to be changed to allow dynamic stack + "
             "label capacity");
  cobbel_vm *vm = cobbel_vm_new(512, 16, 16);

  cobbel_vm_register_ffunc(vm, 0, (test));

  int status =
      cobbel_vm_run_bytecode(vm, bytecode, size); /* makes a copy of bytecode so
                                   we can safely free our end */

  free(bytecode);

  if (status != COBBEL_OK) {
    printf("cobbel vm error: %s", cobbel_vm_get_error(vm));
  }

  cobbel_vm_free(vm);

  return EXIT_SUCCESS;
}
