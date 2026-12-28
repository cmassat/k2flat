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
| Wi-Fi and TCP with a WizFi360 module, printing on a network printer | |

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

## Wi-Fi

For a K2 with a WizFi360 module. The module remembers one network and joins it at power-on,
so a program often only has to wait for the address.

```c
#include <k2.h>

int main(void)
{
    char ip[16];

    init_text();
    if (!init_wifi())
        printf("No reply from the Wi-Fi module\n");
    else if (wifi_address(ip, 10) ||                            // already on a network?
             (wifi_join("My network", "password", true) && wifi_address(ip, 10)))
        printf("Connected: %s\n", ip);
    else
        printf("Error %d: %s\n", wifi_error(), wifi_reply());

    for (;;)
        wait_frame();
}
```

| Call | What it does |
| --- | --- |
| `init_wifi()` | finds the module and ends an old connection. Call it first; it stays on the network |
| `wifi_join(name, password, save)` | joins a network. `save`: also at every power-on. `""` for no password |
| `wifi_leave(false)` | leaves the network until the next reset or power-on |
| `wifi_leave(true)` | leaves it, and stops joining at power-on. The password stays in the module |
| `wifi_reset()` | restarts the module, which then joins its saved network |
| `wifi_network(name)` | the network's name, to 33 bytes. `false`: not on one |
| `wifi_address(ip, seconds)` | the K2's address, to 16 bytes. Waits up to so many seconds for it |
| `tcp_open(host, port)` | connects to an address or a name |
| `tcp_send(data, length)` | sends bytes, any number from anywhere in memory |
| `tcp_close()` | ends the connection |

All but `tcp_close` return `false` if they fail. Then `wifi_error()` is one of these, and
`wifi_reply()` the module's last line:

| Error | | Meaning |
| --- | --- | --- |
| 1 | `K2_WIFI_TIMEOUT` | joining: the network did not answer |
| 2 | `K2_WIFI_PASSWORD` | joining: wrong password |
| 3 | `K2_WIFI_NOT_FOUND` | joining: no such network in range |
| 4 | `K2_WIFI_FAILED` | joining: anything else |
| 5 | `K2_WIFI_NO_REPLY` | the module does not answer |
| 6 | `K2_WIFI_REFUSED` | the module said `ERROR`, or nothing answers at that address |
| 7 | `K2_WIFI_BAD_NAME` | the name is empty, or something is too long |

- **They wait:** a join can take 40 seconds, `tcp_open` 25. Music stops meanwhile.
- **Sending only:** one connection at a time, and what comes back is thrown away.
- **No encryption:** others on the network can read what is sent.
- **2.4 GHz only,** and not networks that ask for a user name as well as a password.

## Printing

The K2 prints straight to a network printer, without a PC. The printer must know PCL and
listen on port 9100, as most office laser printers do. Printers that only do AirPrint
will not work.

```c
#include <k2.h>
#include <string.h>

#define ESC "\x1b"

static const char page[] =
    ESC "E"                                 // reset the printer
    ESC "(s1p36v0s3b4148T" "Hello World!\r\n\r\n"           // Univers, 36 point, bold
    ESC "(s0p12h0s0b4099T" "Printed by a Wildbits K2.\r\n"  // Courier, 12 per inch
    "\f"                                    // eject the page
    ESC "E";

int main(void)
{
    char ip[16];
    bool open = false;

    init_text();
    if (init_wifi() && wifi_address(ip, 10))
        for (char i = 0; i < 3 && !open; i++)               // a sleeping printer can miss one
            open = tcp_open("192.168.1.100", 9100);         // your printer's address
    if (open && tcp_send(page, strlen(page)))
        printf("Page sent\n");
    else
        printf("Error %d: %s\n", wifi_error(), wifi_reply());
    if (open)
        tcp_close();

    for (;;)
        wait_frame();
}
```

Plain text works too: end lines with `\r\n` and the page with `\f`. PCL adds commands that start
with ESC (`$1B`), such as these:

| Command | Effect |
| --- | --- |
| `ESC E` | reset |
| `ESC &l0O`, `ESC &l1O` | portrait, landscape |
| `ESC (s3B`, `ESC (s0B` | bold on, off |
| `ESC &d0D`, `ESC &d@` | underline on, off |
| `ESC &a8L` | left margin, in columns |

### The printer demo

`examples/printer` is a menu for all of this. It prints a page with text and a picture:

| Key | |
| --- | --- |
| J, L, F | join a network, leave it, leave and forget it |
| R, S | reset the module, show the status |
| A | enter the printer's address, `192.168.1.100` or `192.168.1.100:9100` |
| P | print the page |
| STOP | leave |

To start with your printer's address, change `PRINTER` at the top of `printer.c`.

### Printing the bitmap

A printer does not know the K2's palette, so `print_bitmap()` in the demo turns the picture
into black dots. Copy it into your own program:

1. The palette gives each colour a brightness: `(blue + 5 * green + 2 * red) / 8`.
2. Each pixel becomes 2 x 2 dots, and a 4 x 4 pattern of limits decides which are black.
   So greys become patterns, and colours print as greys.
3. Each row of 640 dots goes out as 80 bytes after `ESC *b80W`, at 150 dots per inch.

The picture is 4.3 x 3.2 inches, and the page about 41 KB. It took less than 30 seconds.

### If nothing prints

- **Error 6 at `tcp_open`:** check the printer's address, that it is on, and that port 9100
  ("raw" printing) is enabled in its settings.
- **The PC can print, the K2 cannot:** the router may keep Wi-Fi devices apart. On one mesh
  network, devices on the same band could not reach each other: it worked with the printer on
  5 GHz and the K2 on 2.4 GHz. A cable from the printer to the router should do as well.
- **It connects, but no page or odd characters come out:** the printer does not know PCL.

Printing, joining, leaving and resetting worked on a K2 on 2026-12-28, with a Brother
HL-L2460DW. Wrong passwords and unknown networks were tested in emulation only.

## A big program

`examples/newyear` is a tech demo with no files, from an idea by NormanY (see its `demo.txt`):

1. Text effects: letters that fly, colour bars, and a scroller with its reflection.
2. 192 sprites from the hardware's 128, in a swarm that changes its figure.
3. The Amiga's Boing ball. Its picture never changes: 16 palette colours turn it.
4. Shaded solids on two bitmaps in turn, with a ring of balls, and a K2 made of 110 sprites.
5. The last ten seconds of 2026, a ball of mirrors that comes down its tower, and a sign
   that turns to 2027. Line interrupt, two tile maps, a crowd of sprites, palette changes
   and four sound chips run together.

SPACE goes on to the next scene, STOP ends it and shows how many pictures each scene made. On
a K2 (2026-12-28) the text and the Boing ball ran at 60 pictures a second, the solids and all 192
sprites at about 30. The busiest loops are in assembly, in `fill.s`:

```sh
./build.sh examples/newyear/newyear.c examples/newyear/fill.s
```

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
