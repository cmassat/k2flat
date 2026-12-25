// The world: 512 x 512 cells of 8 x 8 pixels, one byte each, in one 256 KB block.
//
// Every corner of a cell has a level, from deep water to snow. A cell is the lowest
// level of its four corners, and which corners are higher: 16 * level + mask. There
// is one tile for each of those, so coasts and forest edges are drawn smoothly.

#define CELLS		512
#define PIXELS		(8 * CELLS)
#define LEVELS		7
#define GRID		129             // heights, 4 cells apart
#define LAND		92              // colours from here: 4 for each level. They replace
									// K2_RGB(2, 0, 4) to K2_RGB(2, 5, 1): do not use those

enum Level { DEEP, WATER, SAND, GRASS, FOREST, ROCK, SNOW };

static const char	level_colors[LEVELS][4][3] = {     // dark to light
	{{8, 30, 92}, {12, 40, 110}, {16, 48, 122}, {40, 82, 150}},
	{{18, 70, 142}, {24, 86, 160}, {32, 98, 172}, {150, 206, 226}},
	{{176, 146, 92}, {204, 176, 116}, {216, 190, 130}, {232, 212, 160}},
	{{52, 112, 44}, {70, 138, 54}, {82, 152, 62}, {120, 184, 84}},
	{{14, 56, 32}, {24, 78, 40}, {36, 98, 48}, {58, 126, 60}},
	{{66, 60, 64}, {92, 86, 88}, {114, 108, 108}, {150, 144, 142}},
	{{170, 184, 206}, {214, 224, 236}, {232, 238, 246}, {255, 255, 255}}
};

static const char	tree[] =        // shades 0 to 3
	"01221001"
	"12332100"
	"12321101"
	"11211012"
	"01100123"
	"10001232"
	"21001121"
	"32100110";

static char	*		world;          // CELLS * CELLS
static far_t		land_tiles;     // four sets, each with its own grain
static int			height[GRID * GRID];
static __near char	above[CELLS + 1];
static __near char	level_of[256];
static __near char	above4[GRID];   // the level of a whole step of them, or MIXED
#define MIXED		255
static unsigned		seed = 1;
static void			keep_playing(void);     // the music, during long work: call it every frame or so

static unsigned pick(unsigned below)    // up to 256, or a power of two
{
	seed ^= seed << 7;
	seed ^= seed >> 9;
	seed ^= seed << 8;
	return below > 256 ? seed & (below - 1) : (unsigned)(((seed & 0xff) * below) >> 8);
}

static void make_land_tiles(void)
{
	for (char l = 0; l < LEVELS; l++)
		for (char i = 0; i < 4; i++)
			set_palette(LAND + 4 * l + i, level_colors[l][i][0], level_colors[l][i][1], level_colors[l][i][2]);

	unsigned	keep = seed;
	unsigned char	*	at = K2_PTR(land_tiles);
	for (char set = 0; set < 4; set++)
		for (unsigned tile = 0; tile < 256; tile++)
		{
			char	low = tile >> 4, mask = tile & 15;
			if (low >= LEVELS)
				break;
			for (char y = 0; y < 8; y++)
			{
				int		fy = 2 * y + 1;
				int		left = (mask & 1 ? 16 - fy : 0) + (mask & 4 ? fy : 0);
				int		right = (mask & 2 ? 16 - fy : 0) + (mask & 8 ? fy : 0);
				int		middle = 15 * left + right - 8;     // how high it is here, 0 to 256
				for (char x = 0; x < 8; x++, middle += 2 * (right - left))
				{
					char	r = pick(256);
					int		v = middle + ((char)(seed >> 8) & 15);
					char	l = low, shade;
					if (v >= 128 && mask && low < LEVELS - 1)
						l++;
					switch (l)
					{
					case DEEP:
					case WATER:
						shade = 1 + (r > 170);
						if (!(y & 3) && ((x + 3 * set + 2 * y) & 7) < 3)
							shade = 2 + (l == DEEP && r > 200);
						break;
					case FOREST:
						shade = tree[8 * ((y + 2 * set) & 7) + ((x + 5 * set) & 7)] - '0';
						break;
					case ROCK:
						shade = ((x + y + 2 * set) & 7) < 3 ? 3 - (r > 120) : (r > 90);
						break;
					default:
						shade = r < 20 ? 0 : r < 130 ? 1 : r < 240 ? 2 : 3;
					}
					// Foam along the coast, and a shadow under every other edge.
					if (mask && l == low && v >= 84)
						shade = low == WATER ? 3 : low == DEEP ? 2 : 0;
					*at++ = LAND + 4 * l + shade;
				}
			}
		}
	for (char i = 0; i < 4; i++)
		tile_set(i, land_tiles + i * (64ul * 16 * LEVELS));
	seed = keep;
}

// Each round fills in the heights halfway between those of the round before.
static void make_heights(void)
{
	for (int y = 0; y < GRID; y += 16)
		for (int x = 0; x < GRID; x += 16)
			height[GRID * y + x] = !x || !y || x == GRID - 1 || y == GRID - 1 ? 300 : 900 + 56 * pick(256);

	for (int s = 8; s; s >>= 1)
	{
		unsigned	rough = s == 8 ? 6144 : s == 4 ? 3584 : s == 2 ? 1792 : 640;
		int			half = rough / 2;
		for (int y = 0; y < GRID; y += 2 * s)
		{
			keep_playing();
			for (int x = s; x < GRID; x += 2 * s)
			{
				int	*	h = height + GRID * y + x;
				h[0] = (h[-s] >> 1) + (h[s] >> 1) + (int)(rough / 256 * pick(256)) - half;
			}
		}
		for (int y = s; y < GRID; y += 2 * s)
		{
			keep_playing();
			for (int x = 0; x < GRID; x += s)
			{
				int	*	h = height + GRID * y + x;
				h[0] = (h[-GRID * s] >> 1) + (h[GRID * s] >> 1) + (int)(rough / 256 * pick(256)) - half;
			}
		}
	}
	for (int i = 0; i < GRID * GRID; i++)
	{
		if (!(i & 255))
			keep_playing();
		height[i] = height[i] < 0 ? 0 : height[i] > 16383 ? 16383 : height[i];
	}

	for (unsigned i = 0; i < 256; i++)
		level_of[i] = i < 64 ? DEEP : i < 104 ? WATER : i < 116 ? SAND : i < 158 ? GRASS :
			i < 196 ? FOREST : i < 226 ? ROCK : SNOW;
}

// Calls progress(y) after every row.
static void make_world(void (*progress)(int y))
{
	make_heights();
	char	*	out = world;
	for (int y = -1; y < CELLS; y++)
	{
		// The corners below this row of cells, 4 to a step of the grid.
		int			line = (y + 1) >> 2, part = (y + 1) & 3;
		const int *	h = height + GRID * line;
		int			next = part ? h[0] + (((h[GRID] - h[0]) >> 2) * part) : h[0];
		char		before = level_of[next >> 6];
		char		x4 = 0;
		unsigned	x = 0;
		if (y < 0)
			for (char i = 0; i < GRID; i++)
				above4[i] = MIXED;
		for (; x4 < GRID - 1; x4++)
		{
			int		v = next;
			char	level = before;
			h++;
			next = part ? h[0] + (((h[GRID] - h[0]) >> 2) * part) : h[0];
			if (level != level_of[next >> 6])
				level = MIXED;
			if (level != MIXED && above4[x4] == level)      // most of the world
			{
				((unsigned *)out)[0] = ((unsigned *)out)[1] = level * 0x1010u;
				out += 4;
				x += 4;
				continue;
			}
			above4[x4] = level;
			int		step = (next - v) >> 2;
			for (char i = 0; i < 4; i++)
			{
				v += step;
				char	now = level_of[(i == 3 ? next : v) >> 6];
				if (y >= 0)
				{
					char	a = above[x], b = above[x + 1];
					if (a == b && a == before && a == now)
						*out++ = a << 4;
					else
					{
						char	low = a < b ? a : b;
						if (before < low)
							low = before;
						if (now < low)
							low = now;
						*out++ = (low << 4) | (a > low) | (b > low) << 1 | (before > low) << 2 | (now > low) << 3;
					}
				}
				above[x++] = before;
				before = now;
			}
		}
		above[x] = before;
		if (y >= 0)
			progress(y);
		keep_playing();
	}
}

// ---- The part of the world around the screen, in a tile map.
//
// The map is a ring in both directions: world cell (x, y) is at (x % RING_W, y %
// RING_H), and once more a ring further right and down, so that the screen never
// meets an edge. Moving by a cell takes one new column or row.

#define RING_W		48
#define RING_H		40
#define MAP_W		(2 * RING_W)
#define MAP_H		(2 * RING_H)

static far_t		land_cells;
static int			ring_x, ring_y;     // the world cell of the ring's first column and row

static unsigned char * ring_at(int x, int y)
{
	return K2_PTR(land_cells) + 2 * (MAP_W * (unsigned)(y % RING_H) + (unsigned)(x % RING_W));
}

static void ring_column(int x)
{
	const char		*	from = world + ((unsigned long)ring_y * CELLS + x);
	unsigned		*	to = (unsigned *)ring_at(x, ring_y);
	char				row = ring_y % RING_H, grain = (x ^ (x >> 2)) & 3;
	for (char i = 0; i < RING_H; i++)
	{
		unsigned	cell = *from | (unsigned)(grain ^ (row & 3)) << 8;
		from += CELLS;
		to[0] = cell;
		to[RING_W] = cell;
		to[MAP_W * RING_H] = cell;
		to[MAP_W * RING_H + RING_W] = cell;
		to += MAP_W;
		if (++row == RING_H)
		{
			row = 0;
			to -= MAP_W * RING_H;
		}
	}
}

static void ring_row(int y)
{
	static char			cells[2 * RING_W];
	const char		*	from = world + ((unsigned long)y * CELLS + ring_x);
	char				at = 2 * (ring_x % RING_W), row = (y % RING_H) & 3;
	for (char i = 0; i < RING_W; i++)
	{
		char	x = (char)ring_x + i;
		cells[at] = *from++;
		cells[at + 1] = ((x ^ (x >> 2)) & 3) ^ row;
		at += 2;
		if (at == 2 * RING_W)
			at = 0;
	}
	far_t	to = (far_t)ring_at(0, y);
	far_copy(to, (far_t)cells, 2 * RING_W);
	far_copy(to + 2 * RING_W, (far_t)cells, 2 * RING_W);
	far_copy(to + 2ul * MAP_W * RING_H, (far_t)cells, 2 * RING_W);
	far_copy(to + 2ul * MAP_W * RING_H + 2 * RING_W, (far_t)cells, 2 * RING_W);
}

static int inside(int v, int max)
{
	return v < 0 ? 0 : v > max ? max : v;
}

// One column or one row a frame, whichever is further behind. There are 3 columns and 4
// rows to spare on each side of the screen, and it needs at most one of each in 2 frames.
static void ring_follow(int x, int y)
{
	int		to_x = inside((x >> 3) - 3, CELLS - RING_W), to_y = inside((y >> 3) - 4, CELLS - RING_H);
	int		by_x = to_x - ring_x, by_y = to_y - ring_y;
	if (by_x && abs(by_x) >= abs(by_y))
	{
		if (by_x > 0)
			ring_column(ring_x++ + RING_W);
		else
			ring_column(--ring_x);
	}
	else if (by_y > 0)
		ring_row(ring_y++ + RING_H);
	else if (by_y < 0)
		ring_row(--ring_y);
}

static void ring_fill(int x, int y)
{
	ring_x = inside((x >> 3) - 3, CELLS - RING_W);
	ring_y = inside((y >> 3) - 4, CELLS - RING_H);
	for (char i = 0; i < RING_H; i++)
		ring_row(ring_y + i);
}

static void land_scroll(int x, int y)
{
	tilemap_scroll(1, x % (8 * RING_W), y % (8 * RING_H));
}
