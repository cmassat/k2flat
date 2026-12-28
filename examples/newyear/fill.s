; The busy loops of scenes.h: the swarm, and two for the solids: along an edge, and along
; the rows of a side. Compiled C takes about 1000 cycles for a row, this about 100 and 3 for each pixel.
;
; Data is near. Registers are 16-bit. A row is at most 160 pixels wide.

              .section znear, bss
              .public edge_x, edge_step, edge_row, edge_rows
              .public face_at, face_color, face_row, face_end
edge_x:       .space  2             ; pixel and fraction
edge_step:    .space  2
edge_row:     .space  2             ; doubled, and 480 more for the right side
edge_rows:    .space  2             ; at least 1
face_at:      .space  4             ; the first pixel of the row
face_color:   .space  2             ; in both bytes
face_row:     .space  2             ; doubled
face_end:     .space  2             ; doubled
side:         .space  2 * 480       ; left and right of each row, as edge_x
left:         .space  2
wide:         .space  2
size:         .space  2

              .section znear, bss
              .public swarm_x, swarm_y, path_x, path_y, swarm_at, swarm_step, swarm_end
swarm_x:      .space  2 * 192
swarm_y:      .space  2 * 192
path_x:       .space  2 * 256
path_y:       .space  2 * 256
swarm_at:     .space  8             ; places in path_x (2) and path_y (2), doubled
swarm_step:   .space  8             ; from ball to ball, doubled
swarm_end:    .space  2             ; balls, doubled; at least 1

; void swarm_run(void): every ball goes after its place, the sum of two paths
              .section farcode, text
              .public swarm_run
swarm_run:    ldx     ##0
each_ball:
              ldy     .near (swarm_at+0)
              lda     .near path_x,y
              ldy     .near (swarm_at+2)
              clc
              adc     .near path_x,y
              sec
              sbc     .near swarm_x,x
              cmp     ##0x8000      ; an eighth of the way there
              ror     a
              cmp     ##0x8000
              ror     a
              cmp     ##0x8000
              ror     a
              clc
              adc     .near swarm_x,x
              sta     .near swarm_x,x
              ldy     .near (swarm_at+4)
              lda     .near path_y,y
              ldy     .near (swarm_at+6)
              clc
              adc     .near path_y,y
              sec
              sbc     .near swarm_y,x
              cmp     ##0x8000      ; an eighth of the way there
              ror     a
              cmp     ##0x8000
              ror     a
              cmp     ##0x8000
              ror     a
              clc
              adc     .near swarm_y,x
              sta     .near swarm_y,x
              lda     .near (swarm_at+0)
              clc
              adc     .near (swarm_step+0)
              and     ##510
              sta     .near (swarm_at+0)
              lda     .near (swarm_at+2)
              clc
              adc     .near (swarm_step+2)
              and     ##510
              sta     .near (swarm_at+2)
              lda     .near (swarm_at+4)
              clc
              adc     .near (swarm_step+4)
              and     ##510
              sta     .near (swarm_at+4)
              lda     .near (swarm_at+6)
              clc
              adc     .near (swarm_step+6)
              and     ##510
              sta     .near (swarm_at+6)
              inx
              inx
              cpx     .near swarm_end
              beq     swarm_done
              jmp     .kbank each_ball
swarm_done:   rtl

; void edge_run(void)
              .section farcode, text
              .public edge_run
edge_run:     ldx     .near edge_row
              ldy     .near edge_rows
              lda     .near edge_x
edge_loop:    sta     .near side,x
              clc
              adc     .near edge_step
              inx
              inx
              dey
              bne     edge_loop
              rtl

; void face_fill(void)
              .section farcode, text
              .public face_fill
face_fill:    lda     .near face_row
              cmp     .near face_end
              bcc     row
              rtl
row:          tax
              lda     .near (side+1),x
              and     ##255
              sta     .near left
              lda     .near (side+481),x
              and     ##255
              sec
              sbc     .near left
              beq     next
              bcc     next
              sta     .near wide
              lsr     a             ; words, and 3 bytes of code for each
              sta     .near size
              php
              asl     a
              adc     .near size
              sta     .near size
              plp
              phb
              bcs     odd
              per     even_end - 1
              bra     go
odd:          per     odd_end - 1
go:           lda     1,s
              sec
              sbc     .near size
              sta     1,s
              lda     .near left
              clc
              adc     .near face_at
              tax
              sep     #0x20
              lda     .near (face_at+2)
              adc     #0
              pha
              rep     #0x20
              lda     .near wide
              lsr     a
              lda     .near face_color
              plb                   ; the bank of the row
              bcc     start
              sep     #0x20
              sta     abs:0,x
              rep     #0x20
start:        rts                   ; into the stores, as many as it needs

next:         lda     .near face_at
              clc
              adc     ##320
              sta     .near face_at
              bcc     same_bank
              inc     .near (face_at+2)
same_bank:    lda     .near face_row
              inc     a
              inc     a
              sta     .near face_row
              cmp     .near face_end
              bne     row
              rtl

              sta     abs:158,x
              sta     abs:156,x
              sta     abs:154,x
              sta     abs:152,x
              sta     abs:150,x
              sta     abs:148,x
              sta     abs:146,x
              sta     abs:144,x
              sta     abs:142,x
              sta     abs:140,x
              sta     abs:138,x
              sta     abs:136,x
              sta     abs:134,x
              sta     abs:132,x
              sta     abs:130,x
              sta     abs:128,x
              sta     abs:126,x
              sta     abs:124,x
              sta     abs:122,x
              sta     abs:120,x
              sta     abs:118,x
              sta     abs:116,x
              sta     abs:114,x
              sta     abs:112,x
              sta     abs:110,x
              sta     abs:108,x
              sta     abs:106,x
              sta     abs:104,x
              sta     abs:102,x
              sta     abs:100,x
              sta     abs:98,x
              sta     abs:96,x
              sta     abs:94,x
              sta     abs:92,x
              sta     abs:90,x
              sta     abs:88,x
              sta     abs:86,x
              sta     abs:84,x
              sta     abs:82,x
              sta     abs:80,x
              sta     abs:78,x
              sta     abs:76,x
              sta     abs:74,x
              sta     abs:72,x
              sta     abs:70,x
              sta     abs:68,x
              sta     abs:66,x
              sta     abs:64,x
              sta     abs:62,x
              sta     abs:60,x
              sta     abs:58,x
              sta     abs:56,x
              sta     abs:54,x
              sta     abs:52,x
              sta     abs:50,x
              sta     abs:48,x
              sta     abs:46,x
              sta     abs:44,x
              sta     abs:42,x
              sta     abs:40,x
              sta     abs:38,x
              sta     abs:36,x
              sta     abs:34,x
              sta     abs:32,x
              sta     abs:30,x
              sta     abs:28,x
              sta     abs:26,x
              sta     abs:24,x
              sta     abs:22,x
              sta     abs:20,x
              sta     abs:18,x
              sta     abs:16,x
              sta     abs:14,x
              sta     abs:12,x
              sta     abs:10,x
              sta     abs:8,x
              sta     abs:6,x
              sta     abs:4,x
              sta     abs:2,x
              sta     abs:0,x
even_end:     plb
              jmp     .kbank next
              sta     abs:159,x
              sta     abs:157,x
              sta     abs:155,x
              sta     abs:153,x
              sta     abs:151,x
              sta     abs:149,x
              sta     abs:147,x
              sta     abs:145,x
              sta     abs:143,x
              sta     abs:141,x
              sta     abs:139,x
              sta     abs:137,x
              sta     abs:135,x
              sta     abs:133,x
              sta     abs:131,x
              sta     abs:129,x
              sta     abs:127,x
              sta     abs:125,x
              sta     abs:123,x
              sta     abs:121,x
              sta     abs:119,x
              sta     abs:117,x
              sta     abs:115,x
              sta     abs:113,x
              sta     abs:111,x
              sta     abs:109,x
              sta     abs:107,x
              sta     abs:105,x
              sta     abs:103,x
              sta     abs:101,x
              sta     abs:99,x
              sta     abs:97,x
              sta     abs:95,x
              sta     abs:93,x
              sta     abs:91,x
              sta     abs:89,x
              sta     abs:87,x
              sta     abs:85,x
              sta     abs:83,x
              sta     abs:81,x
              sta     abs:79,x
              sta     abs:77,x
              sta     abs:75,x
              sta     abs:73,x
              sta     abs:71,x
              sta     abs:69,x
              sta     abs:67,x
              sta     abs:65,x
              sta     abs:63,x
              sta     abs:61,x
              sta     abs:59,x
              sta     abs:57,x
              sta     abs:55,x
              sta     abs:53,x
              sta     abs:51,x
              sta     abs:49,x
              sta     abs:47,x
              sta     abs:45,x
              sta     abs:43,x
              sta     abs:41,x
              sta     abs:39,x
              sta     abs:37,x
              sta     abs:35,x
              sta     abs:33,x
              sta     abs:31,x
              sta     abs:29,x
              sta     abs:27,x
              sta     abs:25,x
              sta     abs:23,x
              sta     abs:21,x
              sta     abs:19,x
              sta     abs:17,x
              sta     abs:15,x
              sta     abs:13,x
              sta     abs:11,x
              sta     abs:9,x
              sta     abs:7,x
              sta     abs:5,x
              sta     abs:3,x
              sta     abs:1,x
odd_end:      plb
              jmp     .kbank next
