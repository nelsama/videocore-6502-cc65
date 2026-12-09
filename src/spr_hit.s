; ============================================================================
; spr_hit.s - Colision sprite <-> sprite ($D821-$D824 y $D826-$D827)
; ============================================================================
;   uint8_t vc_spr_hit(uint8_t n);  distinto de 0 si el sprite n (0-47) toco
;                                   a otro sprite en el frame anterior
; Los bytes de los sprites 32-47 estan despues de FADE ($D825): n/8 = 4 y 5
; se leen en $D826 y $D827.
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
        and #7
        cmp #4
        bcc @byte
        adc #0                  ; C = 1: 4 -> 5, 5 -> 6 (salta $D825)
@byte:  tay
        lda VID_SPR_COLL,y
        and bits,x
        ldx #0
        rts

        .rodata
bits:   .byte $01, $02, $04, $08, $10, $20, $40, $80
