#include "k2_internal.h"

// ---- PSG: two chips that work like an SN76489 at 3.58 MHz. $D608 feeds them both.

#define PSG_LEFT	0xf01600ul
#define PSG_BOTH	0xf01608ul
#define PSG_RIGHT	0xf01610ul

static const K2Note	*	psg_notes[4];
static char				psg_left[4];
static char				psg_sides[4];           // K2Side
static bool				psg_split;              // false: mono
static unsigned			psg_hz[4];              // what each voice plays now
static char				psg_volume[4];

void psg_tone(char voice, unsigned hz, char volume)
{
	voice &= 3;
	psg_hz[voice] = hz;
	psg_volume[voice] = volume;

	char	side = psg_split ? psg_sides[voice] : K2_BOTH;
	far_t	chip = side == K2_LEFT ? PSG_LEFT : side == K2_RIGHT ? PSG_RIGHT : PSG_BOTH;
	char	reg = 0x80 | voice << 5;
	if (volume)
	{
		if (voice == 3)
			k2_chip_write(chip, reg | (hz & 7));
		else
		{
			unsigned	n = hz < 110 ? 1016 : (unsigned)((111861ul + hz / 2) / hz);
			k2_chip_write(chip, reg | (n & 15));
			k2_chip_write(chip, (char)(n >> 4));
		}
	}
	k2_chip_write(chip, reg | 0x10 | (15 - (volume & 15)));
}

static void psg_again(char voice)       // on the side where it belongs now
{
	if (psg_volume[voice])
	{
		k2_chip_write(PSG_BOTH, 0x9f | voice << 5);
		psg_tone(voice, psg_hz[voice], psg_volume[voice]);
	}
}

void psg_side(char voice, K2Side side)
{
	voice &= 3;
	psg_sides[voice] = side;
	psg_again(voice);
}

void psg_stereo(bool on)
{
	psg_split = on;
	for (char i = 0; i < 4; i++)
		psg_again(i);
}

void init_psg(void)
{
	k2_codec_open();
	k2_sys1(PSG_STEREO, true);          // mono is done by writing to both chips
	for (char i = 0; i < 4; i++)
	{
		psg_notes[i] = 0;
		psg_sides[i] = K2_BOTH;
		k2_chip_write(PSG_BOTH, 0x9f | i << 5);
		psg_volume[i] = 0;
	}
	psg_split = true;
}

static void psg_note(char voice)
{
	const K2Note	*	n = psg_notes[voice];
	if (n->frames)
	{
		psg_tone(voice, n->hz, n->volume);
		psg_left[voice] = n->frames;
	}
	else
	{
		psg_tone(voice, 0, 0);
		psg_notes[voice] = 0;
	}
}

void psg_play(char voice, const K2Note * notes)
{
	voice &= 3;
	psg_notes[voice] = notes;
	psg_note(voice);
}

void psg_update(void)
{
	for (char i = 0; i < 4; i++)
		if (psg_notes[i] && !--psg_left[i])
		{
			psg_notes[i]++;
			psg_note(i);
		}
}
