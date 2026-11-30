; void vc_clear_spr_patterns(void)   1024 bytes por plano (128 patrones)
        .include "vc.inc"
        .import vc_fill
        .export _vc_clear_spr_patterns
_vc_clear_spr_patterns:
        lda #0
        ldx #AREA_PAT_SPR0
        ldy #4
        jsr vc_fill
        ldx #AREA_PAT_SPR1
        ldy #4
        jmp vc_fill
