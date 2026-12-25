// Sprites, all drawn by the program.

#define HEADINGS	16

static const int	sines[HEADINGS] = {     // of heading * 22.5 degrees, times 256
	0, 98, 181, 237, 256, 237, 181, 98, 0, -98, -181, -237, -256, -237, -181, -98
};
#define SINE(h)		sines[(h) & 15]
#define COSINE(h)	sines[((h) + 4) & 15]

static const char	ship_art[] =            // 16 x 16, facing up
	"       ww       "
	"       ww       "
	"      wggw      "
	"      gbbg      "
	"      gbbg      "
	"      gbbg      "
	"     wggggw     "
	"  r  wggggw  r  "
	"  r wgggggdw r  "
	"  wwggggggddww  "
	" wgggggggggddgw "
	"wggggwggggwddddw"
	"ddddd wggd ddddd"
	"      gddg      "
	"      oyyo      "
	"       oo       ";

enum Art { GEM, DRONE = GEM + 4, BEACON = DRONE + 4, BURST = BEACON + 4, BIG_GEM = BURST + 4,
	SHOT = BIG_GEM + 4, ARTS };

static const char	art_size[ARTS] = {
	16, 16, 16, 16, 16, 16, 16, 16, 32, 32, 32, 32, 16, 24, 32, 32, 24, 24, 24, 24, 8
};

static __near far_t	art[ARTS];
static far_t		ships, shadows, radar, blip;

static char art_pixel(char n, int x, int y)    // from the middle, in half pixels
{
	int		ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
	int		far = ax > ay ? ax + ay / 2 : ay + ax / 2;      // nearly the distance
	char	f = n & 3;
	if (n < DRONE || (n >= BIG_GEM && n < SHOT))    // a turning gem
	{
		bool	big = n >= BIG_GEM;
		int		edge = big ? 22 : 14;
		static const char	narrow[4] = {1, 2, 4, 2};
		int		d = ax * narrow[f] + ay;
		if (d > edge)
			return 0;
		if (big)
			return d > 18 ? K2_RGB(5, 5, 5) : x < 0 ? (y < 0 ? K2_RGB(2, 5, 2) : K2_RGB(0, 4, 1)) :
				(y < 0 ? K2_RGB(0, 5, 1) : K2_RGB(0, 2, 0));
		return d > 11 ? K2_RGB(5, 5, 5) : x < 0 ? (y < 0 ? K2_RGB(5, 4, 1) : K2_RGB(4, 2, 0)) :
			(y < 0 ? K2_RGB(5, 3, 0) : K2_RGB(3, 1, 0));
	}
	if (n < BEACON)                         // a saucer with lights that turn
	{
		if (far > 15)
			return 0;
		if (far > 12)
			return K2_RGB(2, 0, 1);
		if (far > 8)
			return (((x > 0) ^ (y > 0)) ^ (ax > ay)) == (f & 1) ? K2_RGB(5, 1, 1) : K2_RGB(3, 0, 1);
		return far > 4 ? K2_RGB(4, 1, 3) : f & 2 ? K2_RGB(5, 5, 3) : K2_RGB(5, 3, 4);
	}
	if (n < BURST)                          // rings that grow
	{
		if (far > 31)
			return 0;
		char	ring = (far + 32 - 4 * f) & 15;
		return ring < 4 ? K2_RGB(5, 5, 5) : ring < 7 ? K2_RGB(0, 5, 5) : ring < 9 ? K2_RGB(0, 2, 4) : 0;
	}
	if (n < SHOT)
	{
		static const char	outer[4] = {12, 21, 29, 31}, inner[4] = {0, 5, 15, 24};
		int		d = far + (int)pick(8) - 4;
		if (d > outer[f] || d < inner[f] || (f == 3 && pick(2)))
			return 0;
		return d < inner[f] + 5 ? K2_RGB(5, 5, 3) : d < inner[f] + 10 ? K2_RGB(5, 3, 0) : K2_RGB(3, 1, 0);
	}
	return far > 6 ? 0 : far > 3 ? K2_RGB(1, 4, 5) : K2_RGB(5, 5, 5);
}

static bool make_art(void)
{
	// One block for all of these: there can be only 32 blocks.
	unsigned	all = 0;
	for (char n = 0; n < ARTS; n++)
		all += (unsigned)art_size[n] * art_size[n];
	far_t		next = gfx_alloc(all);
	if (!next)
		return false;
	for (char n = 0; n < ARTS; n++)
	{
		int		size = art_size[n];
		art[n] = next;
		next += (unsigned)size * size;
		unsigned char *	at = K2_PTR(art[n]);
		for (int y = 1 - size; y < size; y += 2)
			for (int x = 1 - size; x < size; x += 2)
				*at++ = art_pixel(n, x, y);
	}

	// The ship in 16 directions: for each pixel, turn back to where it is in the art.
	ships = gfx_alloc(576ul * HEADINGS);
	shadows = gfx_alloc(576ul * HEADINGS);
	radar = gfx_alloc(4096);
	blip = gfx_alloc(64);
	if (!ships || !shadows || !radar || !blip)
		return false;
	unsigned char	*	at = K2_PTR(ships), * dark = K2_PTR(shadows);
	for (char h = 0; h < HEADINGS; h++)
	{
		int		s = SINE(h), c = COSINE(h);
		for (int y = -23; y < 24; y += 2)
		{
			int		u = -23 * c + y * s, v = y * c + 23 * s;
			for (int x = -23; x < 24; x += 2, u += 2 * c, v -= 2 * s)
			{
				int		ax = (u >> 9) + 8, ay = (v >> 9) + 8;
				char	p = ' ', color = 0;
				if (ax >= 0 && ax < 16 && ay >= 0 && ay < 16)
					p = ship_art[16 * ay + ax];
				switch (p)
				{
				case 'w': color = K2_RGB(5, 5, 5); break;
				case 'g': color = K2_RGB(3, 3, 4); break;
				case 'd': color = K2_RGB(1, 1, 2); break;
				case 'b': color = K2_RGB(0, 3, 5); break;
				case 'r': color = K2_RGB(5, 0, 0); break;
				case 'o': color = K2_RGB(5, 2, 0); break;
				case 'y': color = K2_RGB(5, 5, 1); break;
				}
				*at++ = color;
				*dark++ = color && ((x + y) & 2) ? K2_BLACK + 16 : 0;    // every other pixel
			}
		}
	}

	at = K2_PTR(blip);
	for (int y = -3; y < 5; y++)            // the player on the map: a diamond, outlined
		for (int x = -3; x < 5; x++)
		{
			int		d = abs(x) + abs(y);
			*at++ = d < 3 ? K2_RGB(5, 5, 0) : d < 5 && x < 4 && y < 4 ? 16 : 0;
		}
	return true;
}
