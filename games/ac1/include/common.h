#ifndef COMMON_H
#define COMMON_H

#include "include_asm.h"

#ifdef AC_NATIVE
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#ifdef _WIN32
#include <io.h>
#include <wchar.h>
#endif
int psyq_rand(void);
void psyq_srand(unsigned int seed);
#define rand psyq_rand
#define srand psyq_srand
#include "psyq/psyq.h"
#include "psyq/gte_native.h"
#ifdef AC_PIE
#include "psyq/ac_fn_tbl.h"
#endif
#include "host/host.h"
#ifdef _WIN32
#ifdef __ptr32
#undef __ptr32
#endif
#endif
#endif

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;
typedef float f32;
typedef double f64;

typedef unsigned char undefined;
typedef unsigned char undefined1;
typedef unsigned short undefined2;
typedef unsigned int undefined4;

#ifndef NULL
#define NULL ((void *)0)
#endif

#ifdef AC_NATIVE
#define AC_PS1_ALIGN(n) __attribute__((aligned(n)))
typedef intptr_t sptr;
typedef uintptr_t uptr;
#if UINTPTR_MAX > 0xFFFFFFFFu
#define AC_PTR64 1
#if defined(AC_PIE) && !defined(AC_PIE_AST_PARSE)
#define P32_ATTR
#define PTR32(T) AcPtr32
#define P32(T, x) ((T *)Ps1_PtrFrom32((uint32_t)(x)))
#define P32_SET(x) Ps1_PtrTo32((const void *)(uptr)(x))
_Static_assert(sizeof(AcPtr32) == 4, "AcPtr32 must be 4 bytes");
#else
#define P32_ATTR __ptr32
#define PTR32(T) T * __ptr32
#define P32(T, x) ((T *)(uptr)(x))
#define P32_SET(x) ((u32)(uptr)(x))
#ifndef AC_PIE_AST_PARSE
_Static_assert(sizeof(void * __ptr32) == 4, "__ptr32 must be 4 bytes");
#endif
#endif
#else
#define P32_ATTR
#define PTR32(T) T *
#define P32(T, x) ((T *)(x))
#define P32_SET(x) (x)
#endif
#else
#define AC_PS1_ALIGN(n)
typedef s32 sptr;
typedef u32 uptr;
#define PTR32(T) T *
#define P32(T, x) ((T *)(x))
#define P32_SET(x) (x)
#endif

#ifdef AC_NATIVE
void Ac1_ApplyKeymap(int player, const u32 src[12], u16 dst[12]);
u16 Ac1_TranslatePad(int player, u16 raw_btns);
void Ac1_SwapKeymaps(void);
s32 Ac1_ActionStrength(int player, int slot, u16 active_btns);
s32 Ac1_ActionAxis(int player, int pos_slot, int neg_slot, u16 active_btns);
s32 Ac1_MoveVector(int player, u16 active_btns, s32 *out_fwd, s32 *out_left, int *out_analog);
int Ac1_HasAnalogTurn(int player);
#endif

#endif /* COMMON_H */
