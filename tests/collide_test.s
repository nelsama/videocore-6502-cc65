; ============================================================================
; tests/collide_test.s - Test de host (sim65) de las cajas AABB
; ============================================================================
; Ejecuta vc_box_overlap y vc_box_contains con casos conocidos. Devuelve en A el numero
; del primer caso que falla (0 = todos OK). Sin salida de texto, sin hardware.
;
; Ejecutar (desde la raiz, con bash):  sh tests/run.sh
; ============================================================================

        .export _main
        .import _vc_box_overlap, _vc_box_contains, pushax

        .segment "CODE"

; X = offset del caso. Llaman a la API publica de la biblioteca.
overlap:
        stx off
        lda #<box_as
        ldx #>box_as
        jsr suma
        jsr pushax              ; a
        lda #<box_bs
        ldx #>box_bs
        jsr suma                ; b en A/X
        jmp _vc_box_overlap

punto:
        stx off
        lda #<box_bs
        ldx #>box_bs
        jsr suma
        jsr pushax              ; b
        ldy off
        lda box_as,y
        ldx box_as+1,y
        jsr pushax              ; px
        ldy off
        ldx box_as+3,y
        lda box_as+2,y          ; py en A/X
        jmp _vc_box_contains

suma:   clc
        adc off
        bcc @ok
        inx
@ok:    rts

        .segment "BSS"
off:    .res 1
        .segment "CODE"

; --- casos: 4 words (x,y,w,h) por entrada ---
box_as:
        .word 100,100,8,8    ; 1: A lejos
        .word 100,100,8,8    ; 2: A solapa
        .word 100,100,8,8    ; 3: A borde-x
        .word 100,100,8,8    ; 4: A igual
        .word 104,104,0,0    ; 5: punto dentro
        .word 108,104,0,0    ; 6: punto fuera der
        .word 99,104,0,0     ; 7: punto fuera izq

box_bs:
        .word 200,100,8,8    ; 1: lejos -> 0
        .word 104,104,8,8    ; 2: solapa -> 1
        .word 108,100,8,8    ; 3: borde exacto -> 0
        .word 100,100,8,8    ; 4: igual -> 1
        .word 100,100,8,8    ; 5: punto dentro -> 1
        .word 100,100,8,8    ; 6: punto fuera -> 0
        .word 100,100,8,8    ; 7: punto fuera -> 0

_main:
        ; --- caso 1: overlap lejos -> 0 ---
        ldx #0
        jsr overlap
        cmp #0
        beq c1ok
        lda #1
        rts
c1ok:

        ; --- caso 2: overlap solapa -> 1 ---
        ldx #8
        jsr overlap
        cmp #1
        beq c2ok
        lda #2
        rts
c2ok:

        ; --- caso 3: borde exacto -> 0 ---
        ldx #16
        jsr overlap
        cmp #0
        beq c3ok
        lda #3
        rts
c3ok:

        ; --- caso 4: igual -> 1 ---
        ldx #24
        jsr overlap
        cmp #1
        beq c4ok
        lda #4
        rts
c4ok:

        ; --- caso 5: punto dentro -> 1 ---
        ldx #32
        jsr punto
        cmp #1
        beq c5ok
        lda #5
        rts
c5ok:

        ; --- caso 6: punto fuera der -> 0 ---
        ldx #40
        jsr punto
        cmp #0
        beq c6ok
        lda #6
        rts
c6ok:

        ; --- caso 7: punto fuera izq -> 0 ---
        ldx #48
        jsr punto
        cmp #0
        beq c7ok
        lda #7
        rts
c7ok:

        lda #0
        ldx #0
        rts
