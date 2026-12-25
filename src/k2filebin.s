; The SD card module as data, for init_sd() to copy to $C000. That is still I/O
; while the PGZ loads. build.sh puts k2file.bin beside a copy of this file.
              .section chuge, rodata
              .public k2_file_module, k2_file_module_end
k2_file_module:
              .incbin "k2file.bin"
k2_file_module_end:
