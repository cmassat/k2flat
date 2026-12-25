# Working on k2flat

- Read `README.md` for the memory map and limits. k2lib's 31 KB rules do not apply here.
- Test on the K2 through `./deploy.sh` (RAM over USB), then `tools/screen.sh` for text
  and `tools/shot.sh` for graphics. Do not ask for the SD card to be moved.
- Files that a test needs on the card go there with `../pollinator` (Wi-Fi).
- Run `tests/run.sh` after changing the library, `k2flat.scm` or the driver.
- `src/k2file.asm` and `src/fat/*.asm` assemble to the same bytes as k2lib's. Names go to
  it through `k2_low` in bank 0. After changing `src/fat/k2_write.c`, all of `tests/run.sh`
  must pass before it touches a real card, then `tests/cardtest.c` on the K2.
- `src/k2drv.asm` is a changed copy of k2lib's. Its line-interrupt list is still read
  from bank 0.
- Never write a local array with one initializer (`{0}`, `""`): Calypsi miscompiles it.
- Every write to a sound chip goes through `k2_chip_write`: an inline `far_poke` is too fast
  for the OPL3 and the MIDI synth, and the emulator does not notice.
- `deploy.sh` loads through `tools/upload.py`, one debug session. Any other FoenixMgr command
  that ends in a reset (`--dump` without `--stop`, `--boot`) starts the program in RAM again.
- Do not check a struct's size or offsets with `_Static_assert`: Calypsi 5.19 works them out
  there as if members were aligned to 4 bytes, but its code packs them. Check at run time,
  as `tests/linetest.c` does.
- The line interrupt owns `$D8-$DD` in bank 0. `$E0-$E7` are driver arguments, `$E8-$FC`
  the SD card and MP3 modules'.
