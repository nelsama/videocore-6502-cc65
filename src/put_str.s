; void vc_put_str(uint8_t col, uint8_t row, const char *s)
; void vc_put_str_pal(uint8_t col, uint8_t row, const char *s, uint8_t paleta)
;   Envuelve en la columna 40. vc_put_str no toca los atributos.
        .include "vc.inc"
        .import vc_cellwr, vc_cellnext
        .export _vc_put_str, _vc_put_str_pal
_vc_put_str_pal:
        and #$07                ; paleta de fondo 0-7
        sta tmp1                ; atributo
        jsr popax
        jmp go
_vc_put_str:
        ldy #$FF
        sty tmp1                ; bit 7 = sin atributo
go:     sta ptr2
        stx ptr2+1
        jsr popa
        sta VC_ROW
        jsr popa
        sta VC_COL
@loop:  ldy #0
        lda (ptr2),y
        beq @fin
        ldx #AREA_TILEMAP
        jsr vc_cellwr
        lda tmp1
        bmi @sin
        ldx #AREA_ATTR
        jsr vc_cellwr
@sin:   inc ptr2
        bne @nc
        inc ptr2+1
@nc:    jsr vc_cellnext
        jmp @loop
@fin:   rts
