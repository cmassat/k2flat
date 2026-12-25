// The SD card of a real K2. Needs K2FLAT.K2P on it: send any .k2p picture with
// Pollinator. Safe for a card in use: it writes only names that are not there yet,
// deletes them again, and checks that the rest of the folder is as it was.
#include <k2.h>

#define ONE		"K2FLAT 1.TMP"
#define TWO		"A long k2flat test name.tmp"
#define MOST	512

static int	failed;

static void check(const char * name, bool ok)
{
	printf("%s %s %d\n", ok ? "ok  " : "BAD ", name, file_error());
	failed += !ok;
}

static unsigned crc16(const char * p, unsigned long n)
{
	static unsigned	table[256];
	unsigned		crc = 0xffff;
	if (!table[1])
		for (unsigned i = 0; i < 256; i++)
		{
			unsigned	c = i << 8;
			for (char b = 0; b < 8; b++)
				c = c & 0x8000 ? c << 1 ^ 0x1021 : c << 1;
			table[i] = c;
		}
	while (n--)
		crc = crc << 8 ^ table[(crc >> 8 ^ *p++) & 0xff];
	return crc;
}

static bool there(const char * name)
{
	bool	yes = open_file(name);
	close_file();
	return yes;
}

static bool same(const char * name, const char * want, char * room, unsigned long size)
{
	if (!load_file(name, (far_t)room, 300000ul) || file_size() != size)
		return false;
	for (unsigned long i = 0; i < size; i++)
		if (room[i] != want[i])
			return false;
	return true;
}

int main(void)
{
	init_text();
	if (!init_sd())
	{
		printf("BAD card: %02x\n", file_error());
		return 1;
	}
	char		*	data = (char *)sram_alloc(200000ul), * back = (char *)sram_alloc(300000ul);
	K2DirEntry	*	before = (K2DirEntry *)gfx_alloc(MOST * 64ul), * after = (K2DirEntry *)gfx_alloc(MOST * 64ul);
	if (!data || !back || !before || !after)
	{
		puts("BAD memory");
		return 1;
	}
	if (there(ONE) || there(TWO))
	{
		puts("BAD the test's own files are already on the card");
		return 1;
	}
	unsigned	count = load_dir((far_t)before, MOST * 64ul);
	check("folder", count != 0);

	unsigned	f = frame_count();
	bool		ok = load_file("K2FLAT.K2P", (far_t)back, 300000ul);
	f = frame_count() - f;
	printf("K2FLAT.K2P %lu bytes, crc %04x, %u frames\n", file_size(), ok ? crc16(back, file_size()) : 0, f);
	check("load", ok);

	for (unsigned long i = 0; i < 200000ul; i++)
		data[i] = i ^ i >> 7 ^ i >> 15;
	f = frame_count();
	ok = save_file(ONE, (far_t)data, 200000ul);
	printf("200000 bytes written in %u frames\n", frame_count() - f);
	check("save", ok);
	check("read back", same(ONE, data, back, 200000ul));
	check("replace, shorter", save_file(ONE, (far_t)data + 5, 700) && same(ONE, data + 5, back, 700));
	ok = create_file(TWO);
	unsigned long	n = 0;
	for (unsigned i = 1; i < 60; i++)
	{
		ok = write_file(data + n, 13 * i) && ok;
		n += 13 * i;
	}
	check("long name, in pieces", finish_file() && ok && same(TWO, data, back, n));
	check("delete", delete_file(ONE) && delete_file(TWO) && !there(ONE) && !there(TWO));
	check("not found", file_error() == K2_FILE_NOT_FOUND);

	unsigned	now = load_dir((far_t)after, MOST * 64ul);
	check("other files as before", now == count && !memcmp(before, after, count * 64));
	init_bitmap();
	ok = load_picture("K2FLAT.K2P");
	for (unsigned i = 0; ok && i < 480; i++)        // 8 s, to look at it
		wait_frame();
	show_text();
	check("picture", ok);
	if (failed)
		printf("CARDTEST FAILED: %d\n", failed);
	else
		puts("CARDTEST PASSED");
	return 0;
}
