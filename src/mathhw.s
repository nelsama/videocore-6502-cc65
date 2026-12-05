; ============================================================================
; mathhw.s - Multiplicador / divisor por hardware ($C050-$C05F)
; ============================================================================
;   uint32_t hw_mul16(uint16_t a, uint16_t b);   a * b sin signo
;   int32_t  hw_muls16(int16_t a, int16_t b);    a * b con signo
;   uint16_t hw_div16(uint16_t a, uint16_t b);   a / b  (b = 0 -> $FFFF)
;   uint16_t hw_mod16(uint16_t a, uint16_t b);   a % b  (b = 0 -> a)
;   int16_t  hw_divs16(int16_t a, int16_t b);    a / b con signo (como C)
;   int16_t  hw_mods16(int16_t a, int16_t b);    a % b con signo (como C)
; El resultado esta listo al terminar de escribir b: no hace falta esperar.
; No usar a la vez desde el programa y una IRQ (comparten los registros).
; ============================================================================
        .include "vc.inc"
        .importzp sreg
        .export _hw_mul16, _hw_muls16
        .export _hw_div16, _hw_mod16, _hw_divs16, _hw_mods16

_hw_mul16:
        ldy #0
        SKIP2
_hw_muls16:
        ldy #1
        jsr carga
        lda MU_P+2
        sta sreg
        lda MU_P+3
        sta sreg+1
        lda MU_P
        ldx MU_P+1
        rts

_hw_div16:
        ldy #0
        SKIP2
_hw_divs16:
        ldy #1
        jsr carga
        lda MU_Q
        ldx MU_Q+1
        rts

_hw_mod16:
        ldy #0
        SKIP2
_hw_mods16:
        ldy #1
        jsr carga
        lda MU_R
        ldx MU_R+1
        rts

; b en A/X, a en el stack de cc65, Y = 1 con signo
carga:  sty MU_CTRL
        sta MU_B
        stx MU_B+1
        jsr popax
        sta MU_A
        stx MU_A+1
        rts
