; void vc_set_bgcolor(uint16_t rgb444)   BG_COLOR = entrada 15
        .include "vc.inc"
        .export _vc_set_bgcolor
_vc_set_bgcolor:
        ldy #15
        sty VID_PAL_PTR
        sta VID_PAL_LO
        stx VID_PAL_HI
        rts
