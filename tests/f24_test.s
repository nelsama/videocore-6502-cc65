; ============================================================================
; tests/f24_test.s - Test de host (sim65) del fundido ($D825, Fase 24)
; ============================================================================
; Con TEST_HOOKS el registro es RAM ($F025). Se comprueba lo que escribe
; vc_fade y que vc_fade_out / vc_fade_in no esperan cuando ya estan en su
; nivel final (el VBLANK no se puede simular: STATUS es RAM fija).
; Devuelve en A el numero de caso que falla (0 = todos OK).
; ============================================================================
        .export _main
        .export oam_write
        .import _vc_fade, _vc_fade_out, _vc_fade_in, _vc_fade_level

FADE = $F025

oam_write:
        rts

.macro ESPERA dir, valor, caso
        .local ok
        lda dir
        cmp #valor
        beq ok
        lda #caso
        ldx #0
        rts
ok:
.endmacro

_main:
        lda #$3F                ; bits 7:5 se descartan
        jsr _vc_fade
        ESPERA FADE, $1F, 1
        ESPERA _vc_fade_level, $1F, 2
        lda #$08
        jsr _vc_fade
        ESPERA FADE, $08, 3
        ESPERA _vc_fade_level, $08, 4
        lda #$10                ; a blanco, nivel 0
        jsr _vc_fade
        lda #3
        jsr _vc_fade_in         ; ya en 0: vuelve sin esperar
        ESPERA FADE, $10, 5
        ESPERA _vc_fade_level, $10, 6
        lda #$1F
        jsr _vc_fade
        lda #0
        jsr _vc_fade_out        ; ya en 15: vuelve sin esperar
        ESPERA FADE, $1F, 7
        lda #0
        ldx #0
        rts
