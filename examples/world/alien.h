// The end of a game that was lost: a saucer over the ruins, and its owner with the trophy.
// The figures are in award.h.

#define SAUCER_W	3               // sprites of 32 x 32

static far_t	saucer, beam;           // two pictures of the saucer; one piece of the beam

static const K2Note	laugh_sound[] = {
	{494, 14, 5}, {330, 0, 4}, {466, 14, 5}, {330, 0, 4}, {440, 14, 5}, {330, 0, 4}, {415, 14, 5}, {330, 0, 4},
	{370, 14, 5}, {330, 0, 4}, {330, 14, 16}, {330, 7, 8}, {0, 0, 0}
};
static const K2Note	hover_sound[] = {
	{330, 9, 6}, {370, 9, 6}, {415, 9, 6}, {370, 9, 6}, {330, 9, 6}, {370, 9, 6}, {415, 9, 6}, {370, 9, 6},
	{330, 9, 6}, {370, 9, 6}, {415, 9, 6}, {370, 9, 6}, {330, 8, 6}, {294, 7, 6}, {262, 6, 6}, {233, 4, 8}, {0, 0, 0}
};

static bool make_saucer(void)
{
	saucer = gfx_alloc(1024ul * (2 * SAUCER_W + 1));
	if (!saucer)
		return false;
	beam = saucer + 1024ul * 2 * SAUCER_W;
	for (char f = 0; f < 2; f++)
		for (char y = 0; y < 32; y++)
			for (char x = 0; x < 32 * SAUCER_W; x++)
			{
				int		dx = (x >> 1) - 24, dy = y >> 1;    // dots of 2 x 2, as the figures
				int		rim = dx * dx / 5 + (dy - 10) * (dy - 10) * 5;
				char	color = 0;
				if (dx < 0)
					dx = -1 - dx;
				if (rim < 112)
				{
					color = dy < 9 ? K2_GRAY(19) : dy < 11 ? K2_GRAY(14) : K2_GRAY(8);
					if (dy == 10 && dx % 6 > 3)
						color = (dx / 6 + f) & 1 ? K2_RGB(5, 5, 0) : K2_RGB(5, 0, 1);
				}
				else if (dy < 9 && dx * dx + (dy - 8) * (dy - 8) < 64)     // the dome
					color = dx + dy < 7 ? K2_RGB(3, 5, 5) : K2_RGB(0, 3, 4);
				far_poke(saucer + 1024ul * (SAUCER_W * f + (x >> 5)) + 32 * y + (x & 31), color);
			}
	for (char y = 0; y < 32; y++)           // see-through: every other dot
		for (char x = 0; x < 32; x++)
			far_poke(beam + 32 * y + x, ((x >> 1) + (y >> 1)) & 1 ? 0 : K2_RGB(4, 5, 1));
	return true;
}

static void draw_ruins(void)
{
	for (char y = 0; y < 12; y++)           // night, with a red glow behind the city
	{
		bitmap_box(0, 14 * y, 320, 14, y < 5 ? K2_RGB(0, 0, 1) : y < 8 ? K2_RGB(1, 0, 1) : K2_RGB(y - 7, 0, y < 10));
		keep_playing();
	}
	for (char i = 0; i < 70; i++)
		bitmap_pixel(pick(256) + pick(64), pick(110), i & 3 ? K2_GRAY(12) : K2_RGB(5, 5, 5));
	for (int x = 0; x < 320; x += 26)       // broken houses, some windows still lit
	{
		int		top = (x > 90 && x < 200 ? 128 : 92) + (int)pick(32);
		bitmap_box(x, top, 22, 180 - top, K2_GRAY(3));
		for (char k = 0; k < 6; k++)
			bitmap_box(x + 4 * k, top - pick(14), 3, 14, K2_GRAY(3));
		for (int y = top + 8; y < 168; y += 12)
			for (char k = 3; k < 18; k += 7)
				bitmap_box(x + k, y, 3, 5, pick(4) ? K2_GRAY(1) : K2_RGB(5, 4, 0));
		keep_playing();
	}
	bitmap_box(0, 176, 320, 64, K2_GRAY(5));
	for (char i = 0; i < 24; i++)           // rubble and holes
	{
		int		x = pick(256) + pick(64), y = 182 + pick(50);
		bitmap_box(x, y, 6 + pick(14), 3, K2_GRAY(2));
		bitmap_box(x + 2, y - 2, 4 + pick(6), 2, K2_GRAY(8));
	}
}

static void alien_wins(void)
{
	static const int	fire_x[4] = {24, 82, 232, 292}, fire_y[4] = {112, 150, 142, 116};
	const int			ground = 134, stand = 144;

	hide_all();
	tilemap_fill(0, FONT_SET << 8);
	tilemap_hide(1);
	bitmap_clear(K2_BLACK);
	draw_ruins();
	psg_play(0, hover_sound);

	for (unsigned i = 0; i < 1500; i++)
	{
		// The saucer glides in, the alien comes down the beam, then it has something to say.
		int		over = i < 105 ? 322 - 2 * (int)i : 112;
		int		bob = circle[(char)(2 * i)] / 10;
		for (char k = 0; k < SAUCER_W; k++)
		{
			sprite_image(5 + k, saucer + 1024ul * ((i >> 3 & 1 ? SAUCER_W : 0) + k), 32);
			sprite_move(5 + k, over + 32 * k, 50 + bob);
			sprite_show(5 + k);
		}

		bool	beaming = i >= 120 && i < 230;
		for (char k = 0; k < 4; k++)
			if (beaming && (i & 3))
			{
				sprite_image(8 + k, beam, 32);
				sprite_move(8 + k, stand, 80 + 30 * k);
				sprite_show(8 + k);
			}
			else
				sprite_hide(8 + k);

		bool	laughing = i >= 300 && (i >> 3 & 1);
		if (i >= 130)
		{
			int		at = i < 214 ? ground - (int)(214 - i) : laughing ? ground - 3 : ground;
			place(1, i < 250 ? ALIEN : ALIEN_LAUGH, stand, at);
			place(2, ALIEN_LEGS, stand, at + 32);
			if (i >= 250)
				place(0, TROPHY, stand + 1, at - 31);
		}

		if (i == 250)
			middle(3, "\"TOO BAD, I WIN.\"");
		if (i >= 300 && i % 120 == 60)
		{
			middle(25, "HA HA HA HA!");
			psg_play(1, laugh_sound);
		}
		if (i >= 300 && i % 120 == 0)
			middle(25, "            ");
		if (i == 300)
		{
			char		text[] = "SCORE 00000";
			unsigned	n = score;
			for (char k = 10; k > 5; k--)
			{
				text[k] = '0' + n % 10;
				n /= 10;
			}
			middle(27, text);
		}

		for (char k = 0; k < 4; k++)        // fires, and its drones on patrol
		{
			char	f = ((i >> 2) + k) & 1;
			crowd_add(fire_x[k] - 8 - 4 * f, fire_y[k] - 4 * f, art[BURST + f], 16 + 8 * f, 0);
		}
		for (char k = 0; k < 6; k++)
		{
			char	at = (char)i + 43 * k;
			crowd_add(((int)(i + 60 * k) % 360) - 20, 30 + 9 * k + circle[at] / 4, art[DRONE + (i >> 3 & 3)], 16, 0);
		}

		if ((controls() & K2_JOY_BUTTON0) && i > 60)
			break;
		update_sound();
		crowd_show(0);
		wait_frame();
	}
	back_to_map();
}
