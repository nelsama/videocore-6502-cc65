; vc_cellnext: avanza (VC_COL, VC_ROW) a la celda visible siguiente.
        .include "vc.inc"
        .export vc_cellnext
vc_cellnext:
        inc VC_COL
        lda VC_COL
        cmp #SCREEN_COLS
        bcc @ok
        lda #0
        sta VC_COL
        inc VC_ROW
@ok:    rts
