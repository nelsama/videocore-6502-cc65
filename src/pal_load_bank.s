; void vc_pal_load_bg (uint8_t paleta, const uint16_t *colores4)
; void vc_pal_load_spr(uint8_t paleta, const uint16_t *colores4)
        .include "vc.inc"
        .import vc_palcopy
        .export _vc_pal_load_bg, _vc_pal_load_spr
_vc_pal_load_spr:
        ldy #16
        SKIP2
_vc_pal_load_bg:
        ldy #0
        sty tmp1
        sta ptr1
        stx ptr1+1
        jsr popa
        asl a
        asl a
        clc
        adc tmp1
        ldy #4
        sty tmp1
        jmp vc_palcopy
