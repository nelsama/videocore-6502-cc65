; rapido.s - Lecturas del puerto lo mas seguidas posible (peor caso de tiempo)
;
; void rapido(uint8_t *r)   r[0] = $D802 leido 4 ciclos despues de fijar la
;   direccion (celda 0 del tilemap); r[1..3] = tres LDA/LDX/LDY $D82F seguidos
;   (4 ciclos entre lecturas: celdas 1, 2, 3). VID_STEP debe valer 1.
        .export _rapido
        .importzp ptr1

        .code
_rapido:
        sta ptr1
        stx ptr1+1
        lda #0
        sta $D800
        sta $D801               ; tilemap, direccion 0
        lda $D802               ; 4 ciclos despues de fijar la direccion: celda 0
        pha
        lda #1
        sta $D800               ; direccion 1
        lda $D82F               ; celda 1 (y avanza a 2)
        ldx $D82F               ; celda 2
        ldy $D82F               ; celda 3
        sty tmp
        ldy #1
        sta (ptr1),y
        iny
        txa
        sta (ptr1),y
        iny
        lda tmp
        sta (ptr1),y
        pla
        ldy #0
        sta (ptr1),y
        rts

        .bss
tmp:    .res 1
