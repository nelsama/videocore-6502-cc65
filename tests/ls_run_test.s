; ============================================================================
; tests/ls_run_test.s - Test de host (sim65) de vc_line_scroll_run (Fase 28)
; ============================================================================
; Bajo TEST_HOOKS los registros son RAM: se comprueba lo que escribe la rutina
; (LS_LINE, LS_LO, LS_HI con el bit de tabla) y que deja LS_COUNT en 1. La
; copia en N lineas es del hardware. Devuelve en A el caso que falla (0 = OK).
; ============================================================================
        .export _main
        .export oam_write
        .import _vc_line_scroll_run
        .import pusha

LS_LINE  = $F01A
LS_LO    = $F01B
LS_HI    = $F01C
LS_COUNT = $F028

oam_write:
        rts

.macro ESPERA reg, valor, caso
        .local ok
        lda reg
        cmp #valor
        beq ok
        lda #caso
        rts
ok:
.endmacro

        .code
_main:
        ; vc_line_scroll_run(VC_LS_Y, 100, 80, $0123)
        lda #2
        jsr pusha               ; eje Y
        lda #100
        jsr pusha               ; primera
        lda #80
        jsr pusha               ; cuantas
        lda #$23
        ldx #$01
        jsr _vc_line_scroll_run
        ESPERA LS_LINE, 100, 1
        ESPERA LS_LO, $23, 2
        ESPERA LS_HI, $81, 3    ; bit 7 = tabla Y, bits 2:0 = valor alto
        ESPERA LS_COUNT, 1, 4   ; la deja en 1
        ; eje X: bit 7 a 0
        lda #1
        jsr pusha
        lda #0
        jsr pusha
        lda #0                  ; 256 lineas
        jsr pusha
        lda #$FF
        ldx #$07
        jsr _vc_line_scroll_run
        ESPERA LS_HI, $07, 5
        ESPERA LS_LINE, 0, 6
        lda #0
        ldx #0
        rts
