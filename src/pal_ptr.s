; void vc_pal_ptr(uint8_t entrada)
        .include "vc.inc"
        .export _vc_pal_ptr
_vc_pal_ptr:
        sta VID_PAL_PTR
        rts
