; void vc_pal_set_bg (uint8_t paleta, uint8_t color, uint16_t rgb444)
; void vc_pal_set_spr(uint8_t paleta, uint8_t color, uint16_t rgb444)
;   paleta 0-7 (las 4-7 van a las entradas 32-63, ver vc_pal_entry).
        .include "vc.inc"
        .import vc_pal_entry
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
        jsr vc_pal_entry        ; A = entrada (paleta*4 + base + color)
        sta VID_PAL_PTR
        pla
        sta VID_PAL_LO
        stx VID_PAL_HI
        rts
