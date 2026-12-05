#pragma once

#include "vm/vm.h"
#include <stdio.h>

char *read_file(char *file_location, unsigned int *size);
u8 *read_fd(FILE *fd, unsigned int *size);
