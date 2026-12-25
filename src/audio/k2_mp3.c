// MP3 and WAV on the VS1053b, through the driver in src/audio.
#include "k2_internal.h"

extern const char k2_mp3_module[], k2_mp3_module_end[];

void mp3_call_init(void);           // glue.s
void mp3_call_start(void);
void mp3_call_update(void);
void mp3_call_stop(void);

static bool	k2_mp3_loaded;      // the jump table at $0200 exists
static char	k2_mp3_status;

bool init_mp3(void)
{
	if (!k2_sd_loaded)
		return false;
	far_copy(0x0200ul, (far_t)k2_mp3_module, (far_t)k2_mp3_module_end - (far_t)k2_mp3_module);
	k2_mp3_loaded = true;
	mp3_call_init();
	k2_mp3_status = ARG8(1);
	return k2_mp3_status == 0;
}

bool stream_mp3(const char * name)
{
	if (!k2_mp3_loaded)
		return false;
	stop_mp3();
	if (!open_file(name))
		return false;
	mp3_call_start();
	k2_mp3_status = ARG8(1);
	return ARG8(0) != 0;
}

bool mp3_update(void)
{
	if (!k2_mp3_loaded)
		return false;
	mp3_call_update();
	k2_mp3_status = ARG8(1);
	return ARG8(0) != 0;
}

void stop_mp3(void)
{
	if (!k2_mp3_loaded)
		return;
	mp3_call_stop();
	k2_mp3_status = ARG8(1);
}

char mp3_error(void)
{
	return k2_mp3_status;
}
