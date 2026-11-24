; void vc_put_cell(uint8_t col, uint8_t row, uint8_t tile)
; void vc_put_char(uint8_t col, uint8_t row, char c)      (es lo mismo)
; void vc_put_attr(uint8_t col, uint8_t row, uint8_t attr)
        .include "vc.inc"
        .export _vc_put_cell, _vc_put_char, _vc_put_attr, vc_cellwr
_vc_put_attr:
        ldx #AREA_ATTR
        SKIP2
_vc_put_cell:
_vc_put_char:
        ldx #AREA_TILEMAP
        pha
        jsr popa                ; conserva X
        sta VC_ROW
        jsr popa
        sta VC_COL
        pla
; vc_cellwr: escribe A en la celda (VC_COL, VC_ROW) del area X.
;   Conserva A, X, Y. Destruye ptr1.
vc_cellwr:
        pha
        lda VC_ROW
        sta ptr1+1
        lda #0
        lsr ptr1+1
        ror a
        lsr ptr1+1
        ror a                   ; C = 0
        adc VC_COL
        sta VID_ADDR_LO
        txa
        adc ptr1+1
        sta VID_ADDR_HI
        pla
        sta VID_DATA
        rts
