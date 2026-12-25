#include "k2_internal.h"

// ---- A sprite multiplexer on top of the line interrupt.
//
// Sorted by height, the sprites take the hardware sprites in turn, round and
// round. The first round is written in the vertical blank. After that a sprite
// must wait until the one before it in the same place has been drawn, and be
// written before its own first line. Neighbours share a write where they can.
//
// crowd_add() and the sorting are in src/crowd.s.

#define WRITES		96          // entries in a list, as in crowd.s

// These two are near as well, but Calypsi 5.19 loses the bank when it makes a full address
// from a near array and a variable index, so here they are not declared as such.
extern char				k2_crowd_regs[2][8 * CROWD_MAX];
extern K2Line			k2_crowd_lines[2][WRITES + 1];
extern __near unsigned	k2_crowd_first, k2_crowd_places, k2_crowd_dropped;
extern __near unsigned	k2_crowd_out, k2_crowd_at, k2_crowd_bank;
extern __near far_t		k2_crowd_other;
void k2_crowd_build(void);

static char		c_first, c_places = 64, c_side;
static unsigned	c_shown;            // the frame of the last crowd_show()

void crowd_use(char first, char count)
{
	c_first = first;
	c_places = count;
}

char crowd_show(const K2Line * lines)
{
	if (frame_count() == c_shown)   // the other side is still on the screen
		wait_frame();

	c_side ^= 1;
	far_t	regs = (far_t)k2_crowd_regs[c_side], list = (far_t)k2_crowd_lines[c_side];
	k2_crowd_first = c_first;
	k2_crowd_places = c_places;
	k2_crowd_out = (unsigned)regs;
	k2_crowd_at = (unsigned)list;
	k2_crowd_bank = (unsigned)(list >> 16);
	k2_crowd_other = (far_t)lines;
	k2_crowd_build();

	lines_show((const K2Line *)list);
	c_shown = frame_count();
	return (char)k2_crowd_dropped;
}
