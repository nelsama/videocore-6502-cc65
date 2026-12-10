; Tabla de scroll por linea ($D819-$D81C)
;
; void vc_line_scroll_enable(uint8_t ejes)
;       ejes = VC_LS_X | VC_LS_Y (0 = apagada: scroll y bandas como siempre)
; void vc_line_scroll_set(uint8_t eje, uint8_t linea, uint16_t valor)
; void vc_line_scroll_load(uint8_t eje, uint8_t primera, uint8_t cuantas,
;                          const uint16_t *valores)
; void vc_line_scroll_fill(uint8_t eje, uint16_t valor)     (las 256 entradas)
;
;   eje = VC_LS_X (1) o VC_LS_Y (2). LS_HI ($D81C) escribe la entrada y avanza
;   LS_LINE solo, asi que load/fill solo fijan la linea una vez.
        .include "vc.inc"
        .export _vc_line_scroll_enable, _vc_line_scroll_set
        .export _vc_line_scroll_load, _vc_line_scroll_fill, _vc_line_scroll_run

_vc_line_scroll_enable:
        and #$03
        sta VID_LS_CTRL
        rts

; eje en A -> tmp3 = $80 si es la tabla Y, $00 si es la X
sel_eje:
        and #$02
        beq @x
        lda #$80
@x:     sta tmp3
        rts

; escribe tmp1 (lo) / tmp2 (hi) en la entrada actual de la tabla tmp3
put:    lda tmp1
        sta VID_LS_LO
        lda tmp2
        and #$07
        ora tmp3
        sta VID_LS_HI
        rts

_vc_line_scroll_set:
        sta tmp1                ; valor (A/X)
        stx tmp2
        jsr popa                ; linea
        sta VID_LS_LINE
        jsr popa                ; eje
        jsr sel_eje
        jmp put

; void vc_line_scroll_run(uint8_t eje, uint8_t primera, uint8_t cuantas,
;                         uint16_t valor)   (core Fase 28)
;   El mismo valor en 'cuantas' lineas seguidas (0 = 256, sin pasar de la 255)
;   con una sola escritura: LS_COUNT, y lo deja en 1 al salir (las demas
;   funciones de la tabla escriben de a una linea).
_vc_line_scroll_run:
        sta tmp1                ; valor (A/X)
        stx tmp2
        jsr popa                ; cuantas
        sta VID_LS_COUNT
        jsr popa                ; primera
        sta VID_LS_LINE
        jsr popa                ; eje
        jsr sel_eje
        jsr put
        lda #1
        sta VID_LS_COUNT
        rts

_vc_line_scroll_fill:
        sta tmp1
        stx tmp2
        jsr popa                ; eje
        jsr sel_eje
        lda #0
        sta VID_LS_LINE
        ldy #0                  ; 256 escrituras (LS_LINE satura en 255)
@loop:  jsr put
        dey
        bne @loop
        rts

_vc_line_scroll_load:
        sta ptr1                ; valores
        stx ptr1+1
        jsr popa
        sta tmp4                ; cuantas
        jsr popa
        sta VID_LS_LINE         ; primera
        jsr popa                ; eje
        jsr sel_eje
        lda tmp4
        beq @fin
        ldy #0
@loop:  lda (ptr1),y
        sta VID_LS_LO
        iny
        lda (ptr1),y
        and #$07
        ora tmp3
        sta VID_LS_HI
        iny
        bne @nc
        inc ptr1+1              ; mas de 128 entradas: siguiente pagina
@nc:    dec tmp4
        bne @loop
@fin:   rts
