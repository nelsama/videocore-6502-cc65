; void vc_box_from_sprite(vc_box_t *box, uint16_t x, uint16_t y, uint8_t size)
        .include "vc.inc"
        .export _vc_box_from_sprite
_vc_box_from_sprite:
        sta tmp1
        jsr popax
        sta ptr3                ; y (contiguo a ptr2)
        stx ptr3+1
        jsr popax
        sta ptr2                ; x
        stx ptr2+1
        jsr popax
        sta ptr1
        stx ptr1+1
        ldy #3
@pos:   lda ptr2,y
        sta (ptr1),y
        dey
        bpl @pos
        ldy #4
@tam:   lda tmp1
        sta (ptr1),y
        iny
        lda #0
        sta (ptr1),y
        iny
        cpy #8
        bne @tam
        rts
