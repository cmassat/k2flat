// k2flat -- F256K2 (Core2x, 65816) library for flat C with Calypsi. See README.md.
// The calls are k2lib's. The difference is that every C pointer is a full
// address, so code, data and hardware can be anywhere and used directly.
#ifndef K2_H
#define K2_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long far_t;        // an address as a number, as in k2lib

// The same address as a pointer: K2_PTR(K2_BITMAP)[320 * 5ul + 7] = K2_RED;
#define K2_PTR(at)		((unsigned char *)(far_t)(at))
#define K2_REG(at)		(*(volatile unsigned char *)(far_t)(at))    // $F0xxxx

enum K2Color
{
	K2_BLACK, K2_CYAN, K2_ORANGE, K2_WHITE, K2_RED,
	K2_GREEN, K2_YELLOW, K2_BLUE, K2_GREY, K2_NAVY
};

// Native mode and flat memory are on before main(). These two are here for
// programs written for k2lib, and do nothing.
#define init_native_mode()	((void)0)
#define init_flat_mem()		((void)0)
void init_text(void);               // 80 x 60 text screen, cleared

// Flat memory. Pointers do all of this as well; far_copy and far_fill are the
// fast way for more than a few bytes. If the two overlap, dst must be below src.
void far_copy(far_t dst, far_t src, unsigned long len);
void far_fill(far_t dst, char value, unsigned long len);
void far_read(void * dst, far_t src, unsigned len);
void far_write(far_t dst, const void * src, unsigned len);
#define far_peek(at)		K2_REG(at)
#define far_poke(at, value)	((void)(K2_REG(at) = (unsigned char)(value)))

// Blocks of any size: up to 32 live ones, uninitialized. 0 on failure. Unlike
// malloc, a block may be larger than 64 KB: char * p = (char *)sram_alloc(200000ul);
far_t sram_alloc(unsigned long bytes);
// Sprite, tile and map storage. Rounded up to 64 bytes. Same 32-block limit.
far_t gfx_alloc(unsigned long bytes);
void sram_free(far_t block);        // ignores 0 and unknown addresses

// I/O registers by their documented $C000-$DFFF address and I/O page (0-7).
#define K2_IO(page, addr)	(0xf00000ul + (((page) & 7ul) << 13) + ((addr) & 0x1ffful))
#define io_read(page, addr)			far_peek(K2_IO(page, addr))
#define io_write(page, addr, value)	far_poke(K2_IO(page, addr), value)

// Text. Needs init_text().
void text_char(char c);
void text_print(const char * str);
void text_goto(char x, char y);
void text_color(char fg, char bg);
void text_clear(void);

// 60 Hz frame counter.
unsigned frame_count(void);
void wait_frame(void);

// Bitmap graphics: 320 x 240, one byte per pixel, 256 colours. (0,0) is the top
// left; some monitors hide about 8 pixels at the edges. Everything is clipped.
// Colours 0-9 are the K2Color names; the rest are K2_RGB() and K2_GRAY().
#define K2_BITMAP	0x040000ul      // pixels, to $052BFF
#define K2_WIDTH	320
#define K2_HEIGHT	240
#define K2_BITMAP_BYTES 76800ul
#define K2_RGB(r, g, b)	((char)(16 + 36 * (r) + 6 * (g) + (b)))    // each 0-5
#define K2_GRAY(n)		((char)(232 + (n)))                     // 0-23

void init_bitmap(void);             // standard colours, black screen
void show_bitmap(void);             // switch to the bitmap, contents kept
void show_text(void);               // back to text, contents kept

void set_palette(char color, char r, char g, char b);
void bitmap_clear(char color);
void bitmap_pixel(int x, int y, char color);
char bitmap_get(int x, int y);      // 0 outside the screen
void bitmap_line(int x0, int y0, int x1, int y1, char color);
void bitmap_box(int x, int y, int w, int h, char color);    // filled
void bitmap_frame(int x, int y, int w, int h, char color);  // outline

// Off-screen storage for pixels only. Save before restoring. The copy calls
// return false for an invalid or undersized block. Use after init_bitmap().
far_t bitmap_alloc(void);           // 0 on failure
bool bitmap_save(far_t block);
bool bitmap_restore(far_t block);
void bitmap_free(far_t block);

// Picture made by k2lib/tools/mkpic.py. It replaces the colours as well.
bool load_picture(const char * name);

// An image of 320 x 200 or 320 x 240 pixels in a sram_alloc block of that size.
// bitmap_load reads a file of raw pixels, no header or palette, after init_sd(). It
// is output only: free an existing image before using the variable again. Failure
// gives 0 and sets file_error().
typedef far_t Bitmap;
bool bitmap_load(Bitmap * out, const char * name);
char bitmap_get_pixel(Bitmap image, int x, int y);  // 0 outside the image
bool bitmap_set_pixel(Bitmap image, int x, int y, char color);
bool bitmap_display(Bitmap image);  // after init_bitmap(), centered vertically

// Sprites: 0 to 127, square, 8, 16, 24 or 32 pixels wide, over the bitmap and in
// the same coordinates. Pixels are one byte each, row by row, in the bitmap's
// colours; 0 is see-through. Allocate pixels with gfx_alloc(size * size).
void sprite_image(char n, far_t pixels, char size);
void sprite_move(char n, int x, int y);     // top left; may be off the screen
void sprite_flip(char n, bool across, bool down);   // mirror left-right, top-bottom
void sprite_show(char n);
void sprite_hide(char n);
bool sprites_touch(char a, char b);         // both shown, and squares overlap
// While on, the calls above only take notes, and sprites_flush() shows them all at
// once: faster for many sprites, and the game can move them at any time.
void sprites_batch(bool on);
void sprites_flush(void);                    // right after wait_frame()

// Tile maps: 0 is in front of 1, both are in front of the bitmap and behind the
// sprites. Tiles are 8 x 8 pixels, 64 bytes each, colour 0 see-through, 256 to a
// set. A map is w x h cells (at least 40 x 30, at most 255 each way) of two
// bytes: tile + 256 * set. Use gfx_alloc for tiles and maps. Hardware reads
// two bytes before cells, so allocate 2ul * w * h + 2 and pass cells + 2.
void tile_set(char set, far_t pixels);      // set 0-7
void tilemap_show(char map, far_t cells, int w, int h);     // map 0 or 1
void tilemap_hide(char map);
void tilemap_fill(char map, unsigned cell);
void tilemap_put(char map, int x, int y, unsigned cell);
unsigned tilemap_get(char map, int x, int y);   // 0 outside the map
// The map pixel for the top left of the screen: 0 to 8 * w - 320, 8 * h - 240.
void tilemap_scroll(char map, int x, int y);

// SD card files: FAT32, one file at a time, in the current folder.
// Long names work, up to 52 characters; case is ignored.
enum K2FileError
{
	K2_FILE_OK,
	K2_FILE_NO_CARD_DATA,       // sector 0 could not be read
	K2_FILE_NO_VOLUME_DATA,     // the volume's first sector could not be read
	K2_FILE_NOT_FAT32,
	K2_FILE_NOT_FOUND = 5,
	K2_FILE_READ_ERROR,
	K2_FILE_TOO_BIG,
	K2_FILE_NOT_OPEN,
	K2_FILE_NOT_PICTURE,        // unsupported picture format or size
	K2_FILE_WRITE_ERROR,
	K2_FILE_CARD_FULL,
	K2_FILE_BAD_NAME,           // not a name that a file can have
	K2_FILE_LOCKED,             // read-only, or a folder
	K2_FILE_BUSY,               // finish_file() must come first
	K2_FILE_NO_MEMORY,          // no SRAM block for the image
	K2_FILE_CARD = 0x10         // plus the step (1-9) the card stopped at
};

bool init_sd(void);                 // copies the file module to $C000 in bank 0
bool open_file(const char * name);  // closes the file already open, if any
unsigned read_file(void * dst, unsigned len);
unsigned long read_file_far(far_t dst, unsigned long len);
void close_file(void);
unsigned long file_size(void);      // of the last file opened
char file_error(void);              // K2FileError of the last failure
// Whole file to flat RAM. Nothing is written if it is larger than max.
bool load_file(const char * name, far_t dst, unsigned long max);

// Folders. Files are opened and written in the current one, at first the main folder.
// These calls close the open file, and end MP3 music.
typedef struct K2DirEntry           // 64 bytes
{
	char			name[53];       // cut short if it is longer
	char			length;
	char			attr;           // K2_DIR_... bits
	char			reserved;
	unsigned long	size, cluster;
} K2DirEntry;

enum K2DirAttr
{
	K2_DIR_READ_ONLY = 0x01, K2_DIR_HIDDEN = 0x02, K2_DIR_SYSTEM = 0x04, K2_DIR_FOLDER = 0x10
};

bool change_dir(const char * path); // "MUSIC", "..", "/", "/MUSIC/LOUD". Fails: stays
// The current folder's entries, as K2DirEntry, to flat RAM. Returns how many; for 0,
// ask file_error() whether it is empty. Nothing is written if they need more than max.
unsigned load_dir(far_t dst, unsigned long max);

// Writing. Closes the open file and ends MP3 music, too. A file appears, or replaces
// the old one of its name, only when finish_file() returns true; until then, no other
// file can be opened.
bool save_file(const char * name, far_t src, unsigned long len);    // all in one call
bool create_file(const char * name);
bool write_file(const void * src, unsigned len);
bool write_file_far(far_t src, unsigned long len);
bool finish_file(void);             // call it after a failed write as well
bool delete_file(const char * name);    // not a folder

// Built-in keyboard, PS/2 keyboard (US layout) and joysticks; both keyboards
// work at once. Call input_update() once per frame. Needs core
// 02020112 or newer.
void init_input(void);
void input_update(void);

// Next key typed, or 0: ASCII with Shift, Caps Lock and Ctrl applied (Ctrl-A
// is 1), or one of these. Keys do not repeat; use key_down() for that.
char key_get(void);
enum K2KeyCode
{
	K2_CH_BACKSPACE = 8, K2_CH_TAB = 9, K2_CH_RETURN = 13, K2_CH_STOP = 27,
	K2_CH_DELETE = 127,
	K2_CH_UP = 0x80, K2_CH_DOWN, K2_CH_LEFT, K2_CH_RIGHT, K2_CH_HOME,
	K2_CH_F1, K2_CH_F2, K2_CH_F3, K2_CH_F4,     // even ones with Shift
	K2_CH_F5, K2_CH_F6, K2_CH_F7, K2_CH_F8
};

// Is a key held right now? For games. Several can be held at once.
bool key_down(char key);
enum K2Key
{
	K2_KEY_DELETE, K2_KEY_RETURN, K2_KEY_LEFT, K2_KEY_F7,
	K2_KEY_F1, K2_KEY_F3, K2_KEY_F5, K2_KEY_UP,
	K2_KEY_3, K2_KEY_W, K2_KEY_A, K2_KEY_4,
	K2_KEY_Z, K2_KEY_S, K2_KEY_E, K2_KEY_LSHIFT,
	K2_KEY_5, K2_KEY_R, K2_KEY_D, K2_KEY_6,
	K2_KEY_C, K2_KEY_F, K2_KEY_T, K2_KEY_X,
	K2_KEY_7, K2_KEY_Y, K2_KEY_G, K2_KEY_8,
	K2_KEY_B, K2_KEY_H, K2_KEY_U, K2_KEY_V,
	K2_KEY_9, K2_KEY_I, K2_KEY_J, K2_KEY_0,
	K2_KEY_M, K2_KEY_K, K2_KEY_O, K2_KEY_N,
	K2_KEY_MINUS, K2_KEY_P, K2_KEY_L, K2_KEY_CAPS,
	K2_KEY_PERIOD, K2_KEY_SEMICOLON, K2_KEY_LBRACKET, K2_KEY_COMMA,
	K2_KEY_EQUALS, K2_KEY_RBRACKET, K2_KEY_QUOTE, K2_KEY_HOME,
	K2_KEY_RSHIFT, K2_KEY_ALT, K2_KEY_TAB, K2_KEY_SLASH,
	K2_KEY_1, K2_KEY_BACKSPACE, K2_KEY_CTRL, K2_KEY_2,
	K2_KEY_SPACE, K2_KEY_FOENIX, K2_KEY_Q, K2_KEY_STOP,
	K2_KEY_DOWN, K2_KEY_RIGHT,
	// PS/2 keyboard only
	K2_KEY_BACKSLASH, K2_KEY_GRAVE,
	K2_KEY_F2, K2_KEY_F4, K2_KEY_F6, K2_KEY_F8,
	K2_KEY_COUNT
};

// Joystick port 0 or 1 as of the last input_update(); a set bit is pressed.
char joy_state(char port);
enum K2Joy
{
	K2_JOY_UP = 1, K2_JOY_DOWN = 2, K2_JOY_LEFT = 4, K2_JOY_RIGHT = 8,
	K2_JOY_BUTTON0 = 16, K2_JOY_BUTTON1 = 32, K2_JOY_BUTTON2 = 64
};

// PS/2 mouse, alone or on a Y cable with a PS/2 keyboard. Needs init_input() and
// input_update() once per frame, which also moves the pointer. Positions are in
// bitmap coordinates, 0-319 and 0-239. A text character is 4 x 4 of those.
void mouse_show(bool on);           // the pointer, an arrow
bool mouse_found(void);             // from about 12 frames after init_input()
void mouse_move(int x, int y);
int mouse_x(void);
int mouse_y(void);
bool mouse_down(char button);       // held
bool mouse_clicked(char button);    // pressed since the input_update() before
enum K2Mouse
{
	K2_MOUSE_LEFT = 1, K2_MOUSE_RIGHT = 2, K2_MOUSE_MIDDLE = 4
};

// Restart the K2, for leaving a program. Does not return.
void k2_reset(void);
void k2_halt(void);

// Formatted output, cut off after 511 characters per call.
void k2_printf(const char * fmt, ...);
void k2_puts(const char * str);
#define printf	k2_printf
#define puts	k2_puts
#define putchar	text_char

#endif
