// The sound: four chips at once, and no files.
//   PSG    tick on the left, tock on the right; rockets on the side where they burst
//   SID    the bass, one SID on each side
//   OPL3   the bells
//   MIDI   strings on the left, a choir on the right, a trumpet in the middle

static const K2Note	tick[] = {{2100, 11, 1}, {1500, 7, 1}, {0, 0, 0}};
static const K2Note	tock[] = {{1500, 11, 1}, {1000, 7, 1}, {0, 0, 0}};
static const K2Note	boom[] = {{6, 14, 3}, {5, 11, 5}, {6, 8, 7}, {6, 5, 9}, {6, 2, 12}, {0, 0, 0}};

static const unsigned	bass_hz[12] = {65, 69, 73, 78, 82, 87, 92, 98, 104, 110, 117, 123};    // C2 up

static void start_sound(void)
{
	// Soft and round: a higher first multiplier, or a lower level after it, hurts the ears
	static const K2OplVoice	bell = {{0x04, 0x26, 0xf4, 0x34, 0}, {0x01, 0x0c, 0xd3, 0x34, 0}, 0};

	init_psg();
	init_sid();
	init_opl();
	init_midi();
	psg_side(0, K2_LEFT);
	psg_side(1, K2_RIGHT);
	sid_voice(0, K2_PULSE, 0, 9, 4, 6);
	sid_voice(3, K2_SAW, 0, 9, 3, 6);
	for (char i = 0; i < 6; i++)
	{
		opl_voice(i, &bell);
		opl_side(i, i & 1 ? K2_RIGHT : K2_LEFT);
	}
	for (char i = 0; i < 30; i++)           // the synth is busy after its reset
		wait_frame();
	midi_instrument(0, 56);             // trumpet
	midi_instrument(1, 48);             // strings
	midi_instrument(2, 52);             // choir
	midi_control(0, 10, 64);
	midi_control(1, 10, 16);
	midi_control(2, 10, 112);
	midi_control(1, 7, 84);
	midi_control(2, 7, 84);
}

static void stop_sound(void)
{
	for (char i = 0; i < 4; i++)
		psg_tone(i, 0, 0);
	for (char i = 0; i < 6; i++)
	{
		sid_release(i);
		opl_release(i);
	}
	midi_stop();
}

static void bass(char side, char note)      // semitones above C2
{
	unsigned	hz = bass_hz[note % 12] << (note / 12);
	sid_note(side ? 3 : 0, hz);
}

static void bass_stop(void)                 // a SID note goes on until it is released
{
	sid_release(0);
	sid_release(3);
}

static char	chord_now;                      // its lowest note, or 0

static void chord(char root, char third)    // 0: none
{
	for (char i = 0; i < 3; i++)
	{
		static char	held[3];
		char	note = root ? root + (i == 0 ? 0 : i == 1 ? third : 7) : 0;
		if (chord_now)
		{
			midi_note(1, held[i], 0);
			midi_note(2, held[i] + 12, 0);
		}
		held[i] = note;
		if (note)
		{
			midi_note(1, note, 80);
			midi_note(2, note + 12, 70);
		}
	}
	chord_now = root;
}

static void bells(void)                     // all together, for midnight
{
	static const unsigned	hz[6] = {349, 440, 523, 698, 880, 1047};
	for (char i = 0; i < 6; i++)
		opl_note(i, hz[i]);
	midi_note(9, 49, 120);              // cymbals
	midi_note(9, 57, 110);
}

// Auld Lang Syne, which is traditional. Lengths are in eighths of a bar.
#define EIGHTH		17                  // frames

static const char	song[][2] = {
	{60, 2},
	{65, 3}, {65, 1}, {65, 2}, {69, 2},		{67, 3}, {65, 1}, {67, 2}, {69, 2},
	{65, 3}, {65, 1}, {69, 2}, {72, 2},		{74, 6}, {74, 2},
	{72, 3}, {69, 1}, {69, 2}, {65, 2},		{67, 3}, {65, 1}, {67, 2}, {69, 2},
	{65, 3}, {62, 1}, {62, 2}, {60, 2},		{65, 6}, {74, 2},
	{72, 3}, {69, 1}, {69, 2}, {65, 2},		{67, 3}, {65, 1}, {67, 2}, {74, 2},
	{72, 3}, {69, 1}, {69, 2}, {72, 2},		{74, 6}, {74, 2},
	{72, 3}, {69, 1}, {69, 2}, {65, 2},		{67, 3}, {65, 1}, {67, 2}, {69, 2},
	{65, 3}, {62, 1}, {62, 2}, {60, 2},		{65, 8}
};
// Root and third for every half bar, from the first whole bar on
static const char	harmony[32][2] = {
	{53, 4}, {53, 4}, {48, 4}, {48, 4}, {53, 4}, {53, 4}, {58, 4}, {58, 4},
	{53, 4}, {53, 4}, {48, 4}, {48, 4}, {58, 4}, {48, 4}, {53, 4}, {53, 4},
	{53, 4}, {53, 4}, {48, 4}, {48, 4}, {53, 4}, {53, 4}, {58, 4}, {58, 4},
	{53, 4}, {53, 4}, {48, 4}, {48, 4}, {58, 4}, {48, 4}, {53, 4}, {53, 4}
};
#define SONG_NOTES	(sizeof(song) / sizeof(song[0]))

static char	song_at, song_left, song_eighth, song_frame, song_note;
static bool	song_on;

static void song_start(void)
{
	song_at = song_left = song_eighth = song_frame = song_note = 0;
	song_on = true;
}

static void song_step(void)                 // every eighth
{
	if (!song_left)
	{
		if (song_note)
			midi_note(0, song_note, 0);
		song_note = 0;
		if (song_at == SONG_NOTES)
		{
			chord(0, 0);
			bass_stop();
			song_on = false;
			return;
		}
		song_note = song[song_at][0];
		song_left = song[song_at++][1];
		midi_note(0, song_note, 112);
		static const unsigned	bell_hz[15] = {523, 554, 587, 622, 659, 698, 740, 784, 831, 880, 932, 988, 1047, 1109, 1175};
		opl_note(song_at & 3, bell_hz[song_note - 60]);
	}
	song_left--;
	if (song_eighth >= 2)
	{
		char	at = song_eighth - 2;
		if (!(at & 3) && at < 128)
		{
			const char *	h = harmony[at >> 2];
			if (h[0] != chord_now)
				chord(h[0], h[1]);
			bass(0, h[0] - 36);
		}
		else if (!(at & 1) && at < 128)
			bass(1, harmony[at >> 2][0] - 29);
		if (!(at & 1))
			midi_note(9, at & 2 ? 38 : 36, at & 2 ? 60 : 84);   // drums
	}
	song_eighth++;
}

static void song_update(char frames)
{
	while (song_on && frames--)
		if (!song_frame--)
		{
			song_frame = EIGHTH - 1;
			song_step();
		}
}

// ---- The music of the scenes: four chords, with a bass, bells and drums

#define GROOVE		9                       // frames for a sixteenth

static char	groove_frame, groove_step;

static void groove_start(void)
{
	groove_frame = groove_step = 0;
}

static void groove_stop(void)
{
	chord(0, 0);
	bass_stop();
}

static void groove(char frames)
{
	static const char	roots[4][2] = {{57, 3}, {53, 4}, {48, 4}, {55, 4}};
	static const char	bell[8] = {0, 7, 12, 7, 16, 12, 7, 12};
	while (frames--)
	{
		if (groove_frame)
		{
			groove_frame--;
			continue;
		}
		groove_frame = GROOVE - 1;
		char			at = groove_step++ & 63, beat = at & 15;
		const char *	h = roots[at >> 4];
		if (!beat)
			chord(h[0], h[1]);
		if (!(at & 1))
		{
			char	note = h[0] - 48 + bell[(at >> 1) & 7];
			if (bell[(at >> 1) & 7] == 16)
				note += h[1] - 4;               // the third is minor in the first chord
			opl_note((at >> 1) % 6, bass_hz[note % 12] << (2 + note / 12));      // 260 to 1050 Hz
			midi_note(9, 42, 50);               // hi-hat
		}
		if ((at & 3) != 1)
			bass(at & 1, h[0] - 48 + (at & 2 ? 12 : 0));
		if (!(at & 7))
			midi_note(9, at & 8 ? 38 : 36, 90);
	}
}
