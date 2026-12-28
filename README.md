# k2flat

Flat-memory C for the Wildbits / Foenix **F256K2 (Core2x, 65816)**, with the
[Calypsi](https://github.com/hth313/Calypsi-tool-chains) compiler. It has the same
calls as k2lib, but every C pointer is a full address: code, variables, SRAM, graphics
and I/O registers are all reached directly, and the compiler generates 16-bit 65816 code.

```c
#include <k2.h>

int main(void)
{
	init_bitmap();
	unsigned char * pixels = K2_PTR(K2_BITMAP);
	pixels[320 * 100ul + 160] = K2_RED;

	char * song = (char *)sram_alloc(200000ul);     // an ordinary pointer
	K2_REG(0xf0100d) = 255;                         // a register
	...
```

## Build and run

Needs 64tass, Python 3 and Calypsi 5.19 (in `../toolchains`, or set `CALYPSI`).

```sh
./build.sh mygame/main.c mygame/level.c     # build/main.pgz and build/main.map
./deploy.sh main                            # into the K2's RAM over USB, no SD card
tools/screen.sh                             # print the K2's text screen here
tools/shot.sh shot.jpg                      # photograph its monitor
./deploy.sh --flash                         # then power-cycle: BASIC again
tests/run.sh                                # all tests, in k2lib's emulator (-O2: only those)
```

## What is there

| Ported, same names as k2lib | |
| --- | --- |
| Text, `printf`, frame counter | |
| Flat memory, `sram_alloc`, `gfx_alloc`, `malloc` | |
| Bitmap, palette, off-screen images | |
| Sprites, crowds, tile maps, line interrupt | |
| SD card: files, folders, writing, pictures | |
| Keyboards, mouse, joysticks | |
| MP3 and WAV, PSG, SID, MIDI, OPL3, VGM songs | |
| Wi-Fi and TCP, for a WizFi360 module | |

`init_native_mode()` and `init_flat_mem()` do nothing: both are on before `main()`.

## SD card

```c
char * level = (char *)sram_alloc(200000ul);
if (init_sd() && load_file("LEVEL1.DAT", (far_t)level, 200000ul))
	...                                     // file_size() bytes at level
```

FAT32, one file at a time, with the same calls and error numbers as k2lib. A card in a
real K2 (2026-12-25) read about 230 KB and wrote about 135 KB a second.

`init_sd()` puts a module at `$C000-$DB5B` in bank 0. Programs that do not call it do
not contain it. `tests/cardtest.c` tests the card in a real K2 and leaves its files alone;
it needs any `.k2p` picture on it as `K2FLAT.K2P`:

```sh
python3 ../pollinator/tools/send.py K2_ADDRESS picture.k2p --name K2FLAT.K2P
```

## Picture examples

`examples/sprites`, `tiles` and `snapshot` need no files. The others read pictures from the
card's root folder:

| Example | Files | Made by |
| --- | --- | --- |
| `beach` | `BEACH.RAW`, `FOREST` | `python3 tests/mkscreens.py FOLDER` |
| `twopics` | `SCREENS.RAW` | the same |
| `picture` | `TESTCARD.K2P` | see the top of `picture.c` |

`tests/run.sh` leaves all four in `build/card` and `build/card/plain`. Send them with
Pollinator, as above.

## Input

The same calls as k2lib: `init_input()` once, `input_update()` once a frame, then
`key_get()`, `key_down()`, `mouse_x()`, `joy_state()` and so on. A PS/2 keyboard is
listened to from the sixth update on. `examples/input` shows every key, both joysticks and
the mouse; `examples/files` is a file browser.

`tools/keys.py` presses keys on a running K2 over USB, for tests without hands:

```sh
tools/keys.py text 'hello'      # as the built-in keyboard; "all" presses every key
tools/keys.py ps2 1c f0 1c      # bytes from a PS/2 keyboard: A, pressed and let go
```

## Sound

The same calls as k2lib, from `init_mp3()` to `vgm_play()`; songs are made with the tools
in k2lib. `init_mp3()` puts a module at `$0200-$0FFF` in bank 0, and needs `init_sd()`.

Do not write to the OPL3 or MIDI registers with `far_poke`: here it is a single store, and
several in a row are too fast for those chips. `opl_write` and `midi_send` keep the time.

### Stereo and mono

The SID, PSG and OPL3 start in stereo. `sid_stereo(false)`, `psg_stereo(false)` and
`opl_stereo(false)` make them mono: everything in both speakers. `true` goes back.

| Chip | Where a voice is heard in stereo |
| --- | --- |
| SID | voices 0-2 left, 3-5 right: that is how it is wired |
| PSG | `psg_side(voice, K2_LEFT)`, `K2_RIGHT` or `K2_BOTH`, the default |
| OPL3 | `opl_side(voice, K2_LEFT)`, the same |
| MIDI | `midi_control(channel, 10, value)`: 0 left, 64 middle, 127 right |

A VGM song sets the OPL3's sides itself. `examples/stereo` tries every chip and side.

## Line interrupt

`line_write()`, `line_end()` and `lines_show()`, as in k2lib, but the list and its data can
be in any bank. Both are read while the screen is drawn, so keep them `static` or in
`sram_alloc` memory.

## Wi-Fi and printing

The same calls as k2lib: `init_wifi()`, `wifi_join()`, `wifi_leave()`, `wifi_reset()`, `tcp_open()`,
`tcp_send()`, `tcp_close()`. Its README explains them. Here `tcp_send` takes any length, from
anywhere in memory:

```c
if (init_wifi() && wifi_address(ip, 10) && tcp_open("192.168.1.100", 9100))
	tcp_send(document, 200000ul);           // from sram_alloc
```

`examples/printer` is a menu to join and leave networks. It prints a page with text and a
picture on a printer that knows PCL and listens on port 9100. Printing, joining,
leaving and resetting all worked on a K2 (2026-12-28).

## A big program

`examples/world` is a game, Isles, that needs flat memory: a world of 512 x 512 tiles in one
256 KB block, with 7,500 gems and drones in it, all read through ordinary pointers. It
scrolls in every direction at 60 frames a second. It makes everything itself and needs no
files. Useful parts for other games:

- `land.h`: a tile map used as a ring, so that a world of any size scrolls smoothly.
- `award.h` and `alien.h`: short scenes with figures, a bitmap behind them and confetti or fires.
- `show_things()` in `world.c`: draws only what is near, out of thousands.

What made it fast enough: `__near` for small busy tables, things sorted so that neighbours
in the world are neighbours in memory, and small jobs spread over several frames.

## Memory

| Address | Use |
| --- | --- |
| `$000100-$0001FF` | direct page: Calypsi's registers |
| `$001000-$001FFF` | stack |
| `$002000-$003FFF` | driver and font |
| `$004000-$00BFFF` | startup and driver calls; mostly free |
| `$00C000-$00DB5B` | SD card module, after `init_sd()` |
| `$000200-$000FFF` | MP3 module, after `init_mp3()` |
| `$012000-$03FFFF` | **code and constants, 184 KB** |
| `$040000-$052BFF` | bitmap |
| `$052C00-$0FFFFF` | `gfx_alloc`, 692 KB |
| `$100000-$107FFF` | text screen |
| `$108000-$10AFFF` | `__near` data: crowds, and your own (see `AGENTS.md`) |
| `$10B000-$17FFFF` | **variables and `malloc`, 468 KB** |
| `$180000-$1FFFFF` | `sram_alloc`, 512 KB |

The map is in `k2flat.scm`. `sram_alloc`'s range is in `src/k2_sram.c`.

## Limits

- One *declared* array is at most 65,535 bytes, and so is one `malloc`. Use
  `sram_alloc` for more. Calypsi's option to lift this makes `size_t` 32 bits, and its
  C library is not built that way.
- `int` is 16 bits: index large blocks with `unsigned long`, and write `320 * 100ul`.
- **Calypsi bug:** a local array with exactly one initializer, such as
  `char name[32] = {0};` or `= ""`, gets only its first element set (5.10 and 5.19).
  `build.sh` refuses it. `{}`, `{0, 0}` and `static` are right.
- `printf` has no `%f` or `%lld` unless you build with `K2_PRINTF=float`.
- Code cannot run across a bank boundary. `k2flat.scm` keeps every function inside one
  bank, and `tools/checkmap.py` checks that.
- Calypsi 5.19's license allows personal, educational and commercial use, including the
  programs you make with it. Read its `LICENSE` for the version that you have.
- Programs also start from the SD card, from SuperBASIC: `/- name.pgz`. Tested on a K2 with
  a 174 KB program in three banks.
