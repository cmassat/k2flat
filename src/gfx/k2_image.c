#include "k2_internal.h"

// The entire file is pixel data, starting at byte zero.
static Bitmap read_image(void)
{
	unsigned long bytes = file_size();
	if (bytes != 64000ul && bytes != K2_BITMAP_BYTES)
	{
		k2_load_error = K2_FILE_NOT_PICTURE;
		return 0;
	}

	Bitmap image = sram_alloc(bytes);
	if (!image)
	{
		k2_load_error = K2_FILE_NO_MEMORY;
		return 0;
	}
	if (read_file_far(image, bytes) != bytes)
	{
		char err = file_error();
		bitmap_free(image);
		k2_load_error = err ? err : K2_FILE_READ_ERROR;
		return 0;
	}
	return image;
}

bool bitmap_load(Bitmap * out, const char * name)
{
	if (!out)
		return false;
	*out = 0;
	if (!open_file(name))
		return false;
	*out = read_image();
	close_file();
	return *out != 0;
}

// Made by k2lib/tools/mkpic.py: 256 colours, then the pixels.
#define PICTURE_SIZE	(1024ul + K2_BITMAP_BYTES)

bool load_picture(const char * name)
{
	if (!open_file(name))
		return false;
	bool	ok = false;
	if (file_size() != PICTURE_SIZE)
		k2_load_error = K2_FILE_NOT_PICTURE;
	else
	{
		char	first[4];               // B, G, R, 0
		if (read_file(first, 4) == 4)
		{
			set_palette(0, first[2], first[1], first[0]);
			ok = read_file_far(VKY_CLUT0 + 4, 1020) == 1020 &&
				read_file_far(K2_BITMAP, file_size() - 1024) == K2_BITMAP_BYTES;
		}
	}
	close_file();
	return ok;
}
