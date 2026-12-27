// Stereo and mono: what is written to each chip. For the emulator only, which gives
// back the last byte written to a register: a K2's sound chips do not.
#include <k2.h>

#define SYS1	0xf016a1ul
#define LEFT	0xf01600ul
#define BOTH	0xf01608ul
#define RIGHT	0xf01610ul

static void check(const char * what, bool ok)
{
	printf("%s %s\n", ok ? "ok  " : "BAD ", what);
}

static void clear(void)
{
	far_poke(LEFT, 0);
	far_poke(BOTH, 0);
	far_poke(RIGHT, 0);
}

static bool psg(char left, char both, char right)
{
	bool	ok = far_peek(LEFT) == left && far_peek(BOTH) == both && far_peek(RIGHT) == right;
	clear();
	return ok;
}

static bool opl(char value)             // the last register written was a $C0
{
	return far_peek(0xf01581ul) == value;
}

int main(void)
{
	static const K2OplVoice	sound = {{1, 2, 3, 4, 0}, {1, 2, 3, 4, 0}, 5};
	init_text();
	text_goto(0, 6);

	far_poke(SYS1, 0x40);
	init_sid();
	check("sid starts in stereo", far_peek(SYS1) == 0x48);
	sid_stereo(false);
	check("sid mono", far_peek(SYS1) == 0x40);
	init_psg();
	check("psg starts in stereo", far_peek(SYS1) == 0x44);
	sid_stereo(true);
	check("sid stereo", far_peek(SYS1) == 0x4c);

	clear();
	psg_tone(1, 440, 11);
	check("psg both", psg(0, 0xb4, 0));
	psg_side(1, K2_LEFT);
	check("psg moves left, silent elsewhere", psg(0xb4, 0xbf, 0));
	psg_tone(1, 880, 15);
	check("psg stays left", psg(0xb0, 0, 0));
	psg_side(1, K2_RIGHT);
	check("psg moves right", psg(0, 0xbf, 0xb0));
	psg_stereo(false);
	check("psg mono", psg(0, 0xb0, 0));
	psg_side(1, K2_LEFT);
	check("psg stays mono", psg(0, 0xb0, 0));
	psg_stereo(true);
	check("psg stereo again", psg(0xb0, 0xbf, 0));
	psg_tone(1, 0, 0);
	check("psg off", psg(0xbf, 0, 0));
	psg_side(1, K2_RIGHT);
	check("psg moves silently", psg(0, 0, 0));
	psg_side(3, K2_LEFT);
	psg_tone(3, 5, 15);
	check("psg noise", psg(0xf0, 0, 0));
	init_psg();
	clear();
	psg_tone(3, 5, 15);
	check("init_psg: both", psg(0, 0xf0, 0));
	psg_tone(3, 0, 0);

	init_opl();
	opl_voice(11, &sound);
	check("opl both", opl(0x35));
	opl_side(11, K2_LEFT);
	check("opl left", opl(0x15));
	opl_voice(11, &sound);
	check("opl_voice keeps the side", opl(0x15));
	opl_side(17, K2_RIGHT);
	opl_stereo(false);
	check("opl mono", opl(0x36));
	opl_stereo(true);
	check("opl stereo again", opl(0x26));
	opl_side(18, K2_LEFT);
	check("no such voice", opl(0x26));
	puts("STEREOTEST DONE");
	return 0;
}
