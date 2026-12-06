; ============================================================================
; stars.s - Paso del campo de estrellas (escenas 1 y 5 de AURORA)
; ============================================================================
; Para cada una de las 240 lineas logicas:
;   - linea de estrellas: pos += spd (8.8) y su scroll X es la parte entera
;   - linea fija: su scroll X es fix_lo/fix_hi (lo pone la escena)
; y lo escribe directamente en la tabla de scroll X por linea ($D81A-$D81C):
; LS_HI escribe la entrada y avanza la linea sola. ~40 ciclos por linea.
; ============================================================================
        .export _starfield_step
        .export _pos_lo, _pos_hi, _spd_lo, _spd_hi, _fija, _fix_lo, _fix_hi

LS_LINE = $D81A
LS_LO   = $D81B
LS_HI   = $D81C                 ; bits 2:0 = bits 10:8, bit 7 = 0 (tabla X)

        .bss
_pos_lo: .res 240
_pos_hi: .res 240
_spd_lo: .res 240
_spd_hi: .res 240
_fija:   .res 240
_fix_lo: .res 240
_fix_hi: .res 240

        .code
_starfield_step:
        lda #0
        sta LS_LINE
        ldx #0
@lin:   lda _fija,x
        bne @fija
        clc
        lda _pos_lo,x
        adc _spd_lo,x
        sta _pos_lo,x
        lda _pos_hi,x
        adc _spd_hi,x
        sta _pos_hi,x
        sta LS_LO
        lda #0
        sta LS_HI
        inx
        cpx #240
        bne @lin
        rts
@fija:  lda _fix_lo,x
        sta LS_LO
        lda _fix_hi,x
        and #$07
        sta LS_HI
        inx
        cpx #240
        bne @lin
        rts
