; ============================================================================
; tests/pal_bank_test.s - Test de host (sim65) de las paletas 4-7
; ============================================================================
; Verifica la ENTRADA que calculan vc_pal_set_bg/spr y vc_pal_load_bg/spr
; (mapa de PAL_PTR de 6 bits del core 8+8):
;    0-15 fondo 0-3 | 16-31 sprite 0-3 | 32-47 fondo 4-7 | 48-63 sprite 4-7
; y que la forma de FLAGS de las paletas de sprite ($08-$0B = VC_SPPAL_4..7)
; se trata como 4-7.
;
; En el simulador PAL_PTR es memoria ($F013): conserva la entrada que fijo la
; rutina (el auto-incremento solo existe en el hardware).
;
; Ejecutar (desde la raiz, con bash):  sh tests/run.sh
; Devuelve en A el numero de caso que falla (0 = todos OK).
; ============================================================================

        .export _main
        .export oam_write
        .import _vc_pal_set_bg, _vc_pal_set_spr
        .import _vc_pal_load_bg, _vc_pal_load_spr
        .import pusha, pushax

PAL_PTR = $F013
PAL_LO  = $F014
PAL_HI  = $F015

        .segment "CODE"

oam_write:
        rts

; set_bg/set_spr(paleta, color, rgb=$0123) y comprobar PAL_PTR == esperado
.macro SETCASE fn, pal, col, esperado, caso
        .local ok
        lda #pal
        jsr pusha
        lda #col
        jsr pusha
        lda #$23
        ldx #$01
        jsr fn
        lda PAL_PTR
        cmp #esperado
        beq ok
        lda #caso
        rts
ok:
.endmacro

; load_bg/load_spr(paleta, colores) y comprobar PAL_PTR == esperado
.macro LOADCASE fn, pal, esperado, caso
        .local ok
        lda #pal
        jsr pusha
        lda #<colores
        ldx #>colores
        jsr fn
        lda PAL_PTR
        cmp #esperado
        beq ok
        lda #caso
        rts
ok:
.endmacro

_main:
        ; --- fondo 0-3: igual que antes ---
        SETCASE _vc_pal_set_bg,  1, 2,  6, 1     ; 1*4+2
        SETCASE _vc_pal_set_bg,  3, 3, 15, 2     ; BG_COLOR
        ; --- fondo 4-7: entradas 32-47 ---
        SETCASE _vc_pal_set_bg,  4, 0, 32, 3
        SETCASE _vc_pal_set_bg,  5, 2, 38, 4     ; 32 + 1*4 + 2
        SETCASE _vc_pal_set_bg,  7, 3, 47, 5     ; la 47 NO es BG_COLOR
        ; --- sprite 0-3: 16-31 ---
        SETCASE _vc_pal_set_spr, 0, 1, 17, 6
        SETCASE _vc_pal_set_spr, 3, 3, 31, 7
        ; --- sprite 4-7: 48-63 (numero 4-7) ---
        SETCASE _vc_pal_set_spr, 4, 0, 48, 8
        SETCASE _vc_pal_set_spr, 7, 1, 61, 9     ; 48 + 3*4 + 1
        ; --- sprite 4-7 en forma de FLAGS ($08-$0B) ---
        SETCASE _vc_pal_set_spr, $08, 2, 50, 10  ; VC_SPPAL_4
        SETCASE _vc_pal_set_spr, $0B, 3, 63, 11  ; VC_SPPAL_7
        ; --- carga de paleta completa ---
        LOADCASE _vc_pal_load_bg,  2, 8, 12
        LOADCASE _vc_pal_load_bg,  6, 40, 13     ; 32 + 2*4
        LOADCASE _vc_pal_load_spr, 1, 20, 14
        LOADCASE _vc_pal_load_spr, $09, 52, 15   ; VC_SPPAL_5 -> 48 + 1*4
        ; el ultimo color cargado es colores[3] = $0ABC
        lda PAL_LO
        cmp #$BC
        beq lo_ok
        lda #16
        rts
lo_ok:
        lda PAL_HI
        cmp #$0A
        beq hi_ok
        lda #17
        rts
hi_ok:
        lda #0
        ldx #0
        rts

        .segment "RODATA"
colores:
        .word $0000, $0123, $0456, $0ABC
