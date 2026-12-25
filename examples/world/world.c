// Isles: fly over a world of 4096 x 4096 pixels, 218 screens, before the time is up.
// Reach all 8 beacons, the blinking dots on the map. Each fills the shield.
// A drone that hits you costs 10 seconds and some shield. 25 gems mend the shield, and
// give back half the time that drones took since the last 25. A big green one counts
// as 2. It needs no files.
//
// Joystick (either port), arrow keys or WASD: fly. Fire or SPACE: shoot, start.
// N on the title: another world. STOP (Esc): leave. Left alone, it plays by itself.
//
// This is what flat memory is for: the world is one block of 256 KB, read through an
// ordinary pointer, and all 7500 gems and drones are one array of 60 KB.
#include <k2.h>

#include "font.h"
#include "land.h"
#include "art.h"

// ---- Text, on tile map 0 in front of the land

#define FONT_SET	4
#define RADAR_X		248
#define RADAR_Y		168

static far_t	text_tiles, text_cells;

// The top line and the shield are in 10 sprites side by side, in front of the others.
// 10 more, for lines 4 to 7, show how the game ended.
#define STRIP		7               // the first of them
#define STRIP_END	(STRIP + 20)
#define STRIP_SIZE	(20 * 1024)

static far_t	strip;

static bool init_words(void)
{
	text_tiles = gfx_alloc(64 * 64);
	text_cells = gfx_alloc(2 * 40 * 30 + 2);
	strip = gfx_alloc(STRIP_SIZE);
	if (!text_tiles || !text_cells || !strip)
		return false;
	unsigned char *	at = K2_PTR(text_tiles);
	for (char c = 0; c < 64; c++)
		for (char y = 0; y < 8; y++)
		{
			char	bits = font[c][y], shade = bits << 1 | bits >> 1;      // an outline
			if (y)
				shade |= font[c][y - 1];
			if (y < 7)
				shade |= font[c][y + 1];
			for (char x = 0; x < 8; x++)
				*at++ = bits & (0x80 >> x) ? K2_WHITE : shade & (0x80 >> x) ? 16 : 0;
		}
	tile_set(FONT_SET, text_tiles);
	tilemap_show(0, text_cells + 2, 40, 30);
	tilemap_fill(0, FONT_SET << 8);
	return true;
}

static void words(char x, char y, const char * s)
{
	for (; *s; s++)
		tilemap_put(0, x++, y, (FONT_SET << 8) + ((*s - 32) & 63));
}

static void strip_put(char x, char y, char c)       // y 0 to 7
{
	const unsigned long	*	from = (const unsigned long *)K2_PTR(text_tiles + 64 * ((c - 32) & 63));
	unsigned long		*	to = (unsigned long *)K2_PTR(strip + 1024 * (10 * (y >> 2) + (x >> 2)) + 256 * (y & 3) + 8 * (x & 3));
	for (char i = 0; i < 8; i++, from += 2, to += 8)
	{
		to[0] = from[0];
		to[1] = from[1];
	}
}

static void strip_words(char x, char y, const char * s)
{
	while (*s)
		strip_put(x++, y, *s++);
}

static void strip_middle(char y, const char * s)
{
	strip_words((40 - strlen(s)) / 2, y, s);
}

static void middle(char y, const char * s)
{
	words((40 - strlen(s)) / 2, y, s);
}

static void number(char x, char y, unsigned n, char digits)
{
	while (digits--)
	{
		strip_put(x + digits, y, '0' + n % 10);
		n /= 10;
	}
}

// ---- Things: gems, drones and beacons

#define GROUPS		1200            // of 5 gems
#define DRONES		1500
#define BEACONS		8
#define THINGS		(5 * GROUPS + DRONES)
#define SECTORS		32              // each way, 128 pixels wide

typedef enum Kind { IS_GEM, IS_BIG_GEM, IS_DRONE, IS_BEACON, GONE = 0x80 } Kind;    // GONE is added

typedef struct Thing                // 8 bytes; drones circle around x, y
{
	int			x, y;
	char		kind, phase;
	unsigned	spare;              // things + n is fastest for a power of two
} Thing;

// The things of one sector are side by side, so that looking at it is one short walk.
static Thing	*	things;             // an array of THINGS
static unsigned		sectors[SECTORS * SECTORS + 1];     // where each one's things begin
static Thing		beacons[BEACONS];
static __near int	circle[256];
static bool			counting;

static void put_thing(char kind, int x, int y)
{
	unsigned	*	s = sectors + SECTORS * (y >> 7) + (x >> 7);
	char			phase = pick(256);
	if (counting)
	{
		s[1]++;
		return;
	}
	Thing	*	t = things + s[0]++;
	t->x = x;
	t->y = y;
	t->kind = kind;
	t->phase = phase;
}

static bool dry(int x, int y)
{
	return world[(unsigned long)(y >> 3) * CELLS + (x >> 3)] >= SAND << 4;
}

static void scatter(void)
{
	static const int	ring[6] = {0, 20, 12, -12, -20, 0};
	for (unsigned i = 0; i < GROUPS; i++)
	{
		keep_playing();
		int		x = 64 + 15 * pick(256) + pick(128), y = 64 + 15 * pick(256) + pick(128);
		bool	line = pick(2);
		for (char k = 0; k < 5; k++)
		{
			char	kind = k == 2 ? IS_BIG_GEM : IS_GEM;
			if (line)
				put_thing(kind, x + 18 * k - 36, y);
			else
				put_thing(kind, x + ring[k], y + ring[(k + 4) % 5]);
		}
	}
	for (unsigned i = 0; i < DRONES; i++)
	{
		if (!(i & 7))
			keep_playing();
		int		x = 64 + 15 * pick(256) + pick(128), y = 64 + 15 * pick(256) + pick(128);
		put_thing(IS_DRONE, x, y);
	}
}

static void put_things(void)
{
	// One beacon in each eighth of the world, on land if there is any.
	for (char i = 0; i < BEACONS; i++)
	{
		Thing	*	t = beacons + i;
		char		tries = 60;
		do
		{
			t->x = 1024 * (i & 3) + 128 + 3 * pick(256);
			t->y = 2048 * (i >> 2) + 128 + 7 * pick(256);
		}
		while (!dry(t->x, t->y) && --tries);
		t->kind = IS_BEACON;
	}

	// Twice with the same random numbers: count each sector's things, then place them.
	unsigned	keep = seed;
	for (unsigned i = 0; i <= SECTORS * SECTORS; i++)
		sectors[i] = 0;
	counting = true;
	scatter();
	for (unsigned i = 0; i < SECTORS * SECTORS; i++)
		sectors[i + 1] += sectors[i];
	seed = keep;
	counting = false;
	scatter();
	for (unsigned i = SECTORS * SECTORS; i; i--)    // each start had moved to the next one
		sectors[i] = sectors[i - 1];
	sectors[0] = 0;
}

static void bring_back(void)                // what the last game took
{
	Thing	*	t = things;
	for (unsigned n = THINGS; n; n--, t++)
		t->kind &= ~GONE;
	for (char i = 0; i < BEACONS; i++)
		beacons[i].kind &= ~GONE;
}

// ---- Sound: a tune on the OPL3, effects on the PSG

static const K2Note	gem_sound[] = {{1319, 9, 3}, {1760, 9, 4}, {1760, 4, 4}, {0, 0, 0}};
static const K2Note	shot_sound[] = {{1400, 7, 1}, {1000, 6, 1}, {700, 5, 1}, {450, 4, 2}, {0, 0, 0}};
static const K2Note	boom_sound[] = {{5, 13, 4}, {6, 12, 6}, {6, 8, 6}, {6, 4, 8}, {0, 0, 0}};
static const K2Note	hurt_sound[] = {{220, 14, 5}, {165, 14, 5}, {110, 14, 12}, {110, 7, 8}, {0, 0, 0}};
static const K2Note	beacon_sound[] = {
	{523, 13, 6}, {659, 13, 6}, {784, 13, 6}, {1047, 13, 14}, {1047, 8, 8}, {1047, 4, 8}, {0, 0, 0}
};

static const unsigned	hz[] = {110, 123, 131, 147, 165, 175, 196, 220, 247, 262, 294, 330, 349, 392, 440, 494, 523, 587, 659};
static const char		roots[8] = {0, 0, 5, 5, 2, 2, 6, 4};
static const char		tune[64] = {        // index into hz + 1; 0 holds the note
	12, 0, 0, 14, 0, 0, 15, 0, 17, 0, 15, 0, 14, 0, 12, 0,
	13, 0, 0, 15, 0, 0, 17, 0, 18, 0, 17, 0, 15, 0, 13, 0,
	14, 0, 0, 12, 0, 0, 10, 0, 12, 0, 14, 0, 17, 0, 0, 0,
	14, 0, 0, 16, 0, 0, 14, 0, 12, 0, 11, 0, 12, 0, 0, 0
};
static unsigned			beat;
static char				beat_wait;

static void start_music(void)
{
	static const K2OplVoice	bass = {{0x21, 0x1a, 0xf4, 0x64, 0x00}, {0x21, 0x06, 0xf3, 0x56, 0x00}, 0x3a};
	static const K2OplVoice	pluck = {{0x02, 0x22, 0xf5, 0x55, 0x00}, {0x01, 0x14, 0xf4, 0x76, 0x00}, 0x34};
	static const K2OplVoice	lead = {{0x21, 0x1e, 0xa2, 0x33, 0x01}, {0x21, 0x0a, 0x83, 0x45, 0x00}, 0x36};
	init_opl();
	opl_voice(0, &bass);
	opl_voice(1, &pluck);
	opl_voice(2, &lead);
	beat = 0;
	beat_wait = 0;
}

static void update_sound(void)
{
	psg_update();
	if (beat_wait--)
		return;
	beat_wait = 7;
	char	step = beat & 7, root = roots[(beat >> 3) & 7];
	if (step == 0 || step == 3 || step == 6)
		opl_note(0, hz[root]);
	if (step & 1)
		opl_note(1, hz[root + 7 + (step == 3 ? 2 : step == 5 ? 4 : 0)]);
	if ((beat & 0x80) && tune[beat & 63])
		opl_note(2, hz[tune[beat & 63] - 1]);
	else if (!(beat & 0x80))
		opl_release(2);
	beat++;
}

static unsigned		played;             // the frame that the sound has got to

static void keep_playing(void)
{
	unsigned	now = frame_count();
	if (now == played)
		return;
	if (now - played > 8)               // it was not in use: do not catch up
		played = now - 1;
	input_update();                     // or a key let go meanwhile would still seem held
	for (; played != now; played++)
		update_sound();
}

static void leave(void)
{
	init_psg();                         // or the last notes would go on
	init_opl();
	k2_reset();
}

// ---- The map in the corner: 64 x 64 pixels in four sprites

static unsigned char * radar_at(char x, char y)
{
	return K2_PTR(radar) + (1024 * (2 * (y >> 5) + (x >> 5)) + 32 * (y & 31) + (x & 31));
}

static void draw_progress(int y)            // the title's map, and the radar
{
	if (y & 3)
		return;
	const char		*	from = world + (unsigned long)y * CELLS;
	unsigned char	*	to = K2_PTR(K2_BITMAP) + 320ul * (56 + (y >> 2)) + 96;
	for (unsigned x = 0; x < 128; x++, from += 4)
	{
		char	color = LAND + 1 + ((*from >> 4) << 2);
		*to++ = color;
		if (!(y & 7) && !(x & 1))
			*radar_at(x >> 1, y >> 3) = (x >> 1) == 63 || !(x >> 1) || !y || y == 504 ? K2_WHITE : color;
	}
}

static char		beacon_under[BEACONS][4];   // the radar's own colours there

static void radar_beacon(char i, bool on)
{
	Thing	*	t = beacons + i;
	char		rx = t->x >> 6, ry = t->y >> 6;
	for (char k = 0; k < 4; k++)
		*radar_at(rx + (k & 1), ry + (k >> 1)) = !on || (t->kind & GONE) ? beacon_under[i][k] : K2_RED;
}

static void radar_clear(void)
{
	for (char i = 0; i < BEACONS; i++)
		radar_beacon(i, false);
}

// ---- The game

#define SHOTS		6
#define BURSTS		12
#define SHIELD		5
#define HIT_TIME	10              // seconds that a drone takes
#define FAR_OFF		20000           // nothing is this far from the screen

typedef struct Shot { int x, y, dx, dy; char left; } Shot;
typedef struct Burst { int x, y; char age; } Burst;     // age 0: none

static Shot		shots[SHOTS];
static Burst	bursts[BURSTS];
static int		x, y, dx, dy;           // the ship, in 1/8 pixels and 1/16 per frame
static int		look_x, look_y;         // top left of the screen, in the world
static char		heading, shield, found, gems, dazed, reload, next_burst;
static unsigned	score, seconds, frames, late, worst, most;
static unsigned	lost;                   // seconds that drones took, since the last 25 gems
static char		notice_left;            // frames
static bool		demo, over;

static void burst(int bx, int by)
{
	bursts[next_burst].x = bx;
	bursts[next_burst].y = by;
	bursts[next_burst].age = 1;
	next_burst = (next_burst + 1) % BURSTS;
}

static void notice(char sign, unsigned n)   // "-10 SECONDS", for a second
{
	char	s[12];
	strcpy(s, "    SECONDS");
	s[0] = sign;
	s[1] = n > 9 ? '0' + n / 10 % 10 : ' ';
	s[2] = '0' + n % 10;
	middle(7, s);
	notice_left = 60;
}

static void hurt(void)
{
	if (dazed || !shield)
		return;
	unsigned	taken = seconds < HIT_TIME ? seconds : HIT_TIME;
	shield--;
	seconds -= taken;
	lost += taken;
	notice('-', taken);
	dazed = 90;
	psg_play(1, hurt_sound);
}

static char autopilot(void)             // to the nearest beacon, shooting
{
	static char	target;
	if ((beacons[target].kind & GONE) || !(frames & 127))
	{
		unsigned	best = 0xffff;
		for (char i = 0; i < BEACONS; i++)
			if (!(beacons[i].kind & GONE))
			{
				unsigned	d = abs(beacons[i].x - (x >> 3)) / 2 + abs(beacons[i].y - (y >> 3)) / 2;
				if (d < best)
				{
					best = d;
					target = i;
				}
			}
	}
	int		tx = beacons[target].x - (x >> 3), ty = beacons[target].y - (y >> 3);
	char	joy = frames & 8 ? K2_JOY_BUTTON0 : 0;
	if (tx > 8)
		joy |= K2_JOY_RIGHT;
	if (tx < -8)
		joy |= K2_JOY_LEFT;
	if (ty > 8)
		joy |= K2_JOY_DOWN;
	if (ty < -8)
		joy |= K2_JOY_UP;
	return joy;
}

static char controls(void)
{
	input_update();
	char	joy = joy_state(0) | joy_state(1);
	if (key_down(K2_KEY_UP) || key_down(K2_KEY_W))
		joy |= K2_JOY_UP;
	if (key_down(K2_KEY_DOWN) || key_down(K2_KEY_S))
		joy |= K2_JOY_DOWN;
	if (key_down(K2_KEY_LEFT) || key_down(K2_KEY_A))
		joy |= K2_JOY_LEFT;
	if (key_down(K2_KEY_RIGHT) || key_down(K2_KEY_D))
		joy |= K2_JOY_RIGHT;
	if (key_down(K2_KEY_SPACE))
		joy |= K2_JOY_BUTTON0;
	return joy;
}

static void fly(char joy)
{
	int		ax = (joy & K2_JOY_RIGHT ? 1 : 0) - (joy & K2_JOY_LEFT ? 1 : 0);
	int		ay = (joy & K2_JOY_DOWN ? 1 : 0) - (joy & K2_JOY_UP ? 1 : 0);
	if (ax || ay)
	{
		static const char	wanted[9] = {14, 0, 2, 12, 0, 4, 10, 8, 6};
		char	turn = (wanted[3 * (ay + 1) + ax + 1] - heading) & 15;
		if (turn && (frames & 1))
			heading = (heading + (turn <= 8 ? 1 : 15)) & 15;
	}
	dx += 3 * ax - (dx + (dx < 0 ? 15 : 0)) / 16;
	dy += 3 * ay - (dy + (dy < 0 ? 15 : 0)) / 16;
	x += dx / 2;
	y += dy / 2;
	if (x < 8 * 24 || x > 8 * (PIXELS - 24))
	{
		x = x < 8 * 24 ? 8 * 24 : 8 * (PIXELS - 24);
		dx = 0;
	}
	if (y < 8 * 24 || y > 8 * (PIXELS - 24))
	{
		y = y < 8 * 24 ? 8 * 24 : 8 * (PIXELS - 24);
		dy = 0;
	}

	if (reload)
		reload--;
	else if (joy & K2_JOY_BUTTON0)
		for (char i = 0; i < SHOTS; i++)
			if (!shots[i].left)
			{
				Shot	*	s = shots + i;
				int			sx = SINE(heading), sy = -COSINE(heading);
				s->x = (x >> 3) + sx / 20;
				s->y = (y >> 3) + sy / 20;
				s->dx = sx / 32 + dx / 16;
				s->dy = sy / 32 + dy / 16;
				s->left = 32;
				reload = 7;
				psg_play(2, shot_sound);
				break;
			}

	// The screen looks a little ahead of the ship.
	int		want_x = inside((x >> 3) - 160 + dx, PIXELS - 320), want_y = inside((y >> 3) - 120 + dy / 2, PIXELS - 240);
	int		by_x = (want_x - look_x) / 8, by_y = (want_y - look_y) / 8;
	look_x += by_x < -7 ? -7 : by_x > 7 ? 7 : by_x;
	look_y += by_y < -7 ? -7 : by_y > 7 ? 7 : by_y;
}

// Is v less than r from 0? One comparison instead of two.
#define WITHIN(v, r)	((unsigned)((v) + (r)) < 2u * (r))

static __near int	aim_x[SHOTS], aim_y[SHOTS];    // the shots, on the screen

static bool shot_down(int tx, int ty)
{
	for (char i = 0; i < SHOTS; i++)
		if (WITHIN(aim_x[i] - tx, 11) && WITHIN(aim_y[i] - ty, 11))
		{
			shots[i].left = 0;
			aim_x[i] = FAR_OFF;
			return true;
		}
	return false;
}

static void reach_beacon(Thing * t)
{
	t->kind |= GONE;
	found++;
	score += 500;
	shield = SHIELD;
	middle(7, "SHIELD FULL");               // as wide as the other notices
	notice_left = 60;
	for (char i = 0; i < 5; i++)
		burst(t->x + pick(64) - 32, t->y + pick(64) - 32);
	psg_play(1, beacon_sound);
}

static void take_gem(Thing * t)
{
	char	worth = t->kind == IS_BIG_GEM ? 2 : 1;
	t->kind |= GONE;
	score += 10 * worth;
	psg_play(0, gem_sound);
	gems += worth;
	if (gems >= 25)
	{
		gems -= 25;
		if (shield < SHIELD)
			shield++;
		if (lost > 1)
		{
			seconds += lost / 2;
			notice('+', lost / 2);
			lost = 0;
		}
	}
}

// Everything near the screen: only the sectors around it are looked at. This is the
// busiest part of the game, so its small tables are __near.
static void show_things(void)
{
	int			ship_x = over ? FAR_OFF : (x >> 3) - look_x, ship_y = (y >> 3) - look_y;
	int			x0 = inside(look_x - 40, PIXELS - 1) >> 7, x1 = inside(look_x + 360, PIXELS - 1) >> 7;
	int			y0 = inside(look_y - 40, PIXELS - 1) >> 7, y1 = inside(look_y + 280, PIXELS - 1) >> 7;
	unsigned	count = 0;
	char		turn = (char)(frames >> 3), now = (char)frames;
	bool		armed = false;

	for (char i = 0; i < SHOTS; i++)
	{
		Shot	*	s = shots + i;
		aim_x[i] = FAR_OFF;
		if (!s->left)
			continue;
		s->left--;
		s->x += s->dx;
		s->y += s->dy;
		int		sx = s->x - look_x, sy = s->y - look_y;
		if ((unsigned)sx > 320 || (unsigned)sy > 240)
			s->left = 0;
		else
		{
			armed = true;
			aim_x[i] = sx;
			aim_y[i] = sy;
			crowd_add(sx - 4, sy - 4, art[SHOT], 8, 0);
		}
	}

	const int	left = look_x, top = look_y;
	for (int sy = y0; sy <= y1; sy++)
	{
		// Sectors side by side are side by side in the array, too.
		const unsigned	*	row = sectors + SECTORS * sy;
		Thing			*	t = things + row[x0];
		for (unsigned n = row[x1 + 1] - row[x0]; n; n--, t++)
		{
			char	kind = t->kind;
			if (kind & GONE)
				continue;
			int		tx = t->x - left, ty = t->y - top;
			if (kind == IS_GEM)
			{
				if ((unsigned)(tx + 8) >= 336 || (unsigned)(ty + 8) >= 256)
					continue;
				count++;
				if (WITHIN(tx - ship_x, 16) && WITHIN(ty - ship_y, 16))
					take_gem(t);
				else
					crowd_add(tx - 8, ty - 8, art[GEM + ((turn + t->phase) & 3)], 16, 0);
			}
			else if (kind == IS_BIG_GEM)
			{
				if ((unsigned)(tx + 12) >= 344 || (unsigned)(ty + 12) >= 264)
					continue;
				count++;
				if (WITHIN(tx - ship_x, 20) && WITHIN(ty - ship_y, 20))
					take_gem(t);
				else
					crowd_add(tx - 12, ty - 12, art[BIG_GEM + ((turn + t->phase) & 3)], 24, 0);
			}
			else
			{
				char	at = t->phase + now;
				tx += circle[at];
				at += 64;
				ty += circle[at];
				if ((unsigned)(tx + 8) >= 336 || (unsigned)(ty + 8) >= 256)
					continue;
				count++;
				bool	hit = armed && shot_down(tx, ty);
				if (hit)
					score += 50;
				else if (!dazed && WITHIN(tx - ship_x, 14) && WITHIN(ty - ship_y, 14))
				{
					hit = true;
					hurt();
				}
				if (hit)
				{
					t->kind |= GONE;
					burst(tx + look_x, ty + look_y);
					psg_play(3, boom_sound);
				}
				else
					crowd_add(tx - 8, ty - 8, art[DRONE + (turn & 3)], 16, 0);
			}
		}
	}

	for (char i = 0; i < BEACONS; i++)
	{
		Thing	*	t = beacons + i;
		int			tx = t->x - left, ty = t->y - top;
		if ((t->kind & GONE) || (unsigned)(tx + 16) >= 352 || (unsigned)(ty + 16) >= 272)
			continue;
		count++;
		if (WITHIN(tx - ship_x, 24) && WITHIN(ty - ship_y, 24))
			reach_beacon(t);
		else
			crowd_add(tx - 16, ty - 16, art[BEACON + (turn & 3)], 32, 0);
	}

	for (char i = 0; i < BURSTS; i++)
	{
		Burst	*	b = bursts + i;
		if (!b->age)
			continue;
		char	f = b->age >> 2, half = art_size[BURST + f] / 2;
		crowd_add(b->x - look_x - half, b->y - look_y - half, art[BURST + f], 2 * half, 0);
		if (++b->age == 16)
			b->age = 0;
	}
	if (count > most)
		most = count;
}

static void show_ship(void)
{
	int		sx = (x >> 3) - look_x - 12, sy = (y >> 3) - look_y - 12;
	sprite_image(0, blip, 8);
	sprite_move(0, RADAR_X + (x >> 9) - 3, RADAR_Y + (y >> 9) - 3);
	sprite_image(5, ships + 576ul * heading, 24);
	sprite_move(5, sx, sy);
	sprite_image(6, shadows + 576ul * heading, 24);
	sprite_move(6, sx + 14, sy + 18);
	if (dazed & 4)
		sprite_hide(5);
	else
		sprite_show(5);
}

#define PARTS		6
static char		next_part;

static void show_status(char part)      // a little each frame
{
	static unsigned	shown[PARTS];
	unsigned		now = part == 0 ? score : part == 1 ? seconds : part == 2 ? found :
		part == 3 ? shield : part == 4 ? gems : lost / 2;
	if (now == shown[part] && frames > 2 * PARTS)
		return;
	shown[part] = now;
	switch (part)
	{
	case 0: number(8, 1, now, 5); break;
	case 1: number(21, 1, now, 3); break;
	case 2: number(35, 1, now, 1); break;
	case 4: number(21, 2, now, 2); break;
	case 5:                             // the seconds that 25 gems will give back
		strip_words(27, 2, now ? "+" : "   ");
		if (now)
			number(28, 2, now, 2);
		break;
	case 3:
		for (char i = 0; i < SHIELD; i++)
			strip_put(8 + i, 2, i < shield ? '*' : '.');
	}
}

static void hide_all(void)
{
	for (char i = 0; i < STRIP_END; i++)
		sprite_hide(i);
	crowd_show(0);
}

static void start_game(void)
{
	bring_back();
	for (char i = 0; i < BEACONS; i++)
		for (char k = 0; k < 4; k++)
			beacon_under[i][k] = *radar_at((beacons[i].x >> 6) + (k & 1), (beacons[i].y >> 6) + (k >> 1));
	x = y = 8 * (PIXELS / 2);
	dx = dy = heading = found = gems = reload = 0;
	dazed = 120;                            // safe for two seconds
	lost = notice_left = 0;
	over = false;
	next_part = 0;
	score = frames = late = worst = most = 0;
	shield = SHIELD;
	seconds = 60;
	for (char i = 0; i < SHOTS; i++)
		shots[i].left = 0;
	for (char i = 0; i < BURSTS; i++)
		bursts[i].age = 0;
	look_x = PIXELS / 2 - 160;
	look_y = PIXELS / 2 - 120;
	ring_fill(look_x, look_y);
	tilemap_fill(0, FONT_SET << 8);
	far_fill(strip, 0, STRIP_SIZE);
	strip_words(2, 1, "SCORE");
	strip_words(16, 1, "TIME");
	strip_words(27, 1, "BEACONS  /8");
	strip_words(1, 2, "SHIELD");
	strip_words(16, 2, "GEMS   /25");
	for (char i = 0; i < 10; i++)
	{
		sprite_image(STRIP + i, strip + 1024 * i, 32);
		sprite_move(STRIP + i, 32 * i, 0);
		sprite_show(STRIP + i);
	}
	for (char i = 0; i < 4; i++)
	{
		sprite_image(1 + i, radar + 1024 * i, 32);
		sprite_move(1 + i, RADAR_X + 32 * (i & 1), RADAR_Y + 32 * (i >> 1));
		sprite_show(1 + i);
	}
	sprite_show(0);
	sprite_show(6);
	land_scroll(look_x, look_y);
}

static const K2Note	end_sound[] = {
	{4, 15, 8}, {5, 15, 10}, {6, 15, 14}, {6, 12, 16}, {6, 9, 18}, {6, 6, 18}, {6, 3, 20}, {0, 0, 0}
};
static const K2Note	fall_sound[] = {
	{440, 14, 5}, {392, 14, 5}, {349, 13, 5}, {294, 13, 6}, {247, 12, 7}, {196, 11, 8}, {147, 10, 10}, {110, 8, 20}, {0, 0, 0}
};

static void hide_all(void);
#include "award.h"
#include "alien.h"

#define SHAKING		100             // frames

static void the_end(bool won)
{
	int		still_x = look_x, still_y = look_y;
	over = true;                        // the ship touches nothing any more
	middle(5, "                           ");   // the demo's line
	middle(7, "           ");
	number(8, 1, score, 5);
	number(21, 1, seconds, 3);
	number(35, 1, found, 1);
	for (char i = 0; i < SHOTS; i++)
		shots[i].left = 0;
	if (won)
		sprite_show(5);
	else
	{
		sprite_hide(5);
		sprite_hide(6);
		psg_play(3, end_sound);
		psg_play(1, fall_sound);
	}

	for (unsigned i = 0; i < (won ? 150 : 260); i++)
	{
		if (!won && i < SHAKING)
		{
			// Less and less. The map has 24 pixels to spare on each side.
			char	most = (SHAKING - i) / 10 + 1;
			look_x = inside(still_x + (int)pick(2 * most + 1) - most, PIXELS - 320);
			look_y = inside(still_y + (int)pick(2 * most + 1) - most, PIXELS - 240);
			if (i < SHAKING - 30 && i % 6 == 0)     // the first right on the ship
				burst((x >> 3) + (i ? (int)pick(64) - 32 : 0), (y >> 3) + (i ? (int)pick(64) - 32 : 0));
		}
		else
		{
			look_x = still_x;
			look_y = still_y;
		}
		if (i == (won ? 0 : SHAKING - 30))
		{
			strip_middle(4, won ? "ALL BEACONS FOUND!" : shield ? "TIME IS UP" : "SHIP LOST");
			strip_middle(6, won ? "WELL DONE" : "BETTER LUCK NEXT TIME");
			if (!won)
				middle(18, "FIRE OR SPACE");
			for (char k = 0; k < 10; k++)
			{
				sprite_image(STRIP + 10 + k, strip + 1024 * (10 + k), 32);
				sprite_move(STRIP + 10 + k, 32 * k, 104);
				sprite_show(STRIP + 10 + k);
			}
		}
		char	joy = controls();
		if (i > SHAKING && (joy & K2_JOY_BUTTON0))
			break;
		show_things();
		update_sound();
		frames++;
		crowd_show(0);
		wait_frame();
		land_scroll(look_x, look_y);
	}
	if (won)
		award();
	else
		alien_wins();
}

// Returns false if it was stopped.
static bool play(void)
{
	char		second = 60;
	bool		stop = false, any = false;
	start_game();
	tilemap_show(1, land_cells, MAP_W, MAP_H);
	land_scroll(look_x, look_y);
	if (demo)
		middle(5, "DEMO - FIRE OR SPACE: TITLE");
	wait_frame();
	unsigned	last = frame_count();
	while (shield && seconds && found < BEACONS && !stop)
	{
		char	joy = controls();
		stop = key_down(K2_KEY_STOP);
		if (demo)
		{
			any = joy;
			joy = autopilot();
			if (any)
				break;
		}
		fly(joy);
		ring_follow(look_x, look_y);
		show_things();
		if (dazed)
			dazed--;
		if (notice_left && !--notice_left)
			middle(7, "           ");
		if (frames & 1)                 // a little in each frame, so that none is late
			radar_beacon((frames >> 1) & 7, frames & 16);
		else
		{
			show_status(next_part);
			if (++next_part == PARTS)
				next_part = 0;
		}
		update_sound();
		if (!--second)
		{
			second = 60;
			if (seconds)                // a drone may have taken the last ones
				seconds--;
		}
		frames++;

		crowd_show(0);                  // waits for a frame if this one is shown already
		wait_frame();
		land_scroll(look_x, look_y);
		show_ship();
		unsigned	now = frame_count(), gap = now - last - 1;
		last = now;
		late += gap;
		if (gap > worst)
			worst = gap;
	}
	radar_clear();
	printf("SCORE %u  BEACONS %u  FRAMES %u  LATE %u  WORST %u  THINGS %u  TIME LEFT %u  SHIELD %u\n",
		score, found, frames, late, worst, most, seconds, shield);
	if (stop || any)
		return false;

	the_end(shield && seconds);
	return true;
}

// ---- The title

static void new_world(void)
{
	tilemap_hide(1);
	bitmap_clear(K2_BLACK);
	tilemap_fill(0, FONT_SET << 8);
	middle(3, "I S L E S");
	middle(24, "MAKING A WORLD OF 218 SCREENS");
	unsigned	start = frame_count();
	make_world(draw_progress);
	put_things();
	printf("WORLD MADE IN %u FRAMES\n", frame_count() - start);
}

static void draw_title(void)
{
	tilemap_fill(0, FONT_SET << 8);
	middle(3, "I S L E S");
	middle(5, "FIND THE 8 BEACONS - DRONES STEAL TIME");
	middle(24, "FIRE OR SPACE: START");
	middle(26, "N: ANOTHER WORLD   STOP: LEAVE");
}

static void title(void)
{
	hide_all();
	tilemap_hide(1);
	draw_title();
	unsigned	idle = 0;
	demo = false;
	while (controls() & K2_JOY_BUTTON0)
	{
		wait_frame();
		update_sound();
	}
	while (true)
	{
		wait_frame();
		update_sound();
		if (controls() & K2_JOY_BUTTON0)
			return;
		if (key_down(K2_KEY_STOP))
			leave();
		if (key_down(K2_KEY_N))
		{
			seed = frame_count() | 1;
			new_world();
			draw_title();
			idle = 0;
		}
		if (++idle == 600)
		{
			demo = true;
			return;
		}
	}
}

int main(void)
{
	init_text();
	init_input();
	init_psg();
	init_bitmap();
	for (unsigned i = 0; i < 256; i++)      // near enough to a circle: two parabolas
	{
		int		a = i & 127;
		circle[i] = (a * (128 - a)) / 128 * (i < 128 ? 1 : -1);
	}

	world = (char *)sram_alloc((unsigned long)CELLS * CELLS);
	land_tiles = gfx_alloc(4ul * 64 * 16 * LEVELS);
	land_cells = gfx_alloc(2ul * MAP_W * MAP_H + 2);
	things = (Thing *)sram_alloc((unsigned long)THINGS * sizeof(Thing));
	bool	enough = world && things && land_tiles && land_cells && init_words();
	if (enough)
	{
		middle(3, "I S L E S");
		middle(24, "MAKING A WORLD OF 218 SCREENS");
	}
	if (!enough || !make_art() || !make_figures() || !make_saucer())
	{
		show_text();
		puts("NOT ENOUGH MEMORY");
		return 1;
	}
	land_cells += 2;                        // see tilemap_show
	make_land_tiles();
	crowd_use(STRIP_END, 128 - STRIP_END);
	start_music();
	new_world();
	do
	{
		title();
		while (key_down(K2_KEY_STOP))
			controls();
		play();
		while (key_down(K2_KEY_STOP))
			controls();
	}
	while (true);
}
