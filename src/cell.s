; uint16_t vc_cell(uint8_t col, uint8_t row) = row*64 + col
        .include "vc.inc"
        .export _vc_cell
_vc_cell:
        sta ptr1+1
        lda #0
        lsr ptr1+1
        ror a
        lsr ptr1+1
        ror a                   ; A = (row & 3) << 6 ; ptr1+1 = row >> 2 ; C = 0
        sta ptr1
        jsr popa
        clc
        adc ptr1
        ldx ptr1+1
        bcc @ok
        inx
@ok:    rts
