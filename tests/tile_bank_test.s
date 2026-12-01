; ============================================================================
; tests/tile_bank_test.s - Test de host (sim65) de 512 tiles / 256 sprites
; ============================================================================
; Comprueba la DIRECCION que generan:
;   - vc_load_bg_pattern_bank (banco 0 -> $80/$A0, banco 1 -> $90/$B0)
;   - vc_load_tiles_bank      (ultimo tile de un banco)
;   - vc_load_spr_pattern     (patron 255: $D801 = $E8 | 7)
; y el BYTE de atributo de vc_set_cell_attr (flags con BANK1 = bit 3, y la
; paleta recortada a 0-7).
;
; Bajo TEST_HOOKS los registros van a $F000-$F002: tras cargar un patron, el
; ULTIMO valor escrito es el del plano 1 de la fila 7.
;
; Ejecutar (desde la raiz, con bash):  sh tests/run.sh
; Devuelve en A el numero de caso que falla (0 = todos OK).
; ============================================================================

        .export _main
        .export oam_write
        .import _vc_load_bg_pattern_bank, _vc_load_tiles_bank
        .import _vc_load_spr_pattern, _vc_set_cell_attr
        .import pusha, pushax

VID_ADDR_LO = $F000
VID_ADDR_HI = $F001
VID_DATA    = $F002

        .segment "CODE"

oam_write:
        rts

; comprueba VID_ADDR_LO == lo y VID_ADDR_HI == hi; si no, devuelve 'caso'
.macro CHECK lo, hi, caso
        .local ok1, ok2
        lda VID_ADDR_LO
        cmp #lo
        beq ok1
        lda #caso
        rts
ok1:    lda VID_ADDR_HI
        cmp #hi
        beq ok2
        lda #caso+50
        rts
ok2:
.endmacro

; vc_load_bg_pattern_bank(banco, tile, plano0, plano1)
.macro LOADBANK banco, tile
        lda #banco
        jsr pusha
        lda #tile
        jsr pusha
        lda #<pat
        ldx #>pat
        jsr pushax
        lda #<pat
        ldx #>pat
        jsr _vc_load_bg_pattern_bank
.endmacro

_main:
        ; --- caso 1: banco 0, tile $25 -> dir $12F: lo $2F, hi $A0|1 ---
        LOADBANK 0, $25
        CHECK $2F, $A1, 1
        ; --- caso 2: banco 1, tile $25 -> mismo dir, area $B0 ---
        LOADBANK 1, $25
        CHECK $2F, $B1, 2
        ; --- caso 3: banco 1, tile $FF (tile 511) -> lo $FF, hi $B7 ---
        LOADBANK 1, $FF
        CHECK $FF, $B7, 3

        ; --- caso 4: vc_load_tiles_bank(1, $FE, 2, ...) -> ultimo = tile $FF ---
        lda #1
        jsr pusha
        lda #$FE
        jsr pusha
        lda #2
        jsr pusha
        lda #<pat2
        ldx #>pat2
        jsr pushax
        lda #<pat2
        ldx #>pat2
        jsr _vc_load_tiles_bank
        CHECK $FF, $B7, 4

        ; --- caso 5: vc_load_spr_pattern(255, ...) -> lo $FF, hi $E8|7 = $EF ---
        lda #255
        jsr pusha
        lda #<pat
        ldx #>pat
        jsr pushax
        lda #<pat
        ldx #>pat
        jsr _vc_load_spr_pattern
        CHECK $FF, $EF, 5

        ; --- caso 6: vc_set_cell_attr(3, 2, paleta 5, BANK1|FLIP_X = $28) -> $2D ---
        lda #3
        jsr pusha
        lda #2
        jsr pusha
        lda #5
        jsr pusha
        lda #$28
        jsr _vc_set_cell_attr
        lda VID_DATA
        cmp #$2D
        beq c7
        lda #6
        rts
c7:
        ; --- caso 7: paleta con basura en el bit 3 ($0D) y flags 0 -> $05
        ;     (la paleta ya no puede activar BANK1 por accidente)
        lda #3
        jsr pusha
        lda #2
        jsr pusha
        lda #$0D
        jsr pusha
        lda #0
        jsr _vc_set_cell_attr
        lda VID_DATA
        cmp #$05
        beq allok
        lda #7
        rts

allok:
        lda #0
        ldx #0
        rts

        .segment "RODATA"
pat:    .byte 1, 2, 3, 4, 5, 6, 7, 8
pat2:   .res 16, $AA                ; 2 tiles contiguos
