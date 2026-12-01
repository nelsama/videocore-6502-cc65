; void vc_clear_spr_patterns(void)   2048 palabras por plano (256 patrones)
        .include "vc.inc"
        .import vc_fill
        .export _vc_clear_spr_patterns
_vc_clear_spr_patterns:
        lda #0                  ; vc_fill conserva A
        ldx #AREA_PAT_SPR0
        ldy #8
        jsr vc_fill
        ldx #AREA_PAT_SPR1
        ldy #8
        jmp vc_fill
