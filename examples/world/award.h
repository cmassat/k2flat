// The end of a game that was won: a president, nobody in particular, walks on with a
// trophy and gives it to the pilot. Figures are 16 x 32 dots of 2 x 2 pixels, in two sprites.

static const char	president_top[] =
	"     hhhhh      "
	"    hhhhhhh     "
	"    hhhssss     "
	"    hhsskss     "
	"    hssssssS    "
	"     ssssss     "
	"     sssSS      "
	"      sss       "
	"    nnwwwnn     "
	"   nnnwrwnnn    "
	"   nnNwrwnnnn   "
	"   nnNnrwn nnn  "
	"   nnNnrnn  nnss"
	"   nnNnnnn   nss"
	"   nnNnnnn      "
	"   ssNnnnn      ";

static const char	president_stand[] =
	"     nnnnnn     "
	"     nnnnnn     "
	"     nnnNnn     "
	"     nnnNnn     "
	"     nnnNnn     "
	"     nnnNnn     "
	"     nnnNnn     "
	"     nnnNnn     "
	"     nnnNnn     "
	"     nnnNnn     "
	"     nnnNnn     "
	"     nnnNnn     "
	"     nnnNnn     "
	"     kkkkkk     "
	"     kkkkkkkk   "
	"                ";

static const char	president_step[] =
	"     nnnnnn     "
	"     nnnnnn     "
	"     nnnnnn     "
	"    nnnNnnn     "
	"    nnnNNnnn    "
	"    nnn  nnn    "
	"   nnn   nnn    "
	"   nnn    nnn   "
	"   nnn    nnn   "
	"  nnn     nnn   "
	"  nnn      nnn  "
	"  nnn      nnn  "
	" nnn       nnn  "
	" kkk       kkk  "
	" kkkk      kkkkk"
	"                ";

static const char	pilot_top[] =
	"      wwwww     "
	"     wwwwwww    "
	"    wwwrrwwww   "
	"    vvvvwwwww   "
	"    vVvvvwwww   "
	"    vvvvvwwww   "
	"     vvvwwww    "
	"      wwwww     "
	"     oooooooo   "
	"    ooooOoooo   "
	"    ooyooOoooo  "
	"    oooooOoooo  "
	"    oooooO oooo "
	"    oooooO  ooo "
	"    kkykkk  ooo "
	"    oooooO  www ";

static const char	pilot_cheer[] =
	"  ww  wwwww  ww "
	"  oo wwwwwww oo "
	"  oowwwrrwwwwoo "
	"  oovvvvwwwwwoo "
	"  oovVvvvwwwwoo "
	"  oovvvvvwwwwoo "
	"  ooovvvwwwwooo "
	"   ooowwwwwooo  "
	"    oooooooooo  "
	"     oooOoooo   "
	"     yooOooo    "
	"     oooOooo    "
	"     oooOooo    "
	"     oooOooo    "
	"     kykkkkk    "
	"     oooOooo    ";

static const char	pilot_legs[] =
	"     oooOooo    "
	"     oooOooo    "
	"     oooOooo    "
	"     oooOooo    "
	"     oooOooo    "
	"     oo  ooo    "
	"     oo  ooo    "
	"     oo  ooo    "
	"     oo  ooo    "
	"     oo  ooo    "
	"     oo  ooo    "
	"    kkk  kkk    "
	"    kkk  kkk    "
	"    kkk  kkk    "
	"   kkkk kkkk    "
	"                ";

static const char	trophy[] =
	"                "
	"   yyyyyyyyyy   "
	"  yywyyyyyyYyy  "
	" y ywyyyyyyY y  "
	" y ywyyyyyyY y  "
	" y ywyyyyyyY y  "
	"  yywyyyyyYyy   "
	"   yywyyyyY     "
	"    yyyyyY      "
	"     yyyY       "
	"      yY        "
	"      yY        "
	"     yyyY       "
	"    kkkkkk      "
	"   kkkwwkkk     "
	"   kkkkkkkk     ";

static const char	alien_top[] =
	"    gggggggg    "
	"   gggggggggg   "
	"  gggggggggggg  "
	"  gggggggggggg  "
	"  gKKKggggKKKg  "
	"  gKwKKggKwKKg  "
	"  ggKKKggKKKgg  "
	"   ggKKggKKgg   "
	"    gggggggg    "
	"     gGGGGg     "
	"      gggg      "
	"     llllll     "
	"    llllllll    "
	"   gglLllLlgg   "
	"   gg llll gg   "
	"   gg lyyl gg   ";

static const char	alien_laugh[] =
	"gg  gggggggg  gg"
	"ll gggggggggg ll"
	"ll gggggggggg ll"
	"ll gggggggggg ll"
	"ll gKKKggKKKg ll"
	"ll gKwKggKwKg ll"
	"ll gKKKggKKKg ll"
	"ll ggKKggKKgg ll"
	"ll  gggggggg  ll"
	"lll krrrrrrk lll"
	" ll gkrrrrkg ll "
	" lll ggkkgg lll "
	"  llllllllllll  "
	"    lLllllLl    "
	"     llllll     "
	"     llyyll     ";

static const char	alien_legs[] =
	"     llllll     "
	"     llllll     "
	"     ll  ll     "
	"     ll  ll     "
	"     ll  ll     "
	"     ll  ll     "
	"     ll  ll     "
	"     ll  ll     "
	"     ll  ll     "
	"     ll  ll     "
	"     ll  ll     "
	"     ll  ll     "
	"    mmm  mmm    "
	"   mmmm  mmmm   "
	"   mmmm  mmmm   "
	"                ";

static const char * const	figures[] = {
	trophy, president_top, president_stand, president_step, pilot_top, pilot_cheer, pilot_legs,
	alien_top, alien_laugh, alien_legs
};
enum Figure { TROPHY, PRESIDENT, STAND, STEP, PILOT, CHEER, PILOT_LEGS, ALIEN, ALIEN_LAUGH, ALIEN_LEGS, FIGURES };

static far_t	figure[FIGURES], confetti;

static const K2Note	win_high[] = {
	{523, 14, 9}, {523, 0, 2}, {523, 14, 9}, {523, 0, 2}, {523, 14, 9}, {523, 0, 2}, {698, 14, 34}, {880, 14, 26},
	{784, 14, 10}, {880, 14, 10}, {1047, 15, 50}, {1047, 10, 15}, {1047, 5, 15}, {0, 0, 0}
};
static const K2Note	win_low[] = {
	{330, 12, 9}, {330, 0, 2}, {330, 12, 9}, {330, 0, 2}, {330, 12, 9}, {330, 0, 2}, {440, 12, 34}, {523, 12, 26},
	{494, 12, 10}, {523, 12, 10}, {659, 13, 50}, {659, 8, 15}, {659, 4, 15}, {0, 0, 0}
};

static bool make_figures(void)
{
	// One block for all: there can be only 32.
	far_t	block = gfx_alloc(1024ul * FIGURES + 4 * 64);
	if (!block)
		return false;
	confetti = block + 1024ul * FIGURES;
	for (char n = 0; n < FIGURES; n++)
	{
		figure[n] = block + 1024ul * n;
		unsigned char *	at = K2_PTR(figure[n]);
		for (char y = 0; y < 32; y++)
			for (char x = 0; x < 32; x++)
			{
				char	color = 0;
				switch (figures[n][16 * (y >> 1) + (x >> 1)])
				{
				case 'g': color = K2_RGB(1, 5, 1); break;
				case 'G': color = K2_RGB(0, 3, 0); break;
				case 'K': color = 16; break;    // black
				case 'l': color = K2_GRAY(17); break;
				case 'L': color = K2_GRAY(10); break;
				case 'm': color = K2_RGB(3, 0, 4); break;
				case 'h': color = K2_GRAY(14); break;
				case 's': color = K2_RGB(4, 3, 1); break;
				case 'S': color = K2_RGB(3, 1, 1); break;
				case 'n': color = K2_RGB(0, 1, 3); break;
				case 'N': color = K2_RGB(0, 0, 1); break;
				case 'k': color = K2_GRAY(2); break;
				case 'w': color = K2_RGB(5, 5, 5); break;
				case 'r': color = K2_RGB(5, 0, 0); break;
				case 'v': color = K2_RGB(0, 2, 4); break;
				case 'V': color = K2_RGB(3, 5, 5); break;
				case 'o': color = K2_RGB(5, 2, 0); break;
				case 'O': color = K2_RGB(3, 1, 0); break;
				case 'y': color = K2_RGB(5, 4, 0); break;
				case 'Y': color = K2_RGB(3, 3, 0); break;
				}
				*at++ = color;
			}
	}
	static const char	colors[4] = {K2_RGB(5, 0, 1), K2_RGB(5, 5, 0), K2_RGB(0, 4, 5), K2_RGB(5, 5, 5)};
	unsigned char *	at = K2_PTR(confetti);
	for (char n = 0; n < 4; n++)
		for (char i = 0; i < 64; i++)
			*at++ = (i & 7) < 3 && i < 32 ? colors[n] : 0;
	return true;
}

// A square in front of a white hall with a dome, and the people watching.
static void draw_square(void)
{
	for (char y = 0; y < 12; y++)           // the evening sky
	{
		bitmap_box(0, 14 * y, 320, 14, K2_RGB(y / 3, y / 5, 3 - y / 6));
		keep_playing();
	}
	char	stone = K2_GRAY(19), shade = K2_GRAY(13), dark = K2_GRAY(7);
	for (char i = 0; i < 34; i++)           // the dome
	{
		int		w = 6;
		while (w * w + (int)(34 - i) * (34 - i) < 34 * 34)
			w++;
		bitmap_box(160 - w, 48 + i, 2 * w, 1, i & 7 ? stone : shade);
	}
	bitmap_box(158, 32, 4, 18, stone);
	bitmap_box(162, 32, 14, 8, K2_RGB(5, 0, 0));
	bitmap_box(120, 82, 80, 10, shade);
	bitmap_box(60, 92, 200, 8, stone);
	bitmap_box(68, 100, 184, 56, shade);
	for (int x = 72; x < 250; x += 20)
	{
		bitmap_box(x, 100, 8, 56, stone);
		bitmap_box(x + 11, 112, 6, 14, dark);
		bitmap_box(x + 11, 134, 6, 14, dark);
		keep_playing();
	}
	bitmap_box(52, 156, 216, 6, stone);
	bitmap_box(0, 162, 320, 78, K2_RGB(1, 2, 1));
	bitmap_box(30, 186, 260, 10, K2_RGB(4, 0, 1));      // the red carpet
	bitmap_box(30, 196, 260, 4, K2_RGB(3, 0, 0));
	for (int x = 4; x < 320; x += 16)
	{
		int		y = 214 + pick(8);
		bitmap_box(x, y, 9, 9, K2_GRAY(3));
		bitmap_box(x - 3, y + 9, 15, 24, K2_GRAY(1 + pick(3)));
		keep_playing();
	}
}

#define PIECES		48

static void place(char n, enum Figure f, int x, int y)
{
	sprite_image(n, figure[f], 32);
	sprite_move(n, x, y);
	sprite_show(n);
}

static void back_to_map(void)               // the title's
{
	hide_all();
	tilemap_fill(0, FONT_SET << 8);
	bitmap_clear(K2_BLACK);
	for (int y = 0; y < CELLS; y += 4)
	{
		draw_progress(y);
		keep_playing();
	}
}

static void award(void)
{
	static int	paper_x[PIECES], paper_y[PIECES];
	static int	rocket_x[3], rocket_y[3];
	static char	rocket_age[3];
	const int	ground = 130, pilot = 190;

	hide_all();
	tilemap_fill(0, FONT_SET << 8);
	tilemap_hide(1);
	bitmap_clear(K2_BLACK);
	draw_square();
	for (char i = 0; i < PIECES; i++)
	{
		paper_x[i] = pick(256) + pick(64);
		paper_y[i] = -(int)pick(256);
	}
	for (char i = 0; i < 3; i++)
		rocket_age[i] = 0;
	place(3, PILOT, pilot, ground);
	place(4, PILOT_LEGS, pilot, ground + 32);

	for (unsigned i = 0; i < 1500; i++)
	{
		// The president walks on, stops, holds the trophy out, and the pilot lifts it.
		int		walk = i < 160 ? (int)i - 34 : 126;
		bool	step = i < 160 && (i & 8);
		place(1, PRESIDENT, walk, ground - (step ? 2 : 0));
		place(2, step ? STEP : STAND, walk, ground + 32 - (step ? 2 : 0));
		if (i < 250)
			place(0, TROPHY, walk + 24 + (i > 210 ? (int)(i - 210) / 2 : 0), ground + 2 - (step ? 2 : 0));
		else
			place(0, TROPHY, pilot + 2, ground - 28 - (i & 16 ? 2 : 0));
		if (i == 170)
			middle(3, "\"CONGRATULATIONS!");
		if (i == 250)
		{
			place(3, CHEER, pilot, ground);
			middle(5, "YOU SAVED THE WORLD!\"");
			psg_play(0, win_high);
			psg_play(1, win_low);
		}
		if (i == 400)
		{
			char	text[] = "SCORE 00000";
			unsigned	n = score;
			for (char k = 10; k > 5; k--)
			{
				text[k] = '0' + n % 10;
				n /= 10;
			}
			middle(26, text);
		}
		if (i > 250)
		{
			for (char k = 0; k < PIECES; k++)
			{
				if (++paper_y[k] > 240)
					paper_y[k] = -8;
				if ((i + k) & 1)
					paper_x[k] += (paper_y[k] + 8 * k) & 32 ? 1 : -1;
				crowd_add(paper_x[k], paper_y[k], confetti + 64 * (k & 3), 8, ((i >> 3) + k) & 1);
			}
			for (char k = 0; k < 3; k++)
			{
				if (!rocket_age[k] && !((i + 30 * k) % 90))
				{
					rocket_x[k] = pick(50) + (pick(2) ? 22 : 250);      // not over the words
					rocket_y[k] = 30 + pick(50);
					rocket_age[k] = 1;
					psg_play(3, boom_sound);
				}
				if (rocket_age[k])
				{
					char	f = rocket_age[k] >> 3, half = art_size[BURST + f] / 2;
					crowd_add(rocket_x[k] - half, rocket_y[k] - half, art[BURST + f], 2 * half, 0);
					if (++rocket_age[k] == 32)
						rocket_age[k] = 0;
				}
			}
		}
		if ((controls() & K2_JOY_BUTTON0) && i > 60)
			break;
		update_sound();
		crowd_show(0);
		wait_frame();
	}

	back_to_map();
}
