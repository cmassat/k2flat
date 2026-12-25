; The two busy parts of the sprite multiplexer, for src/gfx/k2_crowd.c, which has the
; description. Calypsi's code for them takes six to nine times as long as this must.
;
; All data is near: in the bank that C keeps in DBR. Registers are 16-bit throughout.
; Times are raster rows, two to a line. Places (hardware sprites) are kept doubled.
              .extern _Dp

PLACE_BYTES:  .equ    256           ; 128 places
CROWD_MAX:    .equ    192
RECORD:       .equ    12            ; registers (8), next record (2), first free row (2)
WRITES:       .equ    96            ; entries in a list
BATCH:        .equ    16            ; sprites in one write
MARGIN:       .equ    3             ; rows between the end of a write and its sprite
SPRITES:      .equ    0x1900        ; in bank $F0
HEIGHT:       .equ    240

              .section znear, bss
              .public k2_crowd_regs, k2_crowd_lines
              .public k2_crowd_first, k2_crowd_places, k2_crowd_dropped
              .public k2_crowd_out, k2_crowd_at, k2_crowd_bank, k2_crowd_other
k2_crowd_regs:    .space 2 * 8 * CROWD_MAX  ; one half is on the screen, one being filled
k2_crowd_lines:   .space 2 * 10 * (WRITES + 1)  ; K2Line
k2_crowd_first:   .space 2
k2_crowd_places:  .space 2
k2_crowd_dropped: .space 2
k2_crowd_out:     .space 2          ; where the next sprite's registers go
k2_crowd_at:      .space 2          ; the next K2Line
k2_crowd_bank:    .space 2          ; of both
k2_crowd_other:   .space 4          ; the caller's own list, or 0
record:       .space  RECORD * (CROWD_MAX + 1)  ; the first is not used: 0 ends a chain
head:         .space  2 * HEIGHT    ; the first record at each height
busy:         .space  PLACE_BYTES   ; first free row of each place
used:         .space  2             ; the next free record, or 0
left:         .space  2             ; of the screen, +32
top:          .space  2
edge:         .space  2
place:        .space  2
last:         .space  2
again:        .space  2             ; past the first round
free:         .space  2             ; entries left
now:          .space  2             ; when the write before is done
limit:        .space  2
line:         .space  2
count:        .space  2             ; the write being collected: sprites,
from:         .space  2             ; first place, registers, and row
data:         .space  2
start:        .space  2
row:          .space  2
taken:        .space  2
temp:         .space  2

; bool crowd_add(int x, int y, far_t pixels, char size, char flip)
; A = x, _Dp = y, _Dp+4 = pixels, 4,s = size, 6,s = flip
              .section farcode, text
              .public crowd_add
outside:      lda     ##1           ; nothing of it to see
              rtl
crowd_add:    clc
              adc     ##32
              cmp     ##320 + 32
              bcs     outside
              sta     .near left
              lda     dp:.tiny _Dp
              clc
              adc     ##32
              cmp     ##HEIGHT + 32
              bcs     outside
              sta     .near top
              lda     4,s
              and     ##255
              sta     .near temp
              lda     ##32
              sec
              sbc     .near temp
              sta     .near edge
              cmp     .near left
              bcs     outside
              cmp     .near top
              bcs     outside
              ldx     .near used
              bne     room
              ldx     ##RECORD
room:         cpx     ##RECORD * (CROWD_MAX + 1)
              beq     full

              asl     a             ; size and on, and the low byte of the address
              asl     a
              ora     ##1
              sta     .near start
              lda     dp:.tiny (_Dp+4)
              xba
              and     ##0xff00
              ora     .near start
              sta     .near record,x
              lda     dp:.tiny (_Dp+5)
              sta     .near (record+2),x
              lda     6,s
              lsr     a
              lda     .near left
              bcc     not_across
              ora     ##0x8000
not_across:   sta     .near (record+4),x
              lda     6,s
              and     ##2
              beq     not_down
              lda     ##0x8000
not_down:     ora     .near top
              sta     .near (record+6),x

              lda     dp:.tiny _Dp
              clc
              adc     .near temp
              cmp     ##HEIGHT + 1
              bcc     on_screen
              lda     ##HEIGHT
on_screen:    asl     a
              sta     .near (record+10),x

              lda     dp:.tiny _Dp  ; into the chain for its height
              bpl     inside
              lda     ##0
inside:       asl     a
              tay
              lda     .near head,y
              sta     .near (record+8),x
              txa
              sta     .near head,y
              clc
              adc     ##RECORD
              sta     .near used
              lda     ##1
              rtl
full:         lda     ##0
              rtl

; void k2_crowd_build(void): the list for all sprites added since the last time
              .section farcode, text
              .public k2_crowd_build
k2_crowd_build:
              lda     .near k2_crowd_other
              sta     dp:.tiny _Dp
              lda     .near (k2_crowd_other+2)
              sta     dp:.tiny (_Dp+2)
              lda     .near k2_crowd_first
              asl     a
              sta     .near k2_crowd_first
              sta     .near place
              sta     .near from
              lda     .near k2_crowd_places
              asl     a
              clc
              adc     .near place
              sta     .near last
              stz     .near again
              stz     .near k2_crowd_dropped
              stz     .near count
              stz     .near start
              stz     .near limit
              stz     .near now
              lda     ##WRITES
              sta     .near free
              lda     .near k2_crowd_out
              sta     .near data

              ldx     ##0
each_line:    lda     .near head,x
              bne     some
next_line:    inx
              inx
              cpx     ##2 * HEIGHT
              bne     each_line
              jmp     .kbank ended
some:         stz     .near head,x
              stx     .near line
              tax

each_sprite:  lda     .near again
              bne     later
              lda     .near count   ; first round: written in the vertical blank
              beq     put_it
              cmp     ##BATCH
              beq     early
              lda     .near place
              and     ##127
              bne     put_it
early:        jsr     .kbank write_early
put_it:       jmp     .kbank put

later:        lda     .near count   ; can it join the write being collected?
              beq     apart
              cmp     ##BATCH
              bcs     apart
              lda     .near place
              cmp     .near k2_crowd_first
              beq     apart
              and     ##127
              beq     apart
              ldy     .near place
              lda     .near busy,y
              cmp     .near start
              bcs     latest
              lda     .near start
latest:       sta     .near temp
              lda     .near count   ; rows it takes: 2 and one for every 4 sprites
              inc     a
              lsr     a
              lsr     a
              clc
              adc     ##2
              adc     .near temp
              cmp     .near limit
              beq     join
              bcs     apart
join:         lda     .near temp
              sta     .near start
              jmp     .kbank put

apart:        lda     .near count
              beq     none
              lda     .near start
              jsr     .kbank others
              sta     .near temp
              lda     .near start
              jsr     .kbank write
              lda     .near count
              lsr     a
              lsr     a
              clc
              adc     ##2
              adc     .near start
              adc     .near temp
              sta     .near now
              stz     .near count
none:         lda     .near line
              sec
              sbc     ##MARGIN
              bcs     above
              lda     ##0
above:        sta     .near limit
              ldy     .near place
              lda     .near busy,y
              cmp     .near now
              bcs     ready
              lda     .near now
ready:        sta     .near start
              inc     a
              inc     a
              cmp     .near limit
              beq     in_time
              bcs     drop
in_time:      lda     .near free
              cmp     ##2
              bcc     drop
              lda     .near k2_crowd_out
              sta     .near data
              sty     .near from

put:          ldy     .near k2_crowd_out
              lda     .near record,x
              sta     abs:0,y
              lda     .near (record+2),x
              sta     abs:2,y
              lda     .near (record+4),x
              sta     abs:4,y
              lda     .near (record+6),x
              sta     abs:6,y
              tya
              clc
              adc     ##8
              sta     .near k2_crowd_out
              inc     .near count
              ldy     .near place
              lda     .near (record+10),x
              sta     .near busy,y
              iny
              iny
              cpy     .near last
              bne     same_round
              lda     .near again
              bne     round
              inc     .near again
              lda     ##0
              jsr     .kbank write
              stz     .near count
round:        ldy     .near k2_crowd_first
same_round:   sty     .near place
next_sprite:  lda     .near (record+8),x
              beq     line_done
              tax
              jmp     .kbank each_sprite
line_done:    ldx     .near line
              jmp     .kbank next_line
drop:         inc     .near k2_crowd_dropped
              bra     next_sprite

ended:        lda     .near again
              bne     finish
off:          lda     .near place   ; turn off the places that are left
              cmp     .near last
              beq     finish
              lda     .near count
              beq     turn_off
              cmp     ##BATCH
              beq     off_early
              lda     .near place
              and     ##127
              bne     turn_off
off_early:    jsr     .kbank write_early
turn_off:     ldy     .near k2_crowd_out
              lda     ##0
              sta     abs:0,y
              sta     abs:2,y
              sta     abs:4,y
              sta     abs:6,y
              tya
              clc
              adc     ##8
              sta     .near k2_crowd_out
              inc     .near count
              inc     .near place
              inc     .near place
              bra     off
finish:       lda     .near count
              beq     rest
              lda     .near again
              beq     at_once
              lda     .near start
              jsr     .kbank others
              lda     .near start
at_once:      jsr     .kbank write
rest:         lda     ##0x7fff
              jsr     .kbank others
              ldx     .near k2_crowd_at
              lda     ##0xffff
              sta     abs:0,x
              stz     .near used
              rtl

; Write what was collected in the vertical blank, and start again. Keeps X.
write_early:  lda     ##0
              jsr     .kbank write
              lda     .near k2_crowd_out
              sta     .near data
              lda     .near place
              sta     .near from
              stz     .near count
              rts

; An entry for the write collected, at row A. Keeps X.
write:        phx
              ldx     .near k2_crowd_at
              sta     abs:0,x
              lda     .near from
              and     ##126
              asl     a
              asl     a
              clc
              adc     ##SPRITES
              sta     abs:2,x
              lda     .near data
              sta     abs:4,x
              lda     .near k2_crowd_bank
              sta     abs:6,x
              lda     .near from    ; sprites 64 to 127: $40 in the last byte
              and     ##128
              lsr     a
              xba
              sta     .near row
              lda     .near count
              asl     a
              asl     a
              asl     a
              ora     .near row
              sta     abs:8,x
              txa
              clc
              adc     ##10
              sta     .near k2_crowd_at
              dec     .near free
              plx
              rts

; Copy the caller's entries up to row A. Returns how many. Keeps X.
others:       phx
              sta     .near row
              stz     .near taken
other:        lda     dp:.tiny _Dp
              ora     dp:.tiny (_Dp+1)
              beq     no_more
              lda     [.tiny _Dp]
              bmi     no_more
              cmp     .near row
              beq     wanted
              bcs     no_more
wanted:       lda     .near free
              beq     no_more
              ldx     .near k2_crowd_at
              lda     [.tiny _Dp]
              sta     abs:0,x
              ldy     ##2
              lda     [.tiny _Dp],y
              sta     abs:2,x
              ldy     ##4
              lda     [.tiny _Dp],y
              sta     abs:4,x
              ldy     ##6
              lda     [.tiny _Dp],y
              sta     abs:6,x
              ldy     ##8
              lda     [.tiny _Dp],y
              sta     abs:8,x
              txa
              clc
              adc     ##10
              sta     .near k2_crowd_at
              lda     dp:.tiny _Dp
              clc
              adc     ##10
              sta     dp:.tiny _Dp
              bcc     same_bank
              inc     dp:.tiny (_Dp+2)
same_bank:    dec     .near free
              inc     .near taken
              bra     other
no_more:      plx
              lda     .near taken
              rts
