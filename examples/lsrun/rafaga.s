; rafaga.s - Peticiones a la tabla lo mas seguidas posible (llena la cola)
;
; void rafaga(void)
;   Con la tabla X e Y activas, escribe con 8 ciclos entre peticiones:
;     1. X, lineas 0-255 = 0     (LS_COUNT = 0: 256 lineas, 9,5 us en el core)
;     2. Y, lineas 0-255 = 0
;     3. X, linea 239 = 36       (LS_COUNT = 1)
;     4. Y, linea 239 = 0
;     5. X, linea 240 = 7
;     6. X, linea 241 = 7
;   Las 2-6 llegan mientras el core todavia copia la 1: quedan en la cola (4
;   lugares). Si alguna se perdiera, la linea 239 no quedaria como se espera.
        .export _rafaga

LS_LINE  = $D81A
LS_LO    = $D81B
LS_HI    = $D81C
LS_COUNT = $D828

_rafaga:
        lda #0
        sta LS_COUNT            ; 256 lineas
        sta LS_LINE
        sta LS_LO
        sta LS_HI               ; 1: X = 0 en 0-255
        ldx #0
        stx LS_LINE
        ldy #$80
        sty LS_HI               ; 2: Y = 0 en 0-255 (8 ciclos despues)
        lda #1
        sta LS_COUNT
        lda #239
        sta LS_LINE
        lda #36
        sta LS_LO
        stx LS_HI               ; 3: X[239] = 36
        lda #239
        sta LS_LINE
        stx LS_LO
        sty LS_HI               ; 4: Y[239] = 0
        lda #7
        sta LS_LO
        stx LS_HI               ; 5: X[240] = 7 (LS_LINE ya va en 240)
        stx LS_HI               ; 6: X[241] = 7
        rts
