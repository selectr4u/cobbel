#include "utils.h"
#include "debug.h"
#include "vm/types.h"
#include <stdio.h>
#include <stdlib.h>

/*  some utils we may commonly use across multiple files */
/* IMPORTANT!! only for stuff outside vm. vm requires its own utils if needed.
 */

/* reads a file and returns its full contents */
char *read_file(char *file_location, unsigned int *size) {
  RT_WARNING(
      "not finished -> needs implementing buffer like allocation mechanism");

  FILE *file;

  file = fopen(file_location, "r");

  if (file == NULL) {
    fprintf(stderr, "could not open %s", file_location);
    return NULL;
  }

  char *buffer = malloc(COBBEL_MAX_BYTECODE_SIZE);

  size = 0;

  int c;
  while ((c = fgetc(file)) != EOF) {
    buffer[*size] = c;
    (*size)++;
  }

  return buffer;
};

u8 *read_fd(FILE *fd, unsigned int *size) {
  RT_WARNING(
      "not finished -> needs implementing buffer like allocation mechanism");

  u8 *bytecode = malloc(COBBEL_MAX_BYTECODE_SIZE);
  int c, s;

  s = 0;

  while ((c = fgetc(fd)) != EOF) {
    bytecode[s] = (u8)c;
    s++;
  }

  *size = s; /* set given size variable */
  return bytecode;
}
