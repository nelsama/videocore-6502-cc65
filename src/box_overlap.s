; uint8_t vc_box_overlap(const vc_box_t *a, const vc_box_t *b)
;   AABB de 16 bits sin signo. Solapan si en ningun eje P.pos >= Q.pos + Q.tam,
;   probado con (P,Q) = (a,b) y (b,a).
        .include "vc.inc"
        .export _vc_box_overlap
_vc_box_overlap:
        sta ptr2
        stx ptr2+1
        jsr popax
        sta ptr1
        stx ptr1+1
        jsr lado
        bcs @no
        ldx #1                  ; intercambiar ptr1 y ptr2
@swap:  lda ptr1,x
        ldy ptr2,x
        sta ptr2,x
        sty ptr1,x
        dex
        bpl @swap
        jsr lado
@no:    lda #0
        tax
        bcs @fin
        lda #1
@fin:   rts

; lado: C=1 si en algun eje ptr1->pos >= ptr2->pos + ptr2->tam
lado:   ldy #0
        jsr eje
        bcs salir
        ldy #2
eje:    lda (ptr2),y            ; tmp1:tmp2 = pos + tam
        iny
        iny
        iny
        iny
        clc
        adc (ptr2),y
        sta tmp1
        dey
        dey
        dey
        lda (ptr2),y
        iny
        iny
        iny
        iny
        adc (ptr2),y
        sta tmp2
        tya
        sec
        sbc #5
        tay
        lda (ptr1),y
        cmp tmp1
        iny
        lda (ptr1),y
        sbc tmp2
salir:  rts
