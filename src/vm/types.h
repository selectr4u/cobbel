#pragma once

#include <stdint.h>

/* integer types
 * prefix u -> unsigned
 * prefix s -> signed
 * postfix number -> amount of bits
 */

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

typedef float f32;
typedef double f64;

enum cobbel_type {
  cobbel_u8,
  cobbel_u16,
  cobbel_u32,
  cobbel_u64,
  cobbel_s8,
  cobbel_s16,
  cobbel_s32,
  cobbel_s64,
  cobbel_f32,
  cobbel_f64,
  cobbel_not_valid,
};

/* main cobbel object that will be on the stack */
typedef struct {
  union {
    u8 u8;
    u16 u16;
    u32 u32;
    u64 u64;
    s8 s8;
    s16 s16;
    s32 s32;
    s64 s64;
    f32 f32;
    f64 f64;
  } item;
  enum cobbel_type type;
} cobbel_object;
