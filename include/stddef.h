#ifndef ZIRAN_STDDEF_H
#define ZIRAN_STDDEF_H

/* Shared records may require 64-bit lengths. Memory block offsets remain
 * 32-bit in either layout. */
#ifdef ZIRAN_C_SIZE_T_64
typedef unsigned long size_t;
#else
typedef unsigned int size_t;
#endif
typedef int ptrdiff_t;
typedef int wchar_t;
/* Double and the widest integers share the ABI's maximum alignment. */
typedef long long max_align_t;

#define NULL ((void *)0)
#define offsetof(type, member) __c_offsetof(type, member)

#endif
