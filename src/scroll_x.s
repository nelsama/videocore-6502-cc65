; void vc_set_scroll_x(uint16_t x)
        .include "vc.inc"
        .export _vc_set_scroll_x
_vc_set_scroll_x:
        sta VID_SCROLL_X_LO
        txa
        and #$07
        sta VID_SCROLL_X_HI
        rts
