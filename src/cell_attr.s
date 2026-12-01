; void vc_set_cell_attr(uint8_t col, uint8_t row, uint8_t paleta, uint8_t flags)
;   atributo = (flags & $F8) | (paleta & $07)
;   flags = VC_ATTR_* (PRIO, FLIP_Y, FLIP_X, SOLID y BANK1 = bits 7:3)
        .include "vc.inc"
        .import _vc_put_attr
        .export _vc_set_cell_attr
_vc_set_cell_attr:
        and #$F8
        sta tmp1
        jsr popa
        and #$07
        ora tmp1
        jmp _vc_put_attr
