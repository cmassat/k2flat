// What the show is made of: pictures, drawn by the program, and the text on the bitmap.
#include "../world/font.h"

static const signed char	sine[64] = {     // 64 steps to a circle, times 64
	0, 6, 12, 19, 24, 30, 36, 41, 45, 49, 53, 56, 59, 61, 63, 64,
	64, 64, 63, 61, 59, 56, 53, 49, 45, 41, 36, 30, 24, 19, 12, 6,
	0, -6, -12, -19, -24, -30, -36, -41, -45, -49, -53, -56, -59, -61, -63, -64,
	-64, -64, -63, -61, -59, -56, -53, -49, -45, -41, -36, -30, -24, -19, -12, -6
};
static const char	arcsine[33] = {     // of n / 32, 256 to a circle
	0, 1, 3, 4, 5, 6, 8, 9, 10, 12, 13, 14, 16, 17, 18, 20,
	21, 23, 24, 26, 28, 29, 31, 33, 35, 37, 39, 41, 43, 46, 50, 54,
	64
};
#define SINE(a)		sine[(a) & 63]
#define COSINE(a)	sine[((a) + 16) & 63]

static unsigned	seed = 2027;

static unsigned pick(unsigned below)
{
	seed ^= seed << 7;
	seed ^= seed >> 9;
	seed ^= seed << 8;
	return seed % below;
}

// Colours. 16 to 79 are the show's own, and change while it runs; confetti and sparks
// are K2_RGB() with red 2 or more, which stay.
enum { BALL = 16, LIT = 32, UNLIT, PANEL, NUMBER, WORDS, STEEL, STEEL_DARK, BEACON,
	STARS = 40, WINDOWS = 44, WALL = 52, WALL_EDGE, FAR_WALL, FAR_EDGE, FAR_WINDOW, FLAKE = 57 };

// ---- Pictures

#define VIEWS		8               // of the ball; after them its pattern repeats
#define DIGIT_ROWS	320             // the ten digits below each other, 32 rows each

static far_t	ball_views, digits, pole, flakes, sparks, tiles, near_city, far_city;

static bool get_memory(void)
{
	ball_views = gfx_alloc(4096ul * VIEWS);
	digits = gfx_alloc(32ul * (DIGIT_ROWS + 32));
	pole = gfx_alloc(2 * 1024);
	flakes = gfx_alloc(4 * 64);
	sparks = gfx_alloc(8 * 64);
	tiles = gfx_alloc(16 * 64);
	near_city = gfx_alloc(2ul * 104 * 30 + 2);
	far_city = gfx_alloc(2ul * 104 * 30 + 2);
	return ball_views && digits && pole && flakes && sparks && tiles && near_city && far_city;
}

// A ball of mirrors, 64 x 64 in four sprites. Two mirrors go by in the 8 views.
static void make_ball(void)
{
	static char	across[64];             // the longitude at each column of this row
	for (char y = 0; y < 64; y++)
	{
		int		v = 2 * y - 63, w = 0;
		while (w * w + v * v < 63 * 63)
			w++;
		char	down = v < 0 ? 64 - arcsine[-v / 2] : 64 + arcsine[v / 2];
		for (char x = 0; x < 64; x++)
		{
			int		u = 2 * x - 63, a = u < 0 ? -u : u;
			across[x] = a >= w ? 255 : u < 0 ? 64 - arcsine[32 * a / w] : 64 + arcsine[32 * a / w];
		}
		for (char n = 0; n < VIEWS; n++)
			for (char x = 0; x < 64; x++)
			{
				char	c = 0;
				if (across[x] != 255)
				{
					char	at = across[x] + 4 * n, mirror = (at >> 4) & 1, band = down >> 4;
					int		u = (int)x - 22, r = (int)y - 20;
					int		light = 7 - (u * u + r * r) / 230 - ((mirror * 5 + band * 3) & 3);
					if ((at & 15) < 2 || (down & 15) < 2)
						light -= 3;             // the gaps
					c = BALL + 8 * ((mirror + band) & 1) + (light < 0 ? 0 : light);
				}
				far_t	part = ball_views + 4096ul * n + 1024 * (2 * (y >> 5) + (x >> 5));
				far_poke(part + 32 * (y & 31) + (x & 31), c);
			}
	}
}

// Lamps, 8 x 8 for each digit. The sign turns by showing the strip from another row.
static void make_digits(void)
{
	unsigned char *	at = K2_PTR(digits);
	for (unsigned y = 0; y < DIGIT_ROWS + 32; y++)
	{
		char	row = font['0' - 32 + (y / 32) % 10][(y / 4) & 7];
		for (char x = 0; x < 32; x++)
		{
			char	a = x & 3, b = y & 3;
			*at++ = a == 3 || b == 3 ? PANEL : row & (0x80 >> (x >> 2)) ? LIT : UNLIT;
		}
	}
}

static void make_small(void)
{
	unsigned char *	at = K2_PTR(pole);
	for (char y = 0; y < 64; y++)           // two pieces: the lattice, and the top
		for (char x = 0; x < 32; x++)
		{
			char	c = 0, r = y & 15;
			if (y < 32 || y >= 56)
				c = x == 12 || x == 13 ? STEEL : x == 18 || x == 19 ? STEEL_DARK :
					x > 13 && x < 18 && (x - 14 == (r >> 2) || 17 - x == (r >> 2)) ? STEEL_DARK : 0;
			else
			{
				int		u = 2 * x - 31, v = 2 * (y - 32) - 24, a = u < 0 ? -u : u, b = v < 0 ? -v : v;
				if (a * b < 24 && a + b < 24)   // a star
					c = BEACON;
			}
			*at++ = c;
		}
	at = K2_PTR(flakes);
	for (char n = 0; n < 4; n++)
		for (char i = 0; i < 64; i++)
		{
			char	x = i & 7, y = i >> 3;
			bool	on = n == 0 ? x < 2 && y < 2 : n == 1 ? x < 3 && y < 3 && (x & y & 1 || x == 1 || y == 1) :
				n == 2 ? x < 5 && y < 5 && (x == 2 || y == 2 || x == y || x + y == 4) :
				(x == 3 && y < 7) || (y == 3 && x < 7);         // a glint on the ball
			*at++ = on ? n == 0 ? K2_GRAY(15) : n == 3 ? K2_RGB(5, 5, 5) : K2_GRAY(21) : 0;
		}
	static const char	colors[8] = {
		K2_RGB(5, 0, 1), K2_RGB(5, 4, 0), K2_RGB(2, 5, 1), K2_RGB(2, 4, 5),
		K2_RGB(5, 1, 5), K2_RGB(5, 5, 5), K2_RGB(5, 2, 0), K2_RGB(3, 2, 5)
	};
	at = K2_PTR(sparks);
	for (char n = 0; n < 8; n++)
		for (char i = 0; i < 64; i++)
			*at++ = (i & 7) < 3 && i < 24 && i != 0 && i != 2 && i != 16 && i != 18 ? colors[n] : 0;
}

// ---- Two cities, on the two tile maps. Both repeat every 64 cells.

enum { NOTHING, ROOF, FRONT, BACK_ROOF = FRONT + 6, BACK, MAST = BACK + 4, KINDS };

static void make_cities(void)
{
	unsigned char *	at = K2_PTR(tiles);
	for (char n = 0; n < KINDS; n++)
		for (char i = 0; i < 64; i++)
		{
			char	x = i & 7, y = i >> 3, c = 0;
			if (n == ROOF)
				c = y < 2 ? WALL_EDGE : WALL;
			else if (n >= FRONT && n < BACK_ROOF)   // two windows; which are lit depends on n
			{
				bool	window = (x & 3) > 0 && (x & 3) < 3 && y > 1 && y < 6;
				c = window ? WINDOWS + (n - FRONT + (x > 3 ? 3 : 0)) % 8 : WALL;
			}
			else if (n == BACK_ROOF)
				c = y ? FAR_WALL : FAR_EDGE;
			else if (n >= BACK && n < MAST)
				c = (x & 3) == 1 && (y & 3) == 1 && ((x + y + 3 * n) % 5) < 2 ? FAR_WINDOW : FAR_WALL;
			else if (n == MAST)
				c = x == 3 ? FAR_EDGE : 0;
			*at++ = c;
		}
	tile_set(0, tiles);
	far_fill(near_city, 0, 2);
	far_fill(far_city, 0, 2);
	tilemap_show(0, near_city + 2, 104, 30);
	tilemap_show(1, far_city + 2, 104, 30);
	tilemap_fill(0, NOTHING);
	tilemap_fill(1, NOTHING);
	for (char map = 0; map < 2; map++)
		for (char x = 0; x < 64;)
		{
			char	wide = map ? 3 + pick(4) : 4 + pick(5), high = map ? 7 + pick(7) : 3 + pick(4);
			if (x + wide > 61)
				wide = 64 - x;
			for (char i = 0; i < wide; i++, x++)
				for (char y = 30 - high - (map && i == 1 ? 2 : 0); y < 30; y++)
				{
					char	cell = y < 30 - high ? MAST : y == 30 - high ? (map ? BACK_ROOF : ROOF) :
						map ? BACK + pick(4) : FRONT + pick(6);
					if (!map && i == wide - 1 && wide > 1)
						cell = NOTHING;             // an alley
					tilemap_put(map, x, y, cell);
					if (x < 40)
						tilemap_put(map, x + 64, y, cell);
				}
		}
}

// ---- Text on the bitmap

static void letter(int x, int y, char c, char color)    // 8 x 8, over what was there
{
	unsigned char *	at = K2_PTR(K2_BITMAP + 320ul * y + x);
	const char *	row = font[(c & 127) - 32];
	for (char j = 0; j < 8; j++, at += 312)
		for (char bits = row[j], i = 0; i < 8; i++, bits <<= 1)
			*at++ = bits & 0x80 ? color : 0;
}

static void big_letter(int x, int y, char c, char size, char color)
{
	for (char j = 0; j < 8; j++)
	{
		char	bits = font[c - 32][j];
		for (char i = 0; i < 8;)
		{
			char	n = 0;
			while (i + n < 8 && bits & (0x80 >> (i + n)))
				n++;
			if (n)
				bitmap_box(x + size * i, y + size * j, size * n, size, color);
			i += n + 1;
		}
	}
}

// Only the squares that differ, so that a digit changes in one frame
static void big_change(int x, int y, char from, char to, char size, char color)
{
	for (char j = 0; j < 8; j++)
	{
		char	a = font[from - 32][j], b = font[to - 32][j], d = a ^ b;
		for (char i = 0; d; i++, d <<= 1)
			if (d & 0x80)
				bitmap_box(x + size * i, y + size * j, size, size, b & (0x80 >> i) ? color : 0);
	}
}
