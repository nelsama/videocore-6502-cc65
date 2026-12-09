; ============================================================================
; tests/f23_test.s - Test de host (sim65) de la Fase 23: IRQ de video,
; colision sprite<->sprite y multiplicador/divisor.
; ============================================================================
; Bajo TEST_HOOKS los registros son RAM ($F01E-$F024, $F050-$F05C) y el vector
; de IRQ esta en $F07E. Se comprueba lo que escribe cada rutina y lo que lee.
; La IRQ se simula: se apila una direccion de vuelta y P, y se salta por el
; vector (el manejador termina en RTI o en el vector anterior).
; Devuelve en A el numero de caso que falla (0 = todos OK).
; ============================================================================

        .export _main
        .export oam_write
        .import _vc_irq_install, _vc_irq_remove, _vc_wait_frame, _vc_irq_line
        .import _vc_frames, _vc_spr_hit
        .import _hw_mul16, _hw_muls16, _hw_div16, _hw_mod16, _hw_divs16, _hw_mods16
        .import pusha, pushax
        .importzp sreg

IRQ_CTRL = $F01E
IRQ_LINE = $F01F
IRQ_STAT = $F020
COLL     = $F021
IRQ_VEC  = $F07E
MU_A     = $F050
MU_B     = $F052
MU_P     = $F054
MU_Q     = $F058
MU_R     = $F05A
MU_CTRL  = $F05C

        .bss
marca:  .res 1
        .code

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

.macro ESPERA_A0 caso
        .local ok
        cmp #0
        beq ok
        lda #caso
        rts
ok:
.endmacro

; vector "anterior": marca bit 1 y vuelve
previo: lda marca
        ora #2
        sta marca
        rti
; rutina de la IRQ de linea: marca bit 0
rutina: lda marca
        ora #1
        sta marca
        rts
; simula una IRQ: apila la vuelta y P, y salta por el vector
irq:    lda #>(@vuelta - 1 + 1)
        pha
        lda #<(@vuelta)
        pha
        php
        jmp (IRQ_VEC)
@vuelta:
        rts

_main:
        ; --- colision: sprite 9 (byte 1 bit 1) y 31 (byte 3 bit 7) ---
        lda #$02
        sta COLL+1
        lda #$80
        sta COLL+3
        lda #0
        sta COLL
        sta COLL+2
        lda #9
        jsr _vc_spr_hit
        cmp #0
        bne @c1
        lda #1
        rts
@c1:    lda #8
        jsr _vc_spr_hit
        ESPERA_A0 2
        lda #31
        jsr _vc_spr_hit
        cmp #0
        bne @c3
        lda #3
        rts
@c3:
        ; --- sprites 32-47 (Fase 26): $F026-$F027, sin leer FADE ($F025) ---
        lda #$FF
        sta COLL+4              ; FADE: no debe leerse
        lda #$02
        sta COLL+5              ; sprite 33
        lda #$80
        sta COLL+6              ; sprite 47
        lda #33
        jsr _vc_spr_hit
        cmp #0
        bne @c40
        lda #40
        rts
@c40:   lda #32
        jsr _vc_spr_hit
        ESPERA_A0 41
        lda #47
        jsr _vc_spr_hit
        cmp #0
        bne @c42
        lda #42
        rts
@c42:   lda #40
        jsr _vc_spr_hit
        ESPERA_A0 43
        lda #0
        sta COLL+4
        ; --- install: vector, CTRL = 1, STAT = 3 (acuse) ---
        lda #<previo
        sta IRQ_VEC
        lda #>previo
        sta IRQ_VEC+1
        jsr _vc_irq_install
        ESPERA IRQ_CTRL, 1, 4
        ESPERA IRQ_STAT, 3, 5
        lda IRQ_VEC
        cmp #<previo
        bne @c6
        lda #6                  ; el vector debia cambiar
        rts
@c6:
        ; --- IRQ de VBLANK: vc_frames + 1, acuse = 1 ---
        lda _vc_frames
        pha
        lda #1
        sta IRQ_STAT
        lda #0
        sta marca
        jsr irq
        pla
        clc
        adc #1
        cmp _vc_frames
        beq @c7
        lda #7
        rts
@c7:    ESPERA marca, 0, 8
        ; --- vc_wait_frame: ya paso un frame -> 1 ---
        jsr _vc_wait_frame
        cmp #1
        beq @c9
        lda #9
        rts
@c9:
        ; --- irq_line(100, rutina): LINE 100, CTRL 3 ---
        lda #100
        jsr pusha
        lda #<rutina
        ldx #>rutina
        jsr _vc_irq_line
        ESPERA IRQ_LINE, 100, 10
        ESPERA IRQ_CTRL, 3, 11
        ; IRQ de linea: llama a la rutina
        lda #2
        sta IRQ_STAT
        lda #0
        sta marca
        jsr irq
        ESPERA marca, 1, 12
        ; IRQ que no es del video (STAT = 0): va al vector anterior
        lda #0
        sta IRQ_STAT
        sta marca
        jsr irq
        ESPERA marca, 2, 13
        ; linea pendiente con la IRQ de linea apagada: no llama a la rutina
        lda #50
        jsr pusha
        lda #0
        tax
        jsr _vc_irq_line
        ESPERA IRQ_CTRL, 1, 14
        lda #2
        sta IRQ_STAT
        lda #0
        sta marca
        jsr irq
        ESPERA marca, 2, 15     ; -> vector anterior, no la rutina
        ; --- remove: CTRL 0, vector anterior ---
        jsr _vc_irq_remove
        ESPERA IRQ_CTRL, 0, 16
        ESPERA IRQ_VEC, <previo, 17
        ESPERA IRQ_VEC+1, >previo, 18

        ; --- mul/div: operandos y lectura del resultado ---
        lda #$34
        ldx #$12
        jsr pushax              ; a = $1234
        lda #$78
        ldx #$56                ; b = $5678
        ldy #$AA
        sty MU_P
        ldy #$BB
        sty MU_P+1
        ldy #$CC
        sty MU_P+2
        ldy #$DD
        sty MU_P+3
        jsr _hw_muls16
        cmp #$AA
        bne @f19
        cpx #$BB
        bne @f19
        lda sreg
        cmp #$CC
        bne @f19
        lda sreg+1
        cmp #$DD
        beq @c19
@f19:   lda #19
        rts
@c19:   ESPERA MU_A, $34, 20
        ESPERA MU_A+1, $12, 21
        ESPERA MU_B, $78, 22
        ESPERA MU_B+1, $56, 23
        ESPERA MU_CTRL, 1, 24
        lda #0
        ldx #1
        jsr pushax
        lda #7
        ldx #0
        ldy #$11
        sty MU_Q
        ldy #$22
        sty MU_Q+1
        jsr _hw_div16
        cmp #$11
        bne @f25
        cpx #$22
        beq @c25
@f25:   lda #25
        rts
@c25:   ESPERA MU_CTRL, 0, 26
        lda #0
        ldx #1
        jsr pushax
        lda #7
        ldx #0
        ldy #$33
        sty MU_R
        ldy #$44
        sty MU_R+1
        jsr _hw_mods16
        cmp #$33
        bne @f27
        cpx #$44
        beq @c27
@f27:   lda #27
        rts
@c27:   ESPERA MU_CTRL, 1, 28
        lda #0
        rts
