; Between Calypsi's C and the driver at $2000. Everything here is in bank 0,
; where the driver's own jsr and rts work.
              .extern __program_start

; The driver's boot does jsr $4000 in emulation mode. The C variables are above
; bank 0, so flat memory must be on before the C startup clears them.
              .section bootstub, root
              jsr     0x2006        ; init_flat
              rep     #0x30
              jmp     long:__program_start

; Each drv_ function calls one driver entry. C leaves the arguments at $E0. The
; driver wants 8-bit registers and D = DBR = 0, and C wants its own back.
drv           .macro  name, entry
              .section drvcode, noreorder
              .public \name
\name:        phb
              phd
              pea     #0
              pld
              pea     #0
              plb
              plb
              sep     #0x30
              jsr     \entry
              rep     #0x30
              pld
              plb
              rtl
              .endm

              drv     drv_init_text, 0x2009
              drv     drv_fill, 0x2012
              drv     drv_char, 0x201b
              drv     drv_string, 0x201e
              drv     drv_goto, 0x2021
              drv     drv_color, 0x2024
              drv     drv_clear, 0x2027
              drv     drv_frames, 0x202a
              drv     drv_wait, 0x202d
              drv     drv_move, 0x2036
              drv     drv_lines, 0x2039

; The SD card module, at $C000 after init_sd()
              drv     sd_start, 0xc000
              drv     sd_open, 0xc003
              drv     sd_read, 0xc006
              drv     sd_close, 0xc009
              drv     sd_info, 0xc00c
              drv     card_begin, 0xc00f
              drv     sector_read, 0xc012
              drv     sector_write, 0xc015
              drv     folder_list, 0xc018

; The MP3 module, at $0200 after init_mp3()
              drv     mp3_call_init, 0x0200
              drv     mp3_call_start, 0x0203
              drv     mp3_call_update, 0x0206
              drv     mp3_call_stop, 0x0209

              drv     drv_poke, 0x2018
              drv     vgm_run, 0x2033

; For names, which the SD card module reads in bank 0
              .section drvcode, noreorder
              .public k2_low
k2_low:       .space  64

; Where main() returns to, and exit() goes. The driver stays in a loop there.
              .section drvcode, noreorder
              .public exit, k2_halt
exit:
k2_halt:      sep     #0x30
              jmp     long:0x2030
