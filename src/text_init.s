; void vc_text_init(void)   espacios en las 40x30 celdas visibles
        .include "vc.inc"
        .import vc_cellwr, vc_cellnext
        .export _vc_text_init
_vc_text_init:
        ldx #0                  ; area tilemap
        stx VC_COL
        stx VC_ROW
@loop:  lda #$20
        jsr vc_cellwr
        jsr vc_cellnext
        lda VC_ROW
        cmp #SCREEN_ROWS
        bne @loop
        rts
