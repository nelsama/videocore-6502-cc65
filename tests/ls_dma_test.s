; ============================================================================
; tests/ls_dma_test.s - Test de host (sim65) de la tabla por linea y la OAM sombra
; ============================================================================
; Bajo TEST_HOOKS los registros estan en RAM ($F019-$F01E): conservan el ULTIMO
; valor escrito (el avance de LS_LINE y la copia a la OAM solo existen en el
; hardware). La OAM sombra ($D900) es RAM en sim65: se comprueba la copia. Se comprueba lo que escribe cada rutina.
;
; Ejecutar (desde la raiz, con bash):  sh tests/run.sh
; Devuelve en A el numero de caso que falla (0 = todos OK).
; ============================================================================

        .export _main
        .export oam_write
        .import _vc_line_scroll_enable, _vc_line_scroll_set
        .import _vc_line_scroll_load, _vc_line_scroll_fill, _vc_oam_dma
        .import _vc_oam_commit
        .import pusha, pushax

LS_CTRL = $F019
LS_LINE = $F01A
LS_LO   = $F01B
LS_HI   = $F01C
COMMIT  = $F01D
SOMBRA  = $D900

        .segment "CODE"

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

_main:
        ; --- caso 1: enable(X|Y) -> 3 ; enable($FF) -> 3 (solo 2 bits) ---
        lda #3
        jsr _vc_line_scroll_enable
        ESPERA LS_CTRL, 3, 1
        lda #$FF
        jsr _vc_line_scroll_enable
        ESPERA LS_CTRL, 3, 2

        ; --- caso 3: set(Y, 100, $0345) -> LINE 100, LO $45, HI $80|3 ---
        lda #2
        jsr pusha
        lda #100
        jsr pusha
        lda #$45
        ldx #$03
        jsr _vc_line_scroll_set
        ESPERA LS_LINE, 100, 3
        ESPERA LS_LO, $45, 4
        ESPERA LS_HI, $83, 5

        ; --- caso 6: set(X, 7, $07FF) -> HI $07 (sin bit 7) ---
        lda #1
        jsr pusha
        lda #7
        jsr pusha
        lda #$FF
        ldx #$07
        jsr _vc_line_scroll_set
        ESPERA LS_HI, $07, 6
        ESPERA LS_LO, $FF, 7

        ; --- caso 8: load(X, 10, 3, {$111,$222,$333}) -> LINE 10, ultimo $33/$03 ---
        lda #1
        jsr pusha
        lda #10
        jsr pusha
        lda #3
        jsr pusha
        lda #<tres
        ldx #>tres
        jsr _vc_line_scroll_load
        ESPERA LS_LINE, 10, 8
        ESPERA LS_LO, $33, 9
        ESPERA LS_HI, $03, 10

        ; --- caso 11: load(Y, 0, 130, larga) cruza de pagina: ultimo = 129*3 = $183 ---
        lda #2
        jsr pusha
        lda #0
        jsr pusha
        lda #130
        jsr pusha
        lda #<larga
        ldx #>larga
        jsr _vc_line_scroll_load
        ESPERA LS_LO, $83, 11
        ESPERA LS_HI, $81, 12

        ; --- caso 13: fill(Y, $0123) -> LINE 0, LO $23, HI $81 ---
        lda #2
        jsr pusha
        lda #$23
        ldx #$01
        jsr _vc_line_scroll_fill
        ESPERA LS_LINE, 0, 13
        ESPERA LS_LO, $23, 14
        ESPERA LS_HI, $81, 15

        ; --- caso 16: vc_oam_dma(origen) copia los 160 bytes y escribe COMMIT ---
        lda #$55
        sta COMMIT
        sta SOMBRA+160          ; centinela: no debe tocarse
        lda #<origen
        ldx #>origen
        jsr _vc_oam_dma
        ldy #0
@cmp:   lda origen,y
        cmp SOMBRA,y
        beq @ok
        lda #16
        rts
@ok:    iny
        cpy #160
        bne @cmp
        ESPERA SOMBRA+160, $55, 17
        lda COMMIT
        cmp #$55                ; COMMIT escrito (con el ultimo byte, $9F^$A5)
        bne @c2
        lda #18
        rts
@c2:
        ; --- caso 19: vc_oam_commit() escribe COMMIT ---
        lda #$55
        sta COMMIT
        lda #$AA
        jsr _vc_oam_commit
        ESPERA COMMIT, $AA, 19

        lda #0
        ldx #0
        rts

        .segment "RODATA"
tres:   .word $0111, $0222, $0333
origen:
        .repeat 160, i
        .byte i ^ $A5
        .endrepeat
larga:
        .repeat 130, i
        .word i * 3
        .endrepeat
