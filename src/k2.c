// The core: flat memory, text, time. See k2_*.c for the rest.
#include "k2_internal.h"

void drv_init_text(void);
void drv_fill(void);
void drv_char(void);
void drv_string(void);
void drv_goto(void);
void drv_color(void);
void drv_clear(void);
void drv_frames(void);
void drv_wait(void);
void drv_move(void);

void far_copy(far_t dst, far_t src, unsigned long len)
{
	while (len)
	{
		// As far as the nearer bank end: mvn wraps there. All counts are one
		// less than the length, so that a whole bank fits in 16 bits.
		unsigned	to = (unsigned)dst, from = (unsigned)src;
		unsigned	last = ~(to > from ? to : from);
		if (len - 1 < last)
			last = (unsigned)(len - 1);

		arg_far(0, dst);
		arg_far(3, src);
		ARG16(6) = last;
		drv_move();

		unsigned long	done = (unsigned long)last + 1;
		dst += done;
		src += done;
		len -= done;
	}
}

void far_fill(far_t dst, char value, unsigned long len)
{
	while (len)
	{
		unsigned	part = len > 0x8000ul ? 0x8000u : (unsigned)len;
		arg_far(0, dst);
		ARG8(3) = value;
		ARG16(5) = part;
		drv_fill();
		dst += part;
		len -= part;
	}
}

void far_read(void * dst, far_t src, unsigned len)			{ far_copy((far_t)dst, src, len); }
void far_write(far_t dst, const void * src, unsigned len)	{ far_copy(dst, (far_t)src, len); }

void init_text(void)	{ drv_init_text(); }
void text_clear(void)	{ drv_clear(); }
void wait_frame(void)	{ drv_wait(); }

void text_char(char c)
{
	ARG8(0) = c;
	drv_char();
}

void text_print(const char * str)
{
	arg_far(0, (far_t)str);
	drv_string();
}

void text_goto(char x, char y)
{
	ARG8(0) = x;
	ARG8(1) = y;
	drv_goto();
}

void text_color(char fg, char bg)
{
	ARG8(0) = fg;
	ARG8(1) = bg;
	drv_color();
}

unsigned frame_count(void)
{
	drv_frames();
	return ARG16(0);
}

void drv_poke(void);

void k2_chip_write(far_t at, char value)
{
	arg_far(0, at);
	ARG8(3) = value;
	drv_poke();
}

#define CODEC		0xf01620ul

void k2_codec_open(void)
{
	far_poke(CODEC, 0x1f);
	far_poke(CODEC + 1, 0x2a);
	far_poke(CODEC + 2, 1);
	for (unsigned i = 0; i < 2000 && (far_peek(CODEC + 2) & 1); i++)
		;
}

void k2_sys1(char bit, bool on)
{
	char	now = far_peek(SYS1);
	far_poke(SYS1, on ? now | bit : now & ~bit);
}

void k2_reset(void)
{
	far_poke(VKY_MEMTEXT, 0);       // these two outlive a reset
	far_poke(VKY_CTRL1, 0);
	far_poke(VKY_CTRL0, 0x01);
	far_poke(0xf016a2ul, 0xde);
	far_poke(0xf016a3ul, 0xad);
	far_poke(0xf016a0ul, 0x80);
	far_poke(0xf016a0ul, 0);
	k2_halt();
}

void k2_printf(const char * fmt, ...)
{
	static char	buffer[512];
	va_list		args;
	va_start(args, fmt);
	vsnprintf(buffer, sizeof(buffer), fmt, args);
	va_end(args);
	text_print(buffer);
}

void k2_puts(const char * str)
{
	text_print(str);
	text_char('\n');
}
