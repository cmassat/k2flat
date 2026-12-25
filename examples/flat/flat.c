// The whole screen drawn through ordinary pointers: a 320 x 480 picture, more than
// two banks long, scrolls behind sprites.
#include <k2.h>

#define ROWS	480

int main(void)
{
	init_text();
	puts("Drawing...");
	init_bitmap();

	unsigned char * picture = (unsigned char *)sram_alloc(320ul * ROWS);
	unsigned char * ball = (unsigned char *)gfx_alloc(32 * 32);
	if (!picture || !ball)
		return 1;

	unsigned char * p = picture;
	for (int y = 0; y < ROWS; y++)
	{
		int		band = y % 240;             // the lower half repeats the upper
		char	g = band / 40, tile = band >> 4;
		for (int x = 0; x < 320; x++)
			*p++ = (x >> 4 ^ tile) & 1 ? K2_RGB(x >> 6, g, 5 - g) : K2_RGB(0, g >> 1, 2);
	}

	for (int y = 0; y < 32; y++)
		for (int x = 0; x < 32; x++)
		{
			int dx = 2 * x - 31, dy = 2 * y - 31, lx = dx + 12, ly = dy + 12;
			int shade = 5 - (lx * lx + ly * ly) / 420;
			ball[32 * y + x] = dx * dx + dy * dy < 961 ? K2_RGB(5, shade < 0 ? 0 : shade, 0) : 0;
		}

	static int	bx[8], by[8], vx[8], vy[8];
	for (char i = 0; i < 8; i++)
	{
		bx[i] = 20 + 34 * i; by[i] = 10 + 23 * i;
		vx[i] = i & 1 ? 2 : -2; vy[i] = i & 2 ? 1 : 2;
		sprite_image(i, (far_t)ball, 32);
		sprite_show(i);
	}
	sprites_batch(true);

	for (int top = 0;; top = (top + 4) % 240)
	{
		for (char i = 0; i < 8; i++)
		{
			bx[i] += vx[i]; by[i] += vy[i];
			if (bx[i] < 0 || bx[i] > 288) { vx[i] = -vx[i]; bx[i] += vx[i]; }
			if (by[i] < 0 || by[i] > 208) { vy[i] = -vy[i]; by[i] += vy[i]; }
			sprite_move(i, bx[i], by[i]);
		}
		wait_frame();
		sprites_flush();
		far_copy(K2_BITMAP, (far_t)(picture + 320ul * top), K2_BITMAP_BYTES);
	}
}
