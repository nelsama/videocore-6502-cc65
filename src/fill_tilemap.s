; void vc_fill_tilemap(uint8_t tile)
        .include "vc.inc"
        .import vc_fill
        .export _vc_fill_tilemap
_vc_fill_tilemap:
        ldx #AREA_TILEMAP
        ldy #8
        jmp vc_fill
