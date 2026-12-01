; void vc_pal_load_bg (uint8_t paleta, const uint16_t *colores4)
; void vc_pal_load_spr(uint8_t paleta, const uint16_t *colores4)
;   paleta 0-7 (las 4-7 van a las entradas 32-63, ver vc_pal_entry).
        .include "vc.inc"
        .import vc_palcopy, vc_pal_entry
        .export _vc_pal_load_bg, _vc_pal_load_spr
_vc_pal_load_spr:
        ldy #16
        SKIP2
_vc_pal_load_bg:
        ldy #0
        sty tmp1
        sta ptr1
        stx ptr1+1
        jsr popa                ; paleta
        jsr vc_pal_entry        ; A = entrada inicial
        ldy #4
        sty tmp1
        jmp vc_palcopy
