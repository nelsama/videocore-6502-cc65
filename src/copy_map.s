; void vc_copy_tilemap(const uint8_t *src) / vc_copy_attr(const uint8_t *src)
        .include "vc.inc"
        .export _vc_copy_tilemap, _vc_copy_attr
_vc_copy_attr:
        ldy #AREA_ATTR
        SKIP2
_vc_copy_tilemap:
        ldy #AREA_TILEMAP
        sta ptr1
        stx ptr1+1
        tya
        tax
        ldy #8
        sty tmp1
        ldy #0
@page:  stx VID_ADDR_HI
@loop:  sty VID_ADDR_LO
        lda (ptr1),y
        sta VID_DATA
        iny
        bne @loop
        inc ptr1+1
        inx
        dec tmp1
        bne @page
        rts
