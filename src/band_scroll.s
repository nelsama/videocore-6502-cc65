; void vc_set_band2_scroll(uint16_t x, uint16_t y) / vc_set_band3_scroll
;   Los registros de la banda 3 estan 5 bytes despues de los de la banda 2.
        .include "vc.inc"
        .export _vc_set_band2_scroll, _vc_set_band3_scroll
_vc_set_band3_scroll:
        ldy #5
        SKIP2
_vc_set_band2_scroll:
        ldy #0
        sty tmp1
        pha
        txa
        pha
        jsr popax
        ldy tmp1
        sta VID_BAND2_X_LO,y
        txa
        and #$07
        sta VID_BAND2_X_HI,y
        pla
        and #$07
        sta VID_BAND2_Y_HI,y
        pla
        sta VID_BAND2_Y_LO,y
        rts
