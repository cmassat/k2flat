// Shared by the k2*.c files. Programs include k2.h only.
#ifndef K2_INTERNAL_H
#define K2_INTERNAL_H

#include <k2.h>
#include <stdarg.h>

#define __noinline                  // for files shared with k2lib: oscar64 has it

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

// The PS/2 mouse and its pointer: k2_input.c reads it, k2_mouse.c has the calls
#define MOUSE_CTRL	0xf016e0ul  // bit 0: show the pointer
#define MOUSE_X		0xf016e2ul  // 0-639
#define MOUSE_Y		0xf016e4ul  // 0-479
#define MOUSE_IMAGE	0xf00c00ul  // 16 x 16 greys, 0 is see-through
extern int	k2_mouse_x, k2_mouse_y;
extern char	k2_mouse_now, k2_mouse_new, k2_mouse_channel;
void k2_mouse_place(int x, int y);

// k2.c, for sound. The OPL3 needs 2.2 us between writes and the MIDI synth 3.5; an inline
// far_poke is quicker than that, so every write to a sound chip is a driver call.
void k2_chip_write(far_t at, char value);
// k2_wifi.c: "TCP" or "UDP". The tcp_ calls work on both; one tcp_send() is one packet.
bool k2_net_open(const char * kind, const char * host, unsigned port);

void k2_codec_open(void);           // hear every sound source
#define SYS1		0xf016a1ul
#define SID_STEREO	0x08            // both are off after power-on: left and right mixed
#define PSG_STEREO	0x04
void k2_sys1(char bit, bool on);

#endif
