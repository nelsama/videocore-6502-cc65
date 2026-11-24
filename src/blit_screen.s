; void vc_blit_screen(const uint8_t *src)   copia 40x30 bytes al tilemap
        .include "vc.inc"
        .import vc_cellwr, vc_cellnext
        .export _vc_blit_screen
_vc_blit_screen:
        sta ptr2
        stx ptr2+1
        ldx #0                  ; area tilemap
        stx VC_COL
        stx VC_ROW
        ldy #0
@loop:  lda (ptr2),y
        jsr vc_cellwr
        iny
        bne @nc
        inc ptr2+1
@nc:    jsr vc_cellnext
        lda VC_ROW
        cmp #SCREEN_ROWS
        bne @loop
        rts
