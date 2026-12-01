; void vc_clear_bg_patterns(void)   OJO: borra la fuente ($20-$7F)
;   Borra los dos bancos (512 tiles). El plano 0 solo carga el temporal del
;   core (0); el plano 1 graba la palabra.
        .include "vc.inc"
        .import vc_fill
        .export _vc_clear_bg_patterns
_vc_clear_bg_patterns:
        lda #0                  ; vc_fill conserva A
        ldx #AREA_PAT_BG0
        ldy #8
        jsr vc_fill
        ldx #AREA_PAT_BG1
        ldy #8
        jsr vc_fill
        ldx #AREA_PAT_BG0_B1    ; banco 1 (tiles 256-511)
        ldy #8
        jsr vc_fill
        ldx #AREA_PAT_BG1_B1
        ldy #8
        jmp vc_fill
