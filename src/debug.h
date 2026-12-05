/* debug.h for simple todos to make sure unfinished code doesnt get
 * accidentially shipped | creds to https://lynn.sh/adding-todo-macro-to-c.html
 */
#pragma once

#include <stdio.h>
#include <stdlib.h>

/* op names for debugging */
static const char *opcode_names[] = {"POP",
                                     "DUP",
                                     "HALT",
                                     "PRINT",
                                     "LABEL",
                                     "GOTO",
                                     "JGZ",
                                     "JEZ",
                                     "JLZ",
                                     "JGEZ",
                                     "GET_STACK_TOP",
                                     "GET_STACK_RESTRICTION",
                                     "RESTRICT_STACK",
                                     "RESTORE_STACK",
                                     "NOOP",
                                     "ADD",
                                     "MUL",
                                     "SUB",
                                     "DIV",
                                     "FCALL",
                                     "PUSH_U8",
                                     "PUSH_U16",
                                     "PUSH_U32",
                                     "PUSH_U64",
                                     "PUSH_S8",
                                     "PUSH_S16",
                                     "PUSH_S32",
                                     "PUSH_S64",
                                     "PUSH_F32",
                                     "PUSH_F64"};

/* comment below out to stop warnings from showing up in release */
#define DEBUG

static inline void __debug_todo(const char *message, const char *file,
                                int line) {
  fprintf(stdout, "\033[34m**TODO** %s [in:%s(%d)]\033[0m\n", message, file,
          line);
  fflush(stdout);
  abort();
}

static inline void __debug_warning(const char *message, const char *file,
                                   int line) {
  fprintf(stdout, "\033[33m**WARNING** %s [in:%s(%d)]\033[0m\n", message, file,
          line);
  fflush(stdout);
}

static inline void __debug_opcode(unsigned int opcode, const char *file,
                                  int line) {
  const unsigned int opcode_count =
      sizeof(opcode_names) / sizeof(opcode_names[0]);

  if (opcode < opcode_count) {
    fprintf(stdout, "opcode: %s (%u) [in:%s(%d)]\n", opcode_names[opcode],
            opcode, file, line);
  } else {
    fprintf(stdout, "unknown opcode: %u [in:%s(%d)]\n", opcode, file, line);
  }
}

#define RT_TODO(expression) __debug_todo(#expression, __FILE__, __LINE__)

#define TODO(message) _Static_assert(0, "**TODO:** " message)

#ifdef DEBUG
#define RT_WARNING(expression) __debug_warning(#expression, __FILE__, __LINE__)

#define DEBUG_OPCODE(op) __debug_opcode((unsigned int)(op), __FILE__, __LINE__)
#else
#define RT_WARNING(...) ((void)0)
#define DEBUG_OPCODE(...) ((void)0)
#endif
