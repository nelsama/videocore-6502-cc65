; void vc_set_scroll_y(uint16_t y)
        .include "vc.inc"
        .export _vc_set_scroll_y
_vc_set_scroll_y:
        sta VID_SCROLL_Y_LO
        txa
        and #$07
        sta VID_SCROLL_Y_HI
        rts
