/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2013 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifndef _VDEC_TYPE_DEFS_H_
#define _VDEC_TYPE_DEFS_H_

#include <linux/kernel.h>

#ifndef UINT8
typedef unsigned char __UINT8;
#define UINT8 __UINT8
#endif

#ifndef UINT08
typedef unsigned char __UINT08;
#define UINT08 __UINT08
#endif

#ifndef SINT8
typedef signed char __SINT8;
#define SINT8 __SINT8
#endif

#ifndef SINT08
typedef signed char __SINT08;
#define SINT08 __SINT08
#endif

#ifndef CHAR
typedef char __CHAR;
#define CHAR __CHAR
#endif

#ifndef UINT16
typedef unsigned short __UINT16;
#define UINT16 __UINT16
#endif

#ifndef SINT16
typedef signed short __SINT16;
#define SINT16 __SINT16
#endif

#ifndef UINT32
typedef unsigned int __UINT32;
#define UINT32 __UINT32
#endif

#ifndef SINT32
typedef signed int __SINT32;
#define SINT32 __SINT32
#endif

#ifndef BOOLEAN
typedef unsigned int __BOOLEAN;
#define BOOLEAN __BOOLEAN
#endif

#ifndef ULONG
typedef unsigned long __ULONG;
#define ULONG __ULONG
#endif

#ifndef SLONG
typedef signed long __SLONG;
#define SLONG __SLONG
#endif

#ifndef UINT64
typedef unsigned long long __UINT64;
#define UINT64 __UINT64
#endif

#ifndef SINT64
typedef signed long long __SINT64;
#define SINT64 __SINT64
#endif

#ifndef FALSE
#define FALSE (0)
#endif

#ifndef TRUE
#define TRUE (!FALSE)
#endif

#endif /* _VDEC_TYPE_DEFS_H_ */
