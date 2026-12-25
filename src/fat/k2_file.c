// SD card files, through the FAT32 driver in src/fat.
#include "k2_internal.h"

#define NAME_MAX	52

extern const char k2_file_module[], k2_file_module_end[];
extern char k2_low[64];

void sd_start(void);
void sd_open(void);
void sd_read(void);
void sd_close(void);
void sd_info(void);

bool		k2_sd_loaded;
char		k2_load_error;
bool		k2_writing;

bool init_sd(void)
{
	k2_load_error = 0;
	k2_writing = false;
	far_copy(0xc000ul, (far_t)k2_file_module, (far_t)k2_file_module_end - (far_t)k2_file_module);
	k2_sd_loaded = true;
	sd_start();
	return ARG8(0) == 0;
}

bool open_file(const char * name)
{
	k2_load_error = k2_writing ? K2_FILE_BUSY : 0;
	if (!k2_sd_loaded || k2_writing)
		return false;
	// A name that is too long stays too long, for the module to refuse
	char	n = 0;
	while (n <= NAME_MAX && name[n])
	{
		k2_low[n] = name[n];
		n++;
	}
	k2_low[n] = 0;
	ARG16(0) = (unsigned)(far_t)k2_low;
	sd_open();
	return ARG8(0) == 0;
}

unsigned long read_file_far(far_t dst, unsigned long len)
{
	if (!k2_sd_loaded)
		return 0;
	if (len > 0xfffffful)
		len = 0xfffffful;
	k2_load_error = 0;
	arg_far(0, dst);
	arg_far(3, len);
	sd_read();
	return ARG16(3) | (unsigned long)ARG8(5) << 16;
}

unsigned read_file(void * dst, unsigned len)
{
	return (unsigned)read_file_far((far_t)dst, len);
}

void close_file(void)
{
	if (k2_sd_loaded)
		sd_close();
}

unsigned long file_size(void)
{
	if (!k2_sd_loaded)
		return 0;
	sd_info();
	return ARG32(0);
}

char file_error(void)
{
	if (!k2_sd_loaded)
		return K2_FILE_NOT_OPEN;
	if (k2_load_error)
		return k2_load_error;
	sd_info();
	return ARG8(4);
}

bool load_file(const char * name, far_t dst, unsigned long max)
{
	if (!open_file(name))
		return false;
	unsigned long	size = file_size();
	bool			ok = false;
	if (size > max || size > 0xfffffful)
		k2_load_error = K2_FILE_TOO_BIG;
	else
		ok = read_file_far(dst, size) == size;
	close_file();
	return ok;
}
