; void vc_set_cell_attr(uint8_t col, uint8_t row, uint8_t paleta, uint8_t flags)
        .include "vc.inc"
        .import _vc_put_attr
        .export _vc_set_cell_attr
_vc_set_cell_attr:
        and #$F0
        sta tmp1
        jsr popa
        and #$0F
        ora tmp1
        jmp _vc_put_attr
