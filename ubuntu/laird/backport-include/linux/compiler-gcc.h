#ifndef __BACKPORT_LINUX_COMPILER_GCC_H
#define __BACKPORT_LINUX_COMPILER_GCC_H
#include_next <linux/compiler-gcc.h>

#ifndef __alias
#define __alias(symbol)		__attribute__((alias(#symbol)))
#endif

#if !defined(COMPILER_HAS_GENERIC_BUILTIN_OVERFLOW) && (GCC_VERSION >= 50100)
#define COMPILER_HAS_GENERIC_BUILTIN_OVERFLOW 1
#endif

#endif
