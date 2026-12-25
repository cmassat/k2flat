#include "k2_internal.h"

// ---- PSG: works like an SN76489 at 3.58 MHz. $D608 feeds left and right.

#define PSG_BOTH	0xf01608ul

static const K2Note	*	psg_notes[4];
static char				psg_left[4];

void psg_tone(char voice, unsigned hz, char volume)
{
	char	reg = 0x80 | (voice & 3) << 5;
	if (volume)
	{
		if ((voice & 3) == 3)
			k2_chip_write(PSG_BOTH, reg | (hz & 7));
		else
		{
			unsigned	n = hz < 110 ? 1016 : (unsigned)((111861ul + hz / 2) / hz);
			k2_chip_write(PSG_BOTH, reg | (n & 15));
			k2_chip_write(PSG_BOTH, (char)(n >> 4));
		}
	}
	k2_chip_write(PSG_BOTH, reg | 0x10 | (15 - (volume & 15)));
}

void init_psg(void)
{
	k2_codec_open();
	for (char i = 0; i < 4; i++)
	{
		psg_notes[i] = 0;
		psg_tone(i, 0, 0);
	}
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
