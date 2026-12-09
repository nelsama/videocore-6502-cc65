; ============================================================================
; tests/vram_port_test.s - Test de host (sim65) del puerto de VRAM (Fase 27)
; ============================================================================
; Bajo TEST_HOOKS los registros son RAM ($F000-$F002, $F02E, $F02F): se
; comprueba lo que escriben las rutinas (direccion, area, datos) y lo que leen.
; El auto-incremento es del hardware: aqui $F02F es un solo byte.
; Devuelve en A el numero de caso que falla (0 = todos OK).
; ============================================================================
        .export _main
        .export oam_write
        .import _vc_vram_step, _vc_read, _vc_write_n, _vc_read_n
        .import pusha, pushax

LO   = $F000
HI   = $F001
DAT  = $F002
STEP = $F02E
VDINC = $F02F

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
        ; --- caso 1: vc_vram_step(64) ---
        lda #64
        jsr _vc_vram_step
        ESPERA STEP, 64, 1

        ; --- casos 2-4: vc_read($40, $0123) devuelve $D802 ---
        lda #$5A
        sta DAT
        lda #$40
        jsr pusha
        lda #$23
        ldx #$01
        jsr _vc_read
        cmp #$5A
        beq @c3
        lda #2
        rts
@c3:    ESPERA LO, $23, 3
        ESPERA HI, $41, 4

        ; --- casos 5-7: vc_write_n($C8, $0640, src, 3) ---
        lda #$C8
        jsr pusha
        lda #<$0640
        ldx #>$0640
        jsr pushax
        lda #<src
        ldx #>src
        jsr pushax
        lda #3
        jsr _vc_write_n
        ESPERA VDINC, $33, 5
        ESPERA LO, $40, 6
        ESPERA HI, $CE, 7

        ; --- casos 8-10: vc_read_n($00, $0010, dst, 4) ---
        lda #$77
        sta VDINC
        lda #$EE
        sta dst+4               ; centinela
        lda #$00
        jsr pusha
        lda #$10
        ldx #$00
        jsr pushax
        lda #<dst
        ldx #>dst
        jsr pushax
        lda #4
        jsr _vc_read_n
        ESPERA dst, $77, 8
        ESPERA dst+3, $77, 9
        ESPERA dst+4, $EE, 10
        ESPERA LO, $10, 11

        lda #0
        ldx #0
        rts

        .rodata
src:    .byte $11, $22, $33

        .bss
dst:    .res 5
