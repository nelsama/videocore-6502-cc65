; void vc_free_cell(uint8_t col, uint8_t row)   tile 0 y atributo 0
        .include "vc.inc"
        .import vc_cellwr
        .export _vc_free_cell
_vc_free_cell:
        sta VC_ROW
        jsr popa
        sta VC_COL
        lda #0
        tax
        jsr vc_cellwr           ; tilemap
        ldx #AREA_ATTR
        jmp vc_cellwr
