; ============================================================================
; twist.s - Lineas del twister y su reflejo (escena 6 de AURORA, en la PSRAM)
; ============================================================================
; Va en los segmentos OVL*: se ejecuta en la ventana $E000 (ver aurora.cfg).
;
; tw_lines: para cada linea logica escribe las dos tablas de scroll por linea
; ($D81A-$D81C: LS_LINE, LS_LO y LS_HI; LS_HI escribe la entrada, el bit 7
; elige la tabla Y). El mapa tiene una rebanada de la columna en cada linea
; (0-127); la linea L ve la rebanada s con un scroll Y de s - L.
;   - Lineas 0..W-1, la columna: angulo += giro (8.8) en cada linea, mas una
;     curva (tw_tb); X = tw_bx - onda (tw_xwl/tw_xwh, ya con signo cambiado).
;   - Lineas W..W+3, la orilla: vacias (X apunta a columnas sin nada).
;   - Lineas W+4..239, el agua: repite al reves la linea W-1-d de arriba,
;     con ondas en Y (tw_rp) y en X (tw_rxl/tw_rxh).
; ~110 ciclos por linea de la columna y ~75 por linea de agua.
;
; tw_irq: la llama la IRQ de linea en la linea W. Cambia los 21 colores del
; twister y el fondo por los del agua (tw_wpal). tw_pal_load vuelve a poner
; los de arriba (tw_pal) en el VBLANK.
; ============================================================================
        .export _tw_lines, _tw_irq, _tw_pal_load
        .export _tw_a0, _tw_k, _tw_bx, _tw_p1, _tw_p2, _tw_p3, _tw_p4
        .export _tw_xwl, _tw_xwh, _tw_tb, _tw_rp, _tw_rxl, _tw_rxh
        .export _tw_pal, _tw_wpal
        .importzp ptr1, tmp1, tmp2, tmp3, tmp4

W        = 172                  ; primera linea de la orilla (igual en fx_twist.c)
VACIA_X  = 110                  ; scroll X que solo ve columnas vacias del mapa

LS_LINE  = $D81A
LS_LO    = $D81B
LS_HI    = $D81C
PAL_PTR  = $D813
PAL_LO   = $D814
PAL_HI   = $D815

        .segment "OVLBSS"
_tw_a0:  .res 2                 ; angulo de la linea 0 (8.8, en rebanadas)
_tw_k:   .res 2                 ; giro por linea (8.8 con signo)
_tw_bx:  .res 2                 ; scroll X base (centro del twister)
_tw_p1:  .res 1                 ; fase de la onda X
_tw_p2:  .res 1                 ; fase de la curva
_tw_p3:  .res 1                 ; fase de las ondas del agua (Y)
_tw_p4:  .res 1                 ; fase de las ondas del agua (X)
_tw_xwl: .res 256
_tw_xwh: .res 256
_tw_tb:  .res 256
_tw_rp:  .res 256
_tw_rxl: .res 256
_tw_rxh: .res 256
_tw_pal: .res 44                ; 7 paletas x 3 colores + fondo (RGB444)
_tw_wpal: .res 44               ; ... del agua
sl:      .res W                 ; rebanada de cada linea de la columna
xl:      .res W                 ; su scroll X
xh:      .res W
acc:     .res 2

        .segment "OVLRODATA"
; primera entrada (color 1) de las paletas de fondo 0, 1, 2, 4, 5, 6 y 7
pal_ent: .byte 1, 5, 9, 33, 37, 41, 45

        .segment "OVLCODE"
_tw_lines:
        lda _tw_a0
        sta acc
        lda _tw_a0+1
        sta acc+1
        lda _tw_p1
        sta tmp1
        lda _tw_p2
        sta tmp2
        ldx #0
; ---- la columna ----
@col:   clc                     ; angulo += giro
        lda acc
        adc _tw_k
        sta acc
        lda acc+1
        adc _tw_k+1
        sta acc+1
        ldy tmp2                ; + curva
        clc
        adc _tw_tb,y
        and #$7F
        sta sl,x
        stx LS_LINE             ; tabla Y: rebanada - L
        sec
        stx tmp3
        sbc tmp3
        sta LS_LO
        lda #$80
        sta LS_HI
        ldy tmp1                ; X = base - onda
        clc
        lda _tw_bx
        adc _tw_xwl,y
        sta xl,x
        stx LS_LINE
        sta LS_LO
        lda _tw_bx+1
        adc _tw_xwh,y
        and #$07
        sta xh,x
        sta LS_HI
        lda tmp1                ; fases
        clc
        adc #2
        sta tmp1
        lda tmp2
        clc
        adc #3
        sta tmp2
        inx
        cpx #W
        bne @col
; ---- la orilla: 4 lineas vacias ----
@ori:   stx LS_LINE
        lda #VACIA_X
        sta LS_LO
        lda #0
        sta LS_HI
        inx
        cpx #W+4
        bne @ori
; ---- el agua ----
        lda _tw_p3
        sta tmp1
        lda _tw_p4
        sta tmp2
        lda #W-1-4              ; linea de arriba que se refleja (W-1-d)
        sta tmp4
@agua:  ldy tmp1
        lda tmp4
        clc
        adc _tw_rp,y            ; onda en Y (-2..2)
        tay                     ; Y = linea reflejada
        stx tmp3
        lda sl,y                ; tabla Y: su rebanada - L
        sec
        sbc tmp3
        stx LS_LINE
        sta LS_LO
        lda #$80
        sta LS_HI
        sty ptr1                ; tabla X: la suya + onda
        ldy tmp2
        lda _tw_rxl,y
        sta tmp3
        lda _tw_rxh,y
        ldy ptr1
        sta ptr1+1
        clc
        lda xl,y
        adc tmp3
        stx LS_LINE
        sta LS_LO
        lda xh,y
        adc ptr1+1
        and #$07
        sta LS_HI
        lda tmp1
        clc
        adc #5
        sta tmp1
        lda tmp2
        clc
        adc #7
        sta tmp2
        dec tmp4
        inx
        cpx #240
        bne @agua
        rts

; ---- paletas: A/X = 22 colores (21 del twister y el fondo) ----
_tw_pal_load:
        sta ptr1
        stx ptr1+1
        ldy #0
        ldx #0
@pal:   lda pal_ent,x
        sta PAL_PTR
        jsr @tres
        inx
        cpx #7
        bne @pal
        lda #15                 ; BG_COLOR (paleta 3, color 3)
        sta PAL_PTR
        lda (ptr1),y
        sta PAL_LO
        iny
        lda (ptr1),y
        sta PAL_HI
        rts
@tres:  lda #3
        sta tmp1
@c:     lda (ptr1),y
        sta PAL_LO
        iny
        lda (ptr1),y
        sta PAL_HI              ; escribe y avanza el puntero de paleta
        iny
        dec tmp1
        bne @c
        rts

; ---- IRQ de linea (A, X, Y ya guardados): paletas del agua ----
; No usa ptr1/tmp*: la IRQ puede llegar en medio de codigo C.
_tw_irq:
        ldy #0
        ldx #0
@ip:    lda pal_ent,x
        sta PAL_PTR
        lda _tw_wpal,y
        sta PAL_LO
        lda _tw_wpal+1,y
        sta PAL_HI
        lda _tw_wpal+2,y
        sta PAL_LO
        lda _tw_wpal+3,y
        sta PAL_HI
        lda _tw_wpal+4,y
        sta PAL_LO
        lda _tw_wpal+5,y
        sta PAL_HI
        tya
        clc
        adc #6
        tay
        inx
        cpx #7
        bne @ip
        lda #15
        sta PAL_PTR
        lda _tw_wpal+42
        sta PAL_LO
        lda _tw_wpal+43
        sta PAL_HI
        rts
