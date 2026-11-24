; void vc_pal_set_bg (uint8_t paleta, uint8_t color, uint16_t rgb444)
; void vc_pal_set_spr(uint8_t paleta, uint8_t color, uint16_t rgb444)
        .include "vc.inc"
        .export _vc_pal_set_bg, _vc_pal_set_spr
_vc_pal_set_spr:
        ldy #16
        SKIP2
_vc_pal_set_bg:
        ldy #0
        sty tmp1
        pha
        jsr popa                ; color (popa conserva X)
        clc
        adc tmp1
        sta tmp1
        jsr popa                ; paleta
        asl a
        asl a
        clc
        adc tmp1
        sta VID_PAL_PTR
        pla
        sta VID_PAL_LO
        stx VID_PAL_HI
        rts
