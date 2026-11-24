; void vc_set_font_color(uint8_t color)   se aplica en el siguiente SETUP
        .include "vc.inc"
        .export _vc_set_font_color
_vc_set_font_color:
        and #$03
        sta VID_FONT_COLOR
        rts
