// Which speaker? A steady tone, changed only by these keys:
//   1 SID   2 PSG   3 OPL3        the chip
//   L left  R right  B both       the side
//   M mono  S stereo  N silence   STOP ends it
#include <k2.h>

#define HZ	440

typedef enum { SID, PSG, OPL } Chip;

static const char * const chips[3] = {"SID", "PSG", "OPL3"};
static const char * const sides[4] = {"SILENCE", "LEFT", "RIGHT", "BOTH"};
static Chip	chip = SID;
static char	side = K2_LEFT;         // 0: silence
static bool	stereo = true;

static void play(void)
{
	sid_release(0);
	sid_release(3);
	psg_tone(0, HZ, 0);
	opl_release(0);

	sid_stereo(stereo);
	psg_stereo(stereo);
	opl_stereo(stereo);
	if (side)
		switch (chip)
		{
		case SID:                       // one voice in each SID
			if (side & K2_LEFT)
				sid_note(0, HZ);
			if (side & K2_RIGHT)
				sid_note(3, HZ);
			break;
		case PSG:
			psg_side(0, (K2Side)side);
			psg_tone(0, HZ, 11);
			break;
		case OPL:
			opl_side(0, (K2Side)side);
			opl_note(0, HZ);
			break;
		}
	text_goto(3, 12);
	printf("%-5s %-8s %-7s", chips[chip], sides[side], stereo ? "STEREO" : "MONO");
}

int main(void)
{
	static const K2OplVoice	organ = {{0x22, 0x18, 0xf0, 0x06, 0}, {0x21, 0x08, 0xf0, 0x07, 0}, 1};

	init_text();
	init_input();
	init_sid();
	init_psg();
	init_opl();
	sid_voice(0, K2_TRIANGLE, 0, 0, 12, 0);
	sid_voice(3, K2_TRIANGLE, 0, 0, 12, 0);
	opl_voice(0, &organ);

	text_goto(3, 4);
	puts("WHICH SPEAKER?");
	puts("\n   1 SID    2 PSG     3 OPL3");
	puts("   L LEFT   R RIGHT   B BOTH   N SILENCE");
	puts("   S STEREO M MONO    STOP ENDS IT");
	play();
	while (!key_down(K2_KEY_STOP))
	{
		wait_frame();
		input_update();
		switch (key_get())
		{
		case '1':	chip = SID; break;
		case '2':	chip = PSG; break;
		case '3':	chip = OPL; break;
		case 'l':	side = K2_LEFT; break;
		case 'r':	side = K2_RIGHT; break;
		case 'b':	side = K2_BOTH; break;
		case 'n':	side = 0; break;
		case 's':	stereo = true; break;
		case 'm':	stereo = false; break;
		default:	continue;
		}
		play();
	}
	side = 0;
	play();
	puts("\n\n   STEREO DONE");
	return 0;
}
