; The MP3 module as data, for init_mp3() to copy to $0200, which is not free
; while a PGZ loads. build.sh puts k2mp3.bin beside a copy of this file.
              .section chuge, rodata
              .public k2_mp3_module, k2_mp3_module_end
k2_mp3_module:
              .incbin "k2mp3.bin"
k2_mp3_module_end:
