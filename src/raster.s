; void vc_set_raster(uint8_t line0, uint8_t line1)
        .include "vc.inc"
        .export _vc_set_raster
_vc_set_raster:
        pha
        jsr popa
        sta VID_RASTER_L0
        pla
        sta VID_RASTER_L1
        rts
