; void vc_pal_load(uint8_t entrada, const uint16_t *colores, uint8_t count)
        .include "vc.inc"
        .export _vc_pal_load, vc_palcopy
_vc_pal_load:
        sta tmp1
        jsr popax
        sta ptr1
        stx ptr1+1
        jsr popa
; vc_palcopy: A = entrada, ptr1 = colores, tmp1 = cuantos
vc_palcopy:
        sta VID_PAL_PTR
        ldy #0
@loop:  lda (ptr1),y
        sta VID_PAL_LO
        iny
        lda (ptr1),y
        sta VID_PAL_HI          ; escribe y PAL_PTR++
        iny
        dec tmp1
        bne @loop
        rts
