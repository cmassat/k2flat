// Four scenes, the last ten seconds of 2026, then the party. It shows most of what k2flat
// reaches, and makes everything itself: no files. The idea came from NormanY: see demo.txt.
//
// scenes.h has text effects, 192 sprites, the Boing ball and 3D. The countdown does all of this at once:
//
//   Line interrupt   a sky of 30 colours, which move
//   Tile maps        two cities, at two speeds
//   Sprites          the ball, its tower and the sign; the sign turns by its image address
//   Crowd            snow, then confetti and fireworks
//   Palette          windows, stars, lamps and mirrors change without being drawn again
//   Bitmap           stars and words
//   Sound            PSG, SID, OPL3 and MIDI together, in stereo
//
// SPACE goes on to the next scene, and after the countdown to the first. STOP ends it.
// Build it with ./build.sh examples/newyear/newyear.c examples/newyear/fill.s
#include <k2.h>
#include "show.h"
#include "sound.h"
#include "scenes.h"

#define SECONDS		10              // of countdown, 1 to 59
#define OLD_YEAR	2026            // on the sign, until midnight
#define NEW_YEAR	2027

#define BALL_TOP	14
#define BALL_LOW	122
#define SIGN_X		96
#define SIGN_Y		196
#define NUMBER_X	20
#define NUMBER_Y	52
#define TEXT_X		200
#define TEXT_Y		56

enum { S_BALL = 0, S_SIGN = 4, S_POLE = 8, S_CROWD = 16 };     // hardware sprites

static unsigned	pictures, late[2];       // late: in the countdown, and in the party

// ---- The sky

#define BANDS		30
static K2Line	sky[BANDS + 1];
static char		shade[BANDS][3];        // blue, green, red
static char		glow;                   // more at the end of the countdown

static void make_sky(void)
{
	for (char i = 0; i < BANDS; i++)
		line_write(sky + i, 8 * i, 0xf0100dul, shade[i], 3);
	line_end(sky + BANDS);
}

static void move_sky(unsigned t, bool party)    // a third of it each frame
{
	for (char i = t % 3; i < BANDS; i += 3)
	{
		char	low = i < 20 ? i : 20;
		if (party)
		{
			char	a = (char)(t >> 1) + 2 * i;
			shade[i][0] = 60 + SINE(a) / 2;
			shade[i][1] = 14 + low / 2;
			shade[i][2] = 48 + SINE(a + 24) / 2;
		}
		else
		{
			char	wave = (SINE((char)(t >> 2) + 3 * i) + 64) >> 4;
			shade[i][0] = 24 + 4 * low + wave;
			shade[i][1] = low + (low >> 1);
			shade[i][2] = 4 + low * 2 + (low * glow >> 3) + wave;
		}
	}
}

// ---- Colours

static const char	hues[6][3] = {
	{255, 220, 90}, {120, 230, 255}, {255, 110, 190}, {130, 255, 130}, {255, 140, 60}, {190, 150, 255}
};

static void color_ball(char which)          // 16 colours: two kinds of mirror
{
	for (char k = 0; k < 2; k++)
	{
		const char *	h = hues[(which + k) % 6];
		for (char s = 0; s < 8; s++)
		{
			char	white = s == 7 ? 70 : 0, c[3];
			for (char i = 0; i < 3; i++)
			{
				unsigned	v = (unsigned)h[i] * (s + 1) / 8 + white;
				c[i] = v > 255 ? 255 : v;
			}
			set_palette(BALL + 8 * k + s, c[0], c[1], c[2]);
		}
	}
}

static void color_start(void)
{
	set_palette(UNLIT, 44, 26, 20);
	set_palette(PANEL, 16, 14, 24);
	set_palette(STEEL, 190, 200, 220);
	set_palette(STEEL_DARK, 100, 110, 140);
	set_palette(WALL, 14, 14, 26);
	set_palette(WALL_EDGE, 60, 60, 90);
	set_palette(FAR_WALL, 34, 30, 66);
	set_palette(FAR_EDGE, 74, 66, 120);
	set_palette(FAR_WINDOW, 150, 130, 100);
	set_palette(WORDS, 150, 190, 255);
	for (char i = 0; i < 8; i++)
		set_palette(WINDOWS + i, i & 1 ? 250 : 34, i & 1 ? 200 : 34, i & 1 ? 110 : 54);
}

static void color_move(unsigned t, char beat)   // beat: frames since the last second
{
	if (!(t & 7))                       // a window lights up or goes dark
	{
		char	n = pick(8), on = pick(3);
		set_palette(WINDOWS + n, on ? 250 : 34, on ? 200 : 34, on ? 110 : 54);
	}
	char	star = t & 3, light = 150 + SINE((char)(t >> 1) + 16 * star);
	set_palette(STARS + star, light, light, 210);
	if (!(t & 1))
	{
		char	fade = beat < 48 ? 4 * beat : 192;      // bright on the second
		set_palette(NUMBER, 255, 255 - fade / 2, 255 - fade);
	}
	else
	{
		bool	flash = (t & 32) != 0;
		set_palette(BEACON, 255, flash ? 240 : 60, flash ? 200 : 40);
	}
}

// ---- The sign: each digit is a strip of 320 rows, seen through a sprite of 32

static int	sign_from[4], sign_to[4];
static char	sign_age, sign_time[4];

static void sign_turn(int year, bool spin)
{
	for (char i = 4; i-- > 0;)
	{
		sign_from[i] = sign_to[i] % DIGIT_ROWS;
		sign_to[i] = 32 * (year % 10);
		sign_time[i] = 14;
		if (spin)
		{
			sign_to[i] += 3 * DIGIT_ROWS;
			sign_time[i] = 70 + 24 * i;
		}
		year /= 10;
	}
	sign_age = 0;
}

static void sign_move(char frames)
{
	if (sign_age < 250)
		sign_age += frames;
	for (char i = 0; i < 4; i++)
	{
		int		row = sign_to[i];
		if (sign_age < sign_time[i])
			row = sign_from[i] + (int)((long)(sign_to[i] - sign_from[i]) * sign_age / sign_time[i]);
		sprite_image(S_SIGN + i, digits + 32ul * (row % DIGIT_ROWS), 32);
	}
}

// ---- Words at the right, one letter each frame

#define LINES		4
#define WIDE		14
static const char * const	pages[][LINES] = {
	{"K2FLAT", "PLAIN C ON THE", "65C816, WITH", "24-BIT POINTER"},
	{"A CROWD", "OF SNOWFLAKES", "SHARES THE", "SPRITES"},
	{"TWO TILE MAPS", "SCROLL AT TWO", "SPEEDS", ""},
	{"30 COLOURS OF", "SKY FROM THE", "LINE INTERRUPT", ""},
	{"TICK ON THE", "LEFT, TOCK ON", "THE RIGHT:", "STEREO PSG"}
};
#define PAGES		(sizeof(pages) / sizeof(pages[0]))
static char	page, page_line = LINES, page_column;

static void page_start(char n)
{
	page = n;
	page_line = page_column = 0;
}

static void page_move(void)
{
	if (page_line >= LINES)
		return;
	const char *	text = pages[page][page_line];
	char			c = page_column < strlen(text) ? text[page_column] : ' ';
	letter(TEXT_X + 8 * page_column, TEXT_Y + 12 * page_line, c, page_line ? WORDS : LIT);
	if (++page_column == WIDE)
	{
		page_column = 0;
		page_line++;
	}
}

// ---- Snow and confetti, in quarter pixels; sparks in sixteenths

#define FLAKES		54
#define PIECES		32
#define ROCKETS		3
#define SPARKS		12

static int	flake_x[FLAKES], flake_y[FLAKES];
static far_t	flake_art[4], spark_art[8];     // worked out once

static void snow_start(void)
{
	for (char i = 0; i < 4; i++)
		flake_art[i] = flakes + 64 * (i == 3 ? 0 : i);
	for (char i = 0; i < 8; i++)
		spark_art[i] = sparks + 64 * i;
	for (char i = 0; i < FLAKES; i++)
	{
		flake_x[i] = pick(1280);
		flake_y[i] = (int)pick(960);
	}
}

static void snow_move(unsigned t, char count, bool party)
{
	char	turn = (char)(t >> 3);
	for (char i = 0; i < count; i++)
	{
		char	kind = i & 3;
		int		y = flake_y[i] + (party ? 4 : 2) + kind, x = flake_x[i] + (SINE(turn + 8 * i) >> 5);
		if (y > 960)
		{
			y = -32;
			x = pick(1280);
		}
		flake_x[i] = x;
		flake_y[i] = y;
		if (party)
			crowd_add(x >> 2, y >> 2, spark_art[i & 7], 8, 0);
		else
			crowd_add(x >> 2, y >> 2, flake_art[kind], 8, 0);
	}
}

static int	rocket_x[ROCKETS], rocket_y[ROCKETS];
static char	rocket_age[ROCKETS], rocket_top[ROCKETS], rocket_color[ROCKETS];
static int	spark_x[ROCKETS][SPARKS], spark_y[ROCKETS][SPARKS];
static signed char	spark_dx[SPARKS], spark_dy[SPARKS];

static void rockets_start(void)
{
	for (char i = 0; i < SPARKS; i++)       // two rings
	{
		char	a = i * 64 / SPARKS;
		spark_dx[i] = i & 1 ? COSINE(a) / 2 : COSINE(a) / 3;
		spark_dy[i] = i & 1 ? SINE(a) / 2 : SINE(a) / 3;
	}
	for (char k = 0; k < ROCKETS; k++)
		rocket_age[k] = 200 + 14 * k;       // 200 to 255: waiting
}

static void rockets_move(void)
{
	for (char k = 0; k < ROCKETS; k++)
	{
		char	age = rocket_age[k];
		if (age >= 200)
		{
			if (++rocket_age[k])
				continue;
			rocket_x[k] = 20 + pick(270);
			rocket_y[k] = 190;
			rocket_top[k] = 26 + pick(60);
			rocket_color[k] = pick(8);
			age = rocket_age[k] = 0;
		}
		if (!age)                           // on its way up
		{
			rocket_y[k] -= 4;
			crowd_add(rocket_x[k], rocket_y[k], spark_art[5], 8, 0);
			if (rocket_y[k] <= rocket_top[k])
			{
				for (char i = 0; i < SPARKS; i++)
				{
					spark_x[k][i] = rocket_x[k] << 4;
					spark_y[k][i] = rocket_y[k] << 4;
				}
				psg_side(3, rocket_x[k] < 110 ? K2_LEFT : rocket_x[k] > 210 ? K2_RIGHT : K2_BOTH);
				psg_play(3, boom);
				rocket_age[k] = 1;
			}
			continue;
		}
		int			fall = (age >> 1) - 4;
		int		*	px = spark_x[k], * py = spark_y[k];
		far_t		color = spark_art[rocket_color[k]], white = spark_art[5];
		for (char i = 0; i < SPARKS; i++, px++, py++)
		{
			*px += spark_dx[i];
			*py += spark_dy[i] + fall;
			if (age < 34 || (age ^ i) & 1)      // going out
				crowd_add(*px >> 4, *py >> 4, i & 1 ? white : color, 8, 0);
		}
		rocket_age[k] = age == 48 ? 216 + pick(30) : age + 1;
	}
}

// ---- The show

static void ball_show(int y, unsigned t)
{
	far_t	view = ball_views + 4096ul * ((t >> 2) & (VIEWS - 1));
	for (char i = 0; i < 4; i++)
	{
		sprite_image(S_BALL + i, view + 1024 * i, 32);
		sprite_move(S_BALL + i, 128 + 32 * (i & 1), y + 32 * (i >> 1));
	}
	for (char i = 0; i < 3; i++)            // glints, each in a new place every 16 frames
	{
		char	a = (char)((t + 6 * i) >> 4) * 23 + 21 * i, near = 10 + 5 * i;
		crowd_add(156 + (COSINE(a) * near >> 6), y + 28 + (SINE(a) * near >> 6), flakes + 64 * 3, 8, 0);
	}
}

static void make_picture(void)
{
	init_bitmap();
	color_start();
	color_ball(0);
	set_palette(LIT, 255, 190, 60);
	for (int i = 0; i < 160; i++)
		bitmap_pixel(pick(320), pick(150), STARS + (i & 3));
	make_cities();
	for (char i = 0; i < 4; i++)
	{
		sprite_image(S_SIGN + i, digits, 32);
		sprite_move(S_SIGN + i, SIGN_X + 32 * i, SIGN_Y);
		sprite_show(S_SIGN + i);
		sprite_show(S_BALL + i);
	}
	for (char i = 0; i < 6; i++)
	{
		sprite_image(S_POLE + i, pole + (i ? 0 : 1024), 32);
		sprite_move(S_POLE + i, 144, 6 + 32 * i);
		sprite_show(S_POLE + i);
	}
	make_sky();
	crowd_use(S_CROWD, 128 - S_CROWD);
}

static char	number[2];                      // on the screen: the seconds left

static void number_show(char left)
{
	char	new[2];
	new[0] = left > 9 ? '0' + left / 10 : ' ';
	new[1] = '0' + left % 10;
	for (char i = 0; i < 2; i++)
	{
		big_change(NUMBER_X + 46 * i, NUMBER_Y, number[i], new[i], 6, NUMBER);
		number[i] = new[i];
	}
}

static char	rest;                           // the second whose other half is still to do

static void second_rest(void)               // one frame later, or both would be late
{
	char	past = 60 - rest;
	letter(NUMBER_X + 48, 110, '0' + past / 10, WORDS);
	letter(NUMBER_X + 56, 110, '0' + past % 10, WORDS);
	color_ball(rest);
	rest = 0;
}

static void second(char left)               // everything that happens on one
{
	char	gone = SECONDS - left;
	number_show(left);
	rest = left;
	psg_play(left & 1, left & 1 ? tock : tick);
	bass(left & 1, 5 + gone);
	opl_note(left % 6, 440 + 44 * gone);
	midi_note(9, 47, 60 + 5 * gone);    // a drum
	glow = 1 + gone;
	if (!(gone & 1))                    // a page takes just under a second to write
		page_start((gone >> 1) % PAGES);
	if (left == SECONDS / 2)
		chord(48, 5);
}

typedef struct
{
	int		x, y;
	char	c, size;
} Letter;

static const Letter	greeting[] = {
	{14, 60, 'H', 3}, {38, 60, 'A', 3}, {62, 60, 'P', 3}, {86, 60, 'P', 3}, {110, 60, 'Y', 3},
	{204, 44, 'N', 3}, {228, 44, 'E', 3}, {252, 44, 'W', 3},
	{192, 76, 'Y', 3}, {216, 76, 'E', 3}, {240, 76, 'A', 3}, {264, 76, 'R', 3}, {288, 76, '!', 3}
};
#define GREETING	(sizeof(greeting) / sizeof(greeting[0]))

static Ending show(void)
{
	static const char	clock[] = "11:59:";
	char		left = SECONDS, beat = 0, letters = 0;
	bool		party = false;
	unsigned	last, t = 0, since = 0;     // frames from the start, and since midnight

	glow = 0;
	bitmap_box(8, 40, 128, 84, 0);
	bitmap_box(180, 40, 136, 84, 0);
	for (char i = 0; i < 6; i++)
		letter(NUMBER_X + 8 * i, 110, clock[i], WORDS);
	number[0] = number[1] = ' ';
	sign_turn(OLD_YEAR, false);
	snow_start();
	rockets_start();
	chord(53, 4);
	second(left);
	last = frame_count();

	for (;;)
	{
		unsigned	now = frame_count();
		char		frames = now - last;
		last = now;
		if (pictures)
			late[party] += frames > 1 ? frames - 1 : 0;
		pictures++;
		t += frames;
		beat += frames;
		if (rest)
			second_rest();
		if (beat >= 60)
		{
			beat -= 60;
			if (!party && --left)
				second(left);
			else if (!party)                // midnight
			{
				party = true;
				since = 0;
				sign_turn(NEW_YEAR, true);
				bitmap_box(8, 40, 128, 84, 0);
				bitmap_box(180, 40, 136, 84, 0);
				page_line = LINES;
				chord(0, 0);
				bass_stop();
				bells();
			}
			else
				color_ball((char)(t >> 5) % 6);
		}
		if (party)
		{
			since += frames;
			if (letters < GREETING && since >= 5u * letters)
			{
				const Letter *	l = greeting + letters++;
				big_letter(l->x, l->y, l->c, l->size, NUMBER);
			}
			if (since > 90 && since - frames <= 90)
				song_start();
			song_update(frames);
			char	h = (char)(since >> 4) % 6;
			if (!(since & 15))
				set_palette(LIT, hues[h][0], hues[h][1], hues[h][2]);
		}

		int		y = BALL_LOW;
		if (!party)
			y = BALL_TOP + (int)((unsigned long)(BALL_LOW - BALL_TOP) *
				((unsigned)(SECONDS - left) * 60 + beat) / (SECONDS * 60u));
		move_sky(t, party);
		color_move(t, beat);
		page_move();
		sign_move(frames);
		ball_show(y, party ? 2 * t : t);
		tilemap_scroll(0, (t >> 1) & 511, 0);
		tilemap_scroll(1, (t >> 2) & 511, 0);
		snow_move(t, party ? PIECES : FLAKES, party);
		if (party)
			rockets_move();
		psg_update();
		crowd_show(sky);
		sprites_flush();
		wait_frame();

		input_update();
		if (key_down(K2_KEY_STOP))
			return STOP;
		char	key = key_get();
		if (key == ' ')
		{
			set_palette(LIT, 255, 190, 60);
			if (song_on && song_note)
				midi_note(0, song_note, 0);
			song_on = false;
			chord(0, 0);
			bass_stop();
			return NEXT;
		}
	}
}

int main(void)
{
	init_text();
	init_input();
	text_goto(3, 8);
	puts("HAPPY NEW YEAR");
	puts("\n   A k2flat show: plain C, no files.");
	puts("\n   Polishing the mirrors...");
	if (!get_memory() || !scene_memory())
		return 1;
	unsigned	began = frame_count();
	make_ball();
	make_digits();
	make_small();
	puts("\n   Cutting out the letters...");
	make_letters();
	make_balls();
	puts("\n   Painting the Boing ball...");
	make_boing();
	puts("\n   Tuning the instruments...");
	start_sound();
	unsigned	making = frame_count() - began;
	Ending	end;
	do
	{
		groove_start();
		end = text_scene();
		if (end == NEXT)
			end = swarm_scene();
		if (end == NEXT)
			end = boing_scene();
		if (end == NEXT)
			end = solid_scene();
		groove_stop();
		if (end == NEXT)
		{
			lines_show(0);
			wait_frame();
			make_picture();
			sprites_batch(true);
			pictures = 0;
			end = show();
			sprites_batch(false);
		}
	} while (end == NEXT);
	stop_sound();
	lines_show(0);
	wait_frame();
	tilemap_hide(0);
	tilemap_hide(1);
	for (char i = 0; i < 128; i++)
		sprite_hide(i);
	show_text();
	printf("\n   %u PICTURES. LATE: %u COUNTDOWN, %u PARTY. MADE IN %u.\n", pictures, late[0], late[1], making);
	for (char i = 0; i < SCENES; i++)
		printf("\n   SCENE %u: %u PICTURES IN %u FRAMES", i + 1, scene_pictures[i], scene_ticks[i]);
	puts("\n\n   NEW YEAR DONE");
	return 0;
}
