; void vc_clear_attr(void)
        .include "vc.inc"
        .import vc_fill
        .export _vc_clear_attr
_vc_clear_attr:
        lda #0
        ldx #AREA_ATTR
        ldy #8
        jmp vc_fill
