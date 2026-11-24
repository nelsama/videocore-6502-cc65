; uint8_t vc_box_contains(const vc_box_t *b, uint16_t px, uint16_t py)
        .include "vc.inc"
        .export _vc_box_contains
_vc_box_contains:
        sta ptr3                ; py (contiguo a ptr2)
        stx ptr3+1
        jsr popax
        sta ptr2                ; px
        stx ptr2+1
        jsr popax
        sta ptr1
        stx ptr1+1
        ldx #0                  ; eje: 0 = x, 2 = y
        ldy #0
@eje:   lda ptr2,x
        cmp (ptr1),y
        iny
        lda ptr2+1,x
        sbc (ptr1),y
        bcc @no                 ; p < pos
        dey
        lda (ptr1),y            ; tmp1:tmp2 = pos + tam
        iny
        iny
        iny
        iny
        clc
        adc (ptr1),y
        sta tmp1
        dey
        dey
        dey
        lda (ptr1),y
        iny
        iny
        iny
        iny
        adc (ptr1),y
        sta tmp2
        lda ptr2,x
        cmp tmp1
        lda ptr2+1,x
        sbc tmp2
        bcs @no                 ; p >= pos + tam
        dey                     ; Y: 5 -> 2
        dey
        dey
        inx
        inx
        cpx #4
        bne @eje
        lda #1
        SKIP2
@no:    lda #0
        ldx #0
        rts
