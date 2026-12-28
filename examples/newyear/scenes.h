// Four scenes before the countdown. Each makes its own pictures, and leaves nothing on.
//   Text effects    letters that fly, colour bars, a scroller and its reflection
//   Multiplexing    192 sprites from 128, in a swarm that changes its figure
//   Boing           the Amiga's ball of 1984, turned the same way: only by its colours
//   3D              filled solids on two bitmaps in turn, and balls from the crowd

typedef enum { NEXT, STOP } Ending;

static const signed char	wave_far[256] = {    // 256 steps to a circle, times 127
	0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46,
	49, 51, 54, 57, 60, 63, 65, 68, 71, 73, 76, 78, 81, 83, 85, 88,
	90, 92, 94, 96, 98, 100, 102, 104, 106, 107, 109, 111, 112, 113, 115, 116,
	117, 118, 120, 121, 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127,
	127, 127, 127, 127, 126, 126, 126, 125, 125, 124, 123, 122, 122, 121, 120, 118,
	117, 116, 115, 113, 112, 111, 109, 107, 106, 104, 102, 100, 98, 96, 94, 92,
	90, 88, 85, 83, 81, 78, 76, 73, 71, 68, 65, 63, 60, 57, 54, 51,
	49, 46, 43, 40, 37, 34, 31, 28, 25, 22, 19, 16, 12, 9, 6, 3,
	0, -3, -6, -9, -12, -16, -19, -22, -25, -28, -31, -34, -37, -40, -43, -46,
	-49, -51, -54, -57, -60, -63, -65, -68, -71, -73, -76, -78, -81, -83, -85, -88,
	-90, -92, -94, -96, -98, -100, -102, -104, -106, -107, -109, -111, -112, -113, -115, -116,
	-117, -118, -120, -121, -122, -122, -123, -124, -125, -125, -126, -126, -126, -127, -127, -127,
	-127, -127, -127, -127, -126, -126, -126, -125, -125, -124, -123, -122, -122, -121, -120, -118,
	-117, -116, -115, -113, -112, -111, -109, -107, -106, -104, -102, -100, -98, -96, -94, -92,
	-90, -88, -85, -83, -81, -78, -76, -73, -71, -68, -65, -63, -60, -57, -54, -51,
	-49, -46, -43, -40, -37, -34, -31, -28, -25, -22, -19, -16, -12, -9, -6, -3
};
static __near signed char	wave[256];  // a copy: near is faster
#define WAVE(a)		wave[(char)(a)]
#define WAVE_COS(a)	wave[(char)((a) + 64)]

#define SCENES		4
#define BIG_LETTERS	64              // colours: 24 of them, one for each row of a letter
#define MID_LETTERS	88              // 8, and 8 darker ones for the reflection
#define BALLS		104             // 4 kinds of 6 shades
#define SOLID		128             // 3 kinds of 16 shades
#define BOING		176             // 16, a red and a white square
#define SHADOW		192

static far_t	big_art, mid_art, dark_art, ball_art, second_page, boing_art, shadow_art;

static bool scene_memory(void)
{
	for (unsigned i = 0; i < 256; i++)
		wave[i] = wave_far[i];
	big_art = gfx_alloc(64 * 576ul);
	mid_art = gfx_alloc(96 * 256ul);
	dark_art = gfx_alloc(96 * 256ul);
	ball_art = gfx_alloc(3 * 4 * 256ul);
	second_page = gfx_alloc(K2_BITMAP_BYTES);
	boing_art = gfx_alloc(128 * 128ul);
	shadow_art = gfx_alloc(128 * 128ul);
	return big_art && mid_art && dark_art && ball_art && second_page && boing_art && shadow_art;
}

static const char	low_font[32][8] = {      // characters 96 to 127 of src/font8x8.fnt
	{0x30, 0x30, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x78, 0x0c, 0x7c, 0xcc, 0x76, 0x00},
	{0xe0, 0x60, 0x60, 0x7c, 0x66, 0x66, 0xdc, 0x00},
	{0x00, 0x00, 0x78, 0xcc, 0xc0, 0xcc, 0x78, 0x00},
	{0x1c, 0x0c, 0x0c, 0x7c, 0xcc, 0xcc, 0x76, 0x00},
	{0x00, 0x00, 0x78, 0xcc, 0xfc, 0xc0, 0x78, 0x00},
	{0x38, 0x6c, 0x60, 0xf0, 0x60, 0x60, 0xf0, 0x00},
	{0x00, 0x00, 0x76, 0xcc, 0xcc, 0x7c, 0x0c, 0xf8},
	{0xe0, 0x60, 0x6c, 0x76, 0x66, 0x66, 0xe6, 0x00},
	{0x30, 0x00, 0x70, 0x30, 0x30, 0x30, 0x78, 0x00},
	{0x0c, 0x00, 0x0c, 0x0c, 0x0c, 0xcc, 0xcc, 0x78},
	{0xe0, 0x60, 0x66, 0x6c, 0x78, 0x6c, 0xe6, 0x00},
	{0x70, 0x30, 0x30, 0x30, 0x30, 0x30, 0x78, 0x00},
	{0x00, 0x00, 0xcc, 0xfe, 0xfe, 0xd6, 0xc6, 0x00},
	{0x00, 0x00, 0xf8, 0xcc, 0xcc, 0xcc, 0xcc, 0x00},
	{0x00, 0x00, 0x78, 0xcc, 0xcc, 0xcc, 0x78, 0x00},
	{0x00, 0x00, 0xdc, 0x66, 0x66, 0x7c, 0x60, 0xf0},
	{0x00, 0x00, 0x76, 0xcc, 0xcc, 0x7c, 0x0c, 0x1e},
	{0x00, 0x00, 0xdc, 0x76, 0x66, 0x60, 0xf0, 0x00},
	{0x00, 0x00, 0x7c, 0xc0, 0x78, 0x0c, 0xf8, 0x00},
	{0x10, 0x30, 0x7c, 0x30, 0x30, 0x34, 0x18, 0x00},
	{0x00, 0x00, 0xcc, 0xcc, 0xcc, 0xcc, 0x76, 0x00},
	{0x00, 0x00, 0xcc, 0xcc, 0xcc, 0x78, 0x30, 0x00},
	{0x00, 0x00, 0xc6, 0xd6, 0xfe, 0xfe, 0x6c, 0x00},
	{0x00, 0x00, 0xc6, 0x6c, 0x38, 0x6c, 0xc6, 0x00},
	{0x00, 0x00, 0xcc, 0xcc, 0xcc, 0x7c, 0x0c, 0xf8},
	{0x00, 0x00, 0xfc, 0x98, 0x30, 0x64, 0xfc, 0x00},
	{0x1c, 0x30, 0x30, 0xe0, 0x30, 0x30, 0x1c, 0x00},
	{0x18, 0x18, 0x18, 0x00, 0x18, 0x18, 0x18, 0x00},
	{0xe0, 0x30, 0x30, 0x1c, 0x30, 0x30, 0xe0, 0x00},
	{0x76, 0xdc, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
};

static void make_letters(void)          // 24 x 24, and two kinds of 16 x 16
{
	unsigned char *	big = K2_PTR(big_art), * mid = K2_PTR(mid_art), * dark = K2_PTR(dark_art);
	for (char c = 0; c < 96; c++)
	{
		const char *	rows = c < 64 ? font[c] : low_font[c - 64];
		for (char y = 0; c < 64 && y < 24; y++)
		{
			char	bits = rows[y / 3];
			for (char x = 0; x < 8; x++, bits <<= 1)
			{
				char	color = bits & 0x80 ? BIG_LETTERS + y : 0;
				*big++ = color;
				*big++ = color;
				*big++ = color;
			}
		}
		for (char y = 0; y < 16; y++)
		{
			char	bits = rows[y >> 1];
			for (char x = 0; x < 8; x++, bits <<= 1)
			{
				char	color = bits & 0x80 ? MID_LETTERS + (y >> 1) : 0;
				*mid++ = color;
				*mid++ = color;
				*dark++ = color ? color + 8 : 0;
				*dark++ = color ? color + 8 : 0;
			}
		}
	}
}

static void make_balls(void)            // of 16, 12 and 8 pixels, each in 16 x 16
{
	static const char	across[3] = {16, 12, 8};
	unsigned char *		at = K2_PTR(ball_art);
	for (char size = 0; size < 3; size++)
		for (char kind = 0; kind < 4; kind++)
			for (char y = 0; y < 16; y++)
				for (char x = 0; x < 16; x++)
				{
					int		n = across[size], u = (2 * x - 15) * 16 / n, v = (2 * y - 15) * 16 / n;
					int		light = (u + 6) * (u + 6) + (v + 6) * (v + 6);
					char	s = light < 12 ? 5 : light < 60 ? 4 : light < 140 ? 3 : light < 260 ? 2 : light < 380 ? 1 : 0;
					*at++ = u * u + v * v < 250 ? BALLS + 6 * kind + s : 0;
				}
}
#define BALL_ART(size, kind)	(ball_art + 1024 * (size) + 256 * (kind))

static void color_balls(void)
{
	static const char	tint[4][3] = {{255, 90, 70}, {255, 210, 60}, {90, 230, 120}, {120, 150, 255}};
	for (char k = 0; k < 4; k++)
		for (char s = 0; s < 6; s++)
			set_palette(BALLS + 6 * k + s, tint[k][0] / 8 * (s + 3), tint[k][1] / 8 * (s + 3), tint[k][2] / 8 * (s + 3));
}

static void words(int y, const char * text, char color)     // in the middle, on both pages
{
	int		x = 160 - 4 * (int)strlen(text);
	for (; *text; text++, x += 8)
		letter(x, y, *text, color);
}

// ---- What all of them do each frame

static unsigned	scene_pictures[SCENES], scene_ticks[SCENES];
static unsigned	scene_last, scene_time;     // scene_time: frames since the scene began
static char		scene_now, scene_frames;    // scene_frames: since the last picture
static far_t	scene_page;                 // to show with the next picture, or 0

static void scene_start(char n)
{
	scene_now = n;
	scene_time = 0;
	scene_page = 0;
	lines_show(0);
	wait_frame();
	init_bitmap();
	crowd_use(0, 128);
	scene_last = frame_count();
}

static bool scene_show(const K2Line * lines, Ending * end)     // false: the scene is over
{
	crowd_show(lines);
	wait_frame();
	if (scene_page)
	{
		K2_REG(0xf01101ul) = (char)scene_page;
		K2_REG(0xf01102ul) = (char)(scene_page >> 8);
		K2_REG(0xf01103ul) = (char)(scene_page >> 16);
	}
	unsigned	now = frame_count();
	scene_frames = now - scene_last;
	scene_last = now;
	scene_time += scene_frames;
	scene_pictures[scene_now]++;
	scene_ticks[scene_now] += scene_frames;
	groove(scene_frames);
	input_update();
	if (key_down(K2_KEY_STOP))
	{
		*end = STOP;
		return false;
	}
	return key_get() != ' ';
}

// ---- 1: text effects

#define BARS		60              // rows of 4 lines
static K2Line	bars[BARS + 1];
static char		bar_shade[4][16][3];    // black, then three bars

static void bars_start(void)
{
	static const char	tint[3][3] = {{255, 60, 90}, {60, 200, 120}, {90, 90, 255}};     // red, green, blue
	for (char k = 0; k < 3; k++)
		for (char i = 0; i < 16; i++)
		{
			char	light = i < 8 ? i : 15 - i;
			for (char c = 0; c < 3; c++)
				bar_shade[k + 1][i][c] = tint[k][2 - c] / 10 * light;
		}
	for (char i = 0; i < BARS; i++)
		line_write(bars + i, 4 * i, 0xf0100dul, bar_shade[0][0], 3);
	line_end(bars + BARS);
}

static void bars_move(unsigned t)       // only where the colours come from changes
{
	static char		was[3];
	static const char	order[3] = {0, 1, 2};
	for (char k = 0; k < 3; k++)
		for (char i = 0; i < 16; i++)
			bars[was[k] + i].data = bar_shade[0][0];
	for (char k = 0; k < 3; k++)
	{
		was[k] = 22 + (WAVE(t + (t >> 2) * k + 85 * k) >> 3) + (WAVE(2 * t + 40 * k) >> 5);
		for (char i = 0; i < 16; i++)
			bars[was[k] + i].data = bar_shade[order[k] + 1][i];
	}
}

static const char * const	titles[][2] = {
	{"K2FLAT", "PRESENTS"}, {"HAPPY", "NEW YEAR"}, {"THANKS TO", "NORMANY"}, {"FOR THE", "IDEA"}
};
#define TITLES		(sizeof(titles) / sizeof(titles[0]))
#define TITLE_TIME	220

static void title_move(char n, int age)
{
	char	order = 0;
	for (char row = 0; row < 2; row++)
	{
		const char *	text = titles[n][row];
		int				x = 160 - 12 * (int)strlen(text), y = 44 + 40 * row;
		for (; *text; text++, x += 24)
		{
			if (*text == ' ')
				continue;
			int		in = 44 + 3 * order - age, out = age - (TITLE_TIME - 60) - 2 * order;
			int		px = x, py = y + (WAVE(4 * age + 6 * x / 8) >> 4);
			if (in > 44)
				in = 44;
			if (in > 0)
			{
				int		far = in * in >> 3;         // 0 to 242
				if (n == 0)
					py -= far;                      // from the top
				else if (n == 1)
					px += order & 1 ? far + far / 2 : -far - far / 2;   // from both sides
				else                                // on a spiral
				{
					px += WAVE(6 * in) * far >> 7;
					py += WAVE_COS(6 * in) * far >> 7;
				}
			}
			if (out > 0)                            // up a little, then down
				py += ((out > 40 ? 40 : out) * (out - 12) >> 3) * 13 >> 3;
			crowd_add(px, py, big_art + 576 * (unsigned)(*text - 32), 24, 0);
			order++;
		}
	}
}

// The people to thank: pages of up to five names. They fly in from both sides.
typedef struct
{
	const char *	head[2];
	const char *	names[5];
} Credits;

static const Credits	credits[] = {
	{{"ELDERS", 0}, {"agurtovoy", "Stefany", "gadget", "xDraconian", "econtrerasd"}},
	{{"ELDERS", 0}, {"sduensin", "Micah", "JFed", "EMwhite", "R Taylor"}},
	{{"ELDERS", 0}, {"Mu0n", "wf2", "Matthias (cibee)", "sprysloth", 0}},
	{{"HONORABLE", "MENTIONS"}, {"Minstrel Dragon", "jbaker8935", "Standard-Anybody", "Tony 3068", 0}}
};
#define CREDITS		(sizeof(credits) / sizeof(credits[0]))
#define CREDIT_TIME	270

static void credit_move(char n, int age)
{
	const Credits *	c = credits + n;
	int				y = 12;
	int				up = age < 32 ? (32 - age) * 2 : age > CREDIT_TIME - 32 ? (age - CREDIT_TIME + 32) * 2 : 0;
	for (char i = 0; i < 2 && c->head[i]; i++, y += 24)
	{
		const char *	text = c->head[i];
		for (int x = 160 - 12 * (int)strlen(text); *text; text++, x += 24)
			crowd_add(x, y - up, big_art + 576 * (unsigned)(*text - 32), 24, 0);
	}
	y += 6;
	for (char row = 0; row < 5 && c->names[row]; row++, y += 19)
	{
		const char *	text = c->names[row];
		int				in = 40 + 6 * row - age, out = age - (CREDIT_TIME - 64) - 6 * row, side = 0;
		if (in > 40 || out > 40)
			continue;                       // not here yet, or gone
		if (in > 0)
			side = in * in >> 2;
		else if (out > 0)
			side = -(out * out >> 2);
		if (row & 1)
			side = -side;
		for (int x = 160 - 8 * (int)strlen(text) + side; *text; text++, x += 16)
			if (*text != ' ')
				crowd_add(x, y + (WAVE(3 * age + x) >> 6), mid_art + 256 * (unsigned)(*text - 32), 16, 0);
	}
}

static const char	message[] =
	"                      WELCOME TO THE K2FLAT NEW YEAR DEMO!   ALL OF IT IS PLAIN C ON A "
	"WILDBITS K2 ...   BIG THANKS TO NORMANY FOR THE IDEA!   PRESS SPACE FOR THE NEXT SCENE ...   "
	"HAPPY 2027 TO EVERYONE WHO KEEPS THESE MACHINES ALIVE!                      ";

static void scroller(unsigned t)
{
	unsigned		from = t << 1;
	int				x = -(int)(from & 15);
	const char *	text = message + (from >> 4) % (sizeof(message) - 23);
	for (char i = 0; i < 21; i++, x += 16, text++)
	{
		if (*text == ' ')
			continue;
		int			y = 160 + (WAVE(3 * t + x) >> 4) + (WAVE(2 * x - t) >> 5);
		unsigned	at = 256 * (unsigned)(*text - 32);
		crowd_add(x, y, mid_art + at, 16, 0);
		crowd_add(x + (WAVE(8 * t + y * 4) >> 6), 364 - y, dark_art + at, 16, K2_FLIP_DOWN);
	}
}

static void text_colors(unsigned t)     // a third of the rainbow each frame
{
	for (char i = t % 3; i < 24; i += 3)
	{
		char	a = 5 * i - 3 * t;
		set_palette(BIG_LETTERS + i, 170 + (WAVE(a) * 5 >> 3), 170 + (WAVE(a + 85) * 5 >> 3), 170 + (WAVE(a + 170) * 5 >> 3));
	}
}

static Ending text_scene(void)
{
	Ending	end = NEXT;
	scene_start(0);
	for (char i = 0; i < 90; i++)
		bitmap_pixel(pick(320), pick(188), K2_GRAY(6 + pick(16)));
	for (char i = 0; i < 8; i++)
	{
		set_palette(MID_LETTERS + i, 255, 250 - 18 * i, 120 - 15 * i);
		set_palette(MID_LETTERS + 8 + i, 20 + 5 * i, 40 + 6 * i, 110 + 12 * i);
	}
	bitmap_box(0, 188, 320, 1, K2_GRAY(9));
	bitmap_box(0, 189, 320, 51, K2_RGB(0, 0, 1));
	bars_start();
	for (char i = 0; i < 3; i++)
		text_colors(i);
	while (scene_time < TITLES * TITLE_TIME + CREDITS * CREDIT_TIME)
	{
		bars_move(scene_time);
		text_colors(scene_time);
		if (scene_time < TITLES * TITLE_TIME)
			title_move(scene_time / TITLE_TIME, scene_time % TITLE_TIME);
		else
		{
			unsigned	t = scene_time - TITLES * TITLE_TIME;
			credit_move(t / CREDIT_TIME, t % CREDIT_TIME);
		}
		scroller(scene_time);
		if (!scene_show(bars, &end))
			break;
	}
	return end;
}

// ---- 2: the multiplexer. Every ball runs after its place in the figure.

#define SWARM		CROWD_MAX
extern __near int		swarm_x[SWARM], swarm_y[SWARM];     // times 8, in fill.s
extern __near int		path_x[256], path_y[256];
extern __near unsigned	swarm_at[4], swarm_step[4], swarm_end;
void swarm_run(void);
static __near far_t	swarm_art[4];

typedef struct
{
	char	x1, x2, y1, y2;             // steps from ball to ball
	signed char	fx1, fx2, fy1, fy2;     // and from frame to frame
} Figure;

static const Figure	figures[] = {
	{4, 4, 4, 4, 1, 1, 1, 1},           // a big ring
	{4, 12, 8, 4, 1, 2, 1, 1},
	{8, 3, 4, 9, 2, -1, 1, 2},
	{3, 5, 7, 2, 1, 1, -1, 2},
	{4, 20, 4, 20, 1, -1, 1, -1}        // a flower
};
#define FIGURES		(sizeof(figures) / sizeof(figures[0]))
#define FIGURE_TIME	180

static void swarm_count(char n)
{
	static const char	digit[] = "0123456789";
	letter(208, 226, digit[n / 100], K2_YELLOW);
	letter(216, 226, digit[n / 10 % 10], K2_YELLOW);
	letter(224, 226, digit[n % 10], K2_YELLOW);
}

static Ending swarm_scene(void)
{
	static K2Line	dusk[31];
	static char		shade[30][3];
	Ending			end = NEXT;
	char			count = 0;

	scene_start(1);
	color_balls();
	words(6, "THE HARDWARE HAS 128 SPRITES.", K2_WHITE);
	words(226, "ON THE SCREEN:    ", K2_WHITE);
	for (char i = 0; i < 30; i++)
	{
		shade[i][0] = 30 + (i < 15 ? 6 * i : 6 * (29 - i));
		shade[i][1] = i < 15 ? 0 : 2 * (i - 15);
		shade[i][2] = 2 * i;
		line_write(dusk + i, 8 * i, 0xf0100dul, shade[i], 3);
	}
	line_end(dusk + 30);
	for (char i = 0; i < 4; i++)
		swarm_art[i] = BALL_ART(0, i);
	unsigned	a = 0;
	do
	{
		path_x[a] = 8 * 76 + WAVE_COS(a) * 9 / 2;
		path_y[a] = 8 * 56 + WAVE(a) * 11 / 4;
	} while (++a < 256);
	for (char i = 0; i < SWARM; i++)
	{
		swarm_x[i] = 8 * 152;
		swarm_y[i] = 8 * 260;
	}
	while (scene_time < FIGURES * FIGURE_TIME)
	{
		const Figure *	f = figures + scene_time / FIGURE_TIME;
		char			t = scene_time;
		if (count < SWARM)
			swarm_count(++count);
		swarm_at[0] = 2 * (unsigned)(char)(f->fx1 * t);
		swarm_at[1] = 2 * (unsigned)(char)(f->fx2 * t);
		swarm_at[2] = 2 * (unsigned)(char)(f->fy1 * t);
		swarm_at[3] = 2 * (unsigned)(char)(f->fy2 * t);
		swarm_step[0] = 2 * (unsigned)f->x1;
		swarm_step[1] = 2 * (unsigned)f->x2;
		swarm_step[2] = 2 * (unsigned)f->y1;
		swarm_step[3] = 2 * (unsigned)f->y2;
		swarm_end = 2 * (unsigned)count;
		swarm_run();
		for (char i = 0; i < count; i++)
			crowd_add(swarm_x[i] >> 3, swarm_y[i] >> 3, swarm_art[i & 3], 16, 0);
		if (!scene_show(dusk, &end))
			break;
	}
	return end;
}

// ---- 3: the ball. 128 x 128 in 16 sprites, and never drawn again.

#define BOING_SIZE	56              // from the middle to the edge
#define BOING_TIME	840

static void make_boing(void)
{
	static const char	arc[65] = {     // the arcsine of n / 64, 256 to a circle
		0, 1, 1, 2, 3, 3, 4, 4, 5, 6, 6, 7, 8, 8, 9, 10,
		10, 11, 12, 12, 13, 14, 14, 15, 16, 16, 17, 18, 18, 19, 20, 21,
		21, 22, 23, 24, 24, 25, 26, 27, 28, 28, 29, 30, 31, 32, 33, 34,
		35, 36, 37, 38, 39, 40, 41, 42, 43, 45, 46, 48, 50, 51, 54, 57,
		64
	};
	static const char	half[65] = {    // half the width of the ball, by row
		56, 56, 56, 56, 56, 56, 56, 56, 55, 55, 55, 55, 55, 54, 54, 54,
		54, 53, 53, 53, 52, 52, 51, 51, 51, 50, 50, 49, 48, 48, 47, 47,
		46, 45, 44, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 33, 32, 30,
		29, 27, 25, 23, 21, 18, 15, 11, 0, 0, 0, 0, 0, 0, 0, 0,
		0
	};
	static char	band[2][BOING_SIZE];        // above and below the middle: 8 in every other band
	for (char d = 0; d < BOING_SIZE; d++)
	{
		char	tall = arc[((unsigned)d << 6) / BOING_SIZE];
		band[0][d] = (64 - tall) & 16 ? 8 : 0;
		band[1][d] = (64 + tall) & 16 ? 8 : 0;
	}
	for (char y = 0; y < 128; y++)
		for (char x = 0; x < 128; x++)
		{
			int			u = (int)x - 64, v = (int)y - 64;
			int			across = (u * 61 + v * 18) >> 6, down = (v * 61 - u * 18) >> 6;     // leaning
			char		a = across < 0 ? -across : across, d = down < 0 ? -down : down, c = 0;
			if (d < BOING_SIZE && a < half[d])
			{
				char	turn = arc[((unsigned)a << 6) / half[d]];
				turn = across < 0 ? 64 - turn : 64 + turn;
				c = BOING + (((turn >> 1) + band[down >= 0][d]) & 15);
			}
			unsigned	at = 1024 * (unsigned)(4 * (y >> 5) + (x >> 5)) + 32 * (unsigned)(y & 31) + (x & 31);
			far_poke(boing_art + at, c);
			far_poke(shadow_art + at, c ? SHADOW : 0);
		}
}

static void boing_turn(char at)         // 16 colours are the whole animation
{
	for (char i = 0; i < 16; i++)
	{
		char	white = (i + at) & 8 ? 255 : 0;
		set_palette(BOING + i, 255, white, white);
	}
}

static void boing_room(void)
{
	set_palette(0, 170, 170, 170);
	set_palette(SHADOW, 102, 102, 102);
	set_palette(WORDS, 170, 0, 170);
	for (char i = 0; i < 16; i++)
	{
		bitmap_box(40 + 16 * i, 12, 1, 193, WORDS);
		bitmap_line(40 + 16 * i, 204, 10 + 20 * i, 232, WORDS);
	}
	for (char i = 0; i < 13; i++)
		bitmap_box(40, 12 + 16 * i, 241, 1, WORDS);
	static const char	floor[4] = {207, 212, 220, 232};    // the rows come nearer
	for (char i = 0; i < 4; i++)
	{
		int		wide = (floor[i] - 204) * 30 / 28;
		bitmap_box(40 - wide, floor[i], 241 + 2 * wide, 1, WORDS);
	}
}

static Ending boing_scene(void)
{
	Ending	end = NEXT;
	int		x = 40, dx = 1;
	char	at = 0, jump = 0;
	unsigned	was = 0;

	scene_start(2);
	crowd_use(32, 96);
	boing_room();
	boing_turn(0);
	for (char i = 0; i < 16; i++)
	{
		sprite_image(i, boing_art + 1024 * (unsigned)i, 32);
		sprite_image(16 + i, shadow_art + 1024 * (unsigned)i, 32);
		sprite_move(i, 0, 300);
		sprite_move(16 + i, 0, 300);
		sprite_show(i);
		sprite_show(16 + i);
	}
	sprites_batch(true);
	scene_last = frame_count();
	while (scene_time < BOING_TIME)
	{
		char	steps = scene_time - was;
		was = scene_time;
		x += dx * (int)steps;
		at -= dx * (int)steps;
		if (x < 0 || x > 192)                   // a wall
		{
			dx = -dx;
			x = x < 0 ? 0 : 192;
			psg_side(3, x ? K2_RIGHT : K2_LEFT);
			psg_play(3, boom);
		}
		jump += steps;
		if (jump >= 96)                         // the floor
		{
			jump -= 96;
			psg_side(3, K2_BOTH);
			psg_play(3, boom);
			midi_note(9, 35, 127);
		}
		int		y = 104 - (int)((unsigned)jump * (96 - jump) / 23);
		for (char i = 0; i < 16; i++)
		{
			int		px = x + 32 * (i & 3), py = y + 32 * (i >> 2);
			sprite_move(i, px, py);
			sprite_move(16 + i, px + 20, py + 6);
		}
		bool	more = scene_show(0, &end);
		sprites_flush();
		boing_turn(at >> 1);
		psg_update();
		if (!more)
			break;
	}
	sprites_batch(false);
	set_palette(0, 0, 0, 0);
	psg_tone(3, 0, 0);
	return end;
}

// ---- 4: solids. All are regular, and in the middle: the sum of a side's corners
// points the way the side faces, which gives its light.

typedef struct
{
	char			corners, sides, each;   // each: corners of a side
	const int	(*	at)[3];                 // 250 from the middle
	const char	*	side;
} Solid;

static const int	cube_at[8][3] = {
	{-144, -144, -144}, {144, -144, -144}, {144, 144, -144}, {-144, 144, -144},
	{-144, -144, 144}, {144, -144, 144}, {144, 144, 144}, {-144, 144, 144}
};
static const char	cube_side[] = {
	0, 3, 2, 1,		4, 5, 6, 7,		0, 1, 5, 4,		2, 3, 7, 6,		0, 4, 7, 3,		1, 2, 6, 5
};
static const int	gem_at[6][3] = {{250, 0, 0}, {-250, 0, 0}, {0, 250, 0}, {0, -250, 0}, {0, 0, 250}, {0, 0, -250}};
static const char	gem_side[] = {
	0, 2, 4,	2, 1, 4,	1, 3, 4,	3, 0, 4,	2, 0, 5,	1, 2, 5,	3, 1, 5,	0, 3, 5
};
static const int	twenty_at[12][3] = {
	{0, 131, 213}, {131, 213, 0}, {213, 0, 131}, {0, 131, -213}, {131, -213, 0}, {-213, 0, 131},
	{0, -131, 213}, {-131, 213, 0}, {213, 0, -131}, {0, -131, -213}, {-131, -213, 0}, {-213, 0, -131}
};
static const char	twenty_side[] = {
	0, 2, 1,	0, 1, 7,	0, 6, 2,	0, 5, 6,	0, 7, 5,	1, 2, 8,	1, 3, 7,	1, 8, 3,	2, 6, 4,	2, 4, 8,
	3, 11, 7,	3, 8, 9,	3, 9, 11,	4, 6, 10,	4, 9, 8,	4, 10, 9,	5, 10, 6,	5, 7, 11,	5, 11, 10,	9, 10, 11
};
static const Solid	solids[] = {
	{8, 6, 4, cube_at, cube_side}, {6, 8, 3, gem_at, gem_side}, {12, 20, 3, twenty_at, twenty_side}
};
#define SOLIDS		(sizeof(solids) / sizeof(solids[0]))
#define SOLID_TIME	240
#define K2_TIME		480

#define MIDDLE_X	160
#define MIDDLE_Y	118
#define BOX_X		84              // what a solid can cover
#define BOX_Y		42
#define BOX			152

static __near char	nearness[33];           // the size of things by their depth, 128: in the middle

static void depth_start(void)           // depth -256 to 255, in steps of 16
{
	for (char i = 0; i < 33; i++)
		nearness[i] = 57600u / (450 + 16 * (int)i - 6);
}
#define NEARNESS(z)		nearness[((z) + 264) >> 4]

static void page_clear(far_t page)      // the box, by DMA
{
	far_t			at = page + 320ul * BOX_Y + BOX_X;
	const unsigned long	dma = 0xf01f00ul;
	K2_REG(dma) = 0x07;                 // enable, 2D, fill
	K2_REG(dma + 1) = 0;
	K2_REG(dma + 8) = (char)at;
	K2_REG(dma + 9) = (char)(at >> 8);
	K2_REG(dma + 10) = (char)(at >> 16);
	K2_REG(dma + 12) = BOX;
	K2_REG(dma + 13) = 0;
	K2_REG(dma + 14) = BOX;
	K2_REG(dma + 15) = 0;
	K2_REG(dma + 18) = (char)320;
	K2_REG(dma + 19) = 320 >> 8;
	K2_REG(dma) = 0x87;
	while (K2_REG(dma + 1) & 0x80)
		;
	K2_REG(dma) = 0;
}

static __near int	corner_x[12], corner_y[12], corner_light[12];

// fill.s, by the CPU: a DMA fill takes about 1 ms, however small the box is
extern __near unsigned	edge_x, edge_row, edge_rows, face_color, face_row, face_end;
extern __near int		edge_step;
extern __near far_t		face_at;
void edge_run(void);
void face_fill(void);

static int slope(int across, int rows)  // times 256
{
	unsigned	a = across < 0 ? -across : across;
	unsigned	s = (a << 8) / (unsigned)rows;      // a is below 256
	return across < 0 ? -(int)s : (int)s;
}

static void edge_walk(char a, char b)   // the sides of a shape, row by row
{
	bool	right = corner_y[a] < corner_y[b];      // up on the left, down on the right
	if (!right)
	{
		char	c = a;
		a = b;
		b = c;
	}
	int		y = corner_y[a], rows = corner_y[b] - y;
	if (!rows)
		return;
	edge_x = ((unsigned)corner_x[a] << 8) + 128;    // the high byte is the pixel
	edge_step = slope(corner_x[b] - corner_x[a], rows);
	edge_row = 2 * (unsigned)y + (right ? 480 : 0);
	edge_rows = rows;
	edge_run();
}

static void solid_draw(const Solid * s, char kind, unsigned t, char size, far_t page)
{
	int		sa = WAVE(t), ca = WAVE_COS(t), sb = WAVE(t + (t >> 1)), cb = WAVE_COS(t + (t >> 1));
	for (char i = 0; i < s->corners; i++)
	{
		const int *	p = s->at[i];
		int		x = (p[0] * ca - p[2] * sa) >> 7, z = (p[0] * sa + p[2] * ca) >> 7;
		int		y = (p[1] * cb - z * sb) >> 7;
		z = (p[1] * sb + z * cb) >> 7;
		int		scale = NEARNESS(z) * size >> 7;
		corner_x[i] = MIDDLE_X + (x * scale >> 8);
		corner_y[i] = MIDDLE_Y + (y * scale >> 8);
		corner_light[i] = -(x + y + 2 * z);     // from the top left, and from us
	}
	const char *	side = s->side;
	for (char n = 0; n < s->sides; n++, side += s->each)
	{
		char	a = side[0], b = side[1], c = side[2];
		int		ux = corner_x[b] - corner_x[a], uy = corner_y[b] - corner_y[a];
		int		vx = corner_x[c] - corner_x[a], vy = corner_y[c] - corner_y[a];
		if (ux * vy <= uy * vx)
			continue;                           // faces away
		int		top = 240, bottom = 0, light = 0;
		for (char i = 0; i < s->each; i++)
		{
			char	from = side[i];
			light += corner_light[from];
			if (corner_y[from] < top)
				top = corner_y[from];
			if (corner_y[from] > bottom)
				bottom = corner_y[from];
			edge_walk(from, side[i + 1 == s->each ? 0 : i + 1]);
		}
		light = light / 90 + 5;
		char	color = SOLID + 16 * kind + (light < 0 ? 0 : light > 15 ? 15 : light);
		face_color = color | (unsigned)color << 8;
		face_at = page + 320ul * top;
		face_row = 2 * (unsigned)top;
		face_end = 2 * (unsigned)bottom;
		face_fill();
	}
}

#define RING		40
static int			ring_x[256];            // by angle; no room left for it in near memory
static __near char	ring_y[256], ring_kind[256];
static __near far_t	ring_art[3][4];

static void ring_start(void)
{
	unsigned	a = 0;
	do
	{
		int		c = WAVE_COS(a), s = WAVE(a);       // s: towards us
		int		x = c + (c >> 3), y = (s >> 2) - (c >> 2);
		ring_x[a] = MIDDLE_X - 8 + x;
		ring_y[a] = MIDDLE_Y - 8 + y;
		ring_kind[a] = s > 40 ? 0 : s > -50 ? 1 : 2;
		if (s < 0 && (x > 0 ? x : -x) < 66 && (y > 0 ? y : -y) < 50)
			ring_kind[a] = 3;                       // behind the solid
	} while (++a < 256);
	for (char i = 0; i < 3; i++)
		for (char k = 0; k < 4; k++)
			ring_art[i][k] = BALL_ART(i, k);
}

static void ring_move(char t, char count)
{
	unsigned	at = 0;                             // times 64
	for (char i = 0; i < count; i++, at += 410)
	{
		char	a = (char)(at >> 6) - t, kind = ring_kind[a];
		if (kind < 3)
			crowd_add(ring_x[a], ring_y[a], ring_art[kind][i & 3], 16, 0);
	}
}

// The letters K and 2, two balls deep. The balls stand in rows, so that each needs only
// additions, and two products to bring it to the screen.
static void k2_move(unsigned t, char size)
{
	static __near int	ax[15], ay[15], az[15];
	static __near int	scale[33];          // nearness and size together
	static far_t		art[3][2];
	// To and fro, once round, and to and fro again
	int		turn = t >= 128 && t < 256 ? 2 * (int)(t - 128) : WAVE(2 * t) >> 2;
	int		tilt = WAVE(t) / 10, sa = WAVE(turn), ca = WAVE_COS(turn), sb = WAVE(tilt), cb = WAVE_COS(tilt);
	int		zz = (ca >> 1) * (cb >> 1) >> 5, xx = (sa >> 1) * (sb >> 1) >> 5;
	// Steps between balls, times 4: right, down and back. A step is 28.
	int		rx = ca * 7 >> 3, rz = sa * 7 >> 3, ry = -(xx * 7 >> 3);
	int		dy = cb * 7 >> 3, dz = sb * 7 >> 3;
	int		bx = -rz, by = -(zz * sb / (cb ? cb : 1) * 7 >> 3), bz = zz * 7 >> 3;
	rz = (int)((long)rz * cb >> 7);
	for (char i = 0; i < 15; i++)
	{
		int		n = i - 7;
		ax[i] = n * rx;
		ay[i] = n * ry;
		az[i] = n * rz;
	}
	for (char i = 0; i < 33; i++)
		scale[i] = nearness[i] * size >> 8;
	for (char i = 0; i < 3; i++)
	{
		art[i][0] = BALL_ART(i, 3);
		art[i][1] = BALL_ART(i, 1);
	}
	bx >>= 1;                               // half a step to either side
	by >>= 1;
	bz >>= 1;
	for (char row = 0; row < 7; row++)
	{
		int			ey = (row - 3) * dy, ez = (row - 3) * dz;
		unsigned	bits = (unsigned)font['K' - 32][row] << 8 | font['2' - 32][row];
		for (char i = 0; bits; i++, bits <<= 1)
			if (bits & 0x8000)
				for (char k = 0; k < 2; k++)
				{
					int		x = ax[i], y = ay[i] + ey, z = az[i] + ez;
					if (k)
					{
						x += bx;
						y += by;
						z += bz;
					}
					else
					{
						x -= bx;
						y -= by;
						z -= bz;
					}
					z >>= 2;
					int		to = scale[(z + 264) >> 4];
					crowd_add(MIDDLE_X - 8 + ((x >> 2) * to >> 7), MIDDLE_Y - 8 + ((y >> 2) * to >> 7),
						art[z < -60 ? 0 : z < 80 ? 1 : 2][i > 7], 16, 0);
				}
	}
}

static Ending solid_scene(void)
{
	static const char	tint[SOLIDS][3] = {{120, 170, 255}, {255, 120, 170}, {255, 200, 80}};
	static const char	stars[3] = {9, 14, 20};
	Ending	end = NEXT;
	bool	back = false, balls = false;

	scene_start(3);
	color_balls();
	depth_start();
	ring_start();
	for (char k = 0; k < SOLIDS; k++)
		for (char s = 0; s < 16; s++)
			set_palette(SOLID + 16 * k + s, tint[k][0] / 18 * (s + 3), tint[k][1] / 18 * (s + 3), tint[k][2] / 18 * (s + 3));
	for (char i = 0; i < 120; i++)
	{
		int		x = pick(320), y = 16 + pick(206);
		if (x < BOX_X || x >= BOX_X + BOX || y < BOX_Y || y >= BOX_Y + BOX)
			bitmap_pixel(x, y, K2_GRAY(stars[i % 3]));
	}
	words(6, "3D SOLIDS, TWO BITMAPS IN TURN", K2_WHITE);
	far_copy(second_page, K2_BITMAP, K2_BITMAP_BYTES);
	scene_last = frame_count();

	while (scene_time < SOLIDS * SOLID_TIME + K2_TIME)
	{
		unsigned	t = scene_time;
		if (t < SOLIDS * SOLID_TIME)
		{
			char		n = t / SOLID_TIME, age = t % SOLID_TIME;
			char		size = age < 32 ? 7 * age >> 1 : age > SOLID_TIME - 32 ? 7 * (SOLID_TIME - age) >> 1 : 112;
			far_t		page = back ? K2_BITMAP : second_page;
			back = !back;
			page_clear(page);
			solid_draw(solids + n, n, t, n == 2 ? size - (size >> 3) : size, page);
			ring_move(t, t < 2 * RING ? t >> 1 : RING);
			scene_page = page;
		}
		else
		{
			t -= SOLIDS * SOLID_TIME;
			if (!balls)
			{
				balls = true;
				page_clear(scene_page);
				if (scene_page != K2_BITMAP)
					far_copy(K2_BITMAP, scene_page, K2_BITMAP_BYTES);
				scene_page = K2_BITMAP;
				bitmap_box(0, 6, 320, 8, 0);
				words(6, "A K2 OF 110 SPRITES", K2_WHITE);
			}
			k2_move(t, t < 64 ? 4 * t : t > K2_TIME - 64 ? 4 * (K2_TIME - 1 - t) : 255);
		}
		if (!scene_show(0, &end))
			break;
	}
	return end;
}
