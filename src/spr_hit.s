; ============================================================================
; spr_hit.s - Colision sprite <-> sprite (registros $D821-$D824)
; ============================================================================
;   uint8_t vc_spr_hit(uint8_t n);  distinto de 0 si el sprite n toco a otro
;                                   sprite en el frame anterior
; La mascara se actualiza al empezar cada VBLANK (pixeles opacos de dos sprites
; en el mismo punto). El flag global es el bit 3 de STATUS (VC_ST_SPRHIT).
; ============================================================================
        .include "vc.inc"
        .export _vc_spr_hit

_vc_spr_hit:
        tay
        and #7
        tax
        tya
        lsr a
        lsr a
        lsr a
        and #3
        tay
        lda VID_SPR_COLL,y
        and bits,x
        ldx #0
        rts

        .rodata
bits:   .byte $01, $02, $04, $08, $10, $20, $40, $80
