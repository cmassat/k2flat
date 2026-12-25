// Shared by the k2*.c files. Programs include k2.h only.
#ifndef K2_INTERNAL_H
#define K2_INTERNAL_H

#include <k2.h>
#include <stdarg.h>

// Arguments for the driver and the SD card module, in bank 0. Volatile: the compiler
// does not see them being read. The functions that use them are in glue.s.
#define ARG8(n)		(*(volatile unsigned char *)(0x0000e0ul + (n)))
#define ARG16(n)	(*(volatile unsigned *)(0x0000e0ul + (n)))
#define ARG32(n)	(*(volatile unsigned long *)(0x0000e0ul + (n)))

static inline void arg_far(char n, far_t at)    // 24 bits
{
	ARG16(n) = (unsigned)at;
	ARG8(n + 2) = (unsigned char)(at >> 16);
}

extern bool	k2_sd_loaded;       // k2_file.c: the jump table at $C000 exists
extern char	k2_load_error;
extern bool	k2_writing;         // between create_file and finish_file

// VICKY, for the bitmap, sprites and tile maps.
#define VKY_CTRL0	0xf01000ul
#define VKY_CTRL1	0xf01001ul
#define VKY_LAYERS	0xf01002ul
#define VKY_BORDER	0xf01004ul
#define VKY_BACK	0xf0100dul  // background: B, G, R
#define VKY_BITMAP0	0xf01100ul
#define VKY_MAPS	0xf01200ul
#define VKY_SETS	0xf01280ul
#define VKY_MEMTEXT	0xf01300ul
#define VKY_SPRITES	0xf01900ul
#define VKY_CLUT0	0xf03000ul

#endif
