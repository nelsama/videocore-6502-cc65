; void vc_sprite16_set(uint8_t first, uint16_t x, uint8_t y,
;                      uint8_t tile0, uint8_t flags)
;   4 sprites: (x,y) (x+8,y) (x,y+8) (x+8,y+8), tile0..tile0+3, COLL = centro.
        .include "vc.inc"
        .import oam_write
        .export _vc_sprite16_set
xlo     = ptr1
xhi     = ptr1+1
sy      = ptr2
stile   = ptr2+1
sflags  = ptr3
xt      = ptr3+1
_vc_sprite16_set:
        and #<(~VC_SPR_XBIT8)   ; el bit 8 de X lo pone la rutina; el bit 3
                                ; (paleta alta, 4-7) se respeta
        sta sflags
        jsr popa
        sta stile
        jsr popa
        sta sy
        jsr popax
        sta xlo
        stx xhi
        jsr popa
        sta VC_SPRIDX
        jsr fila
        lda sy
        clc
        adc #8
        sta sy
fila:   lda #0
        jsr cuad
        lda #8
cuad:   clc                     ; A = desplazamiento en X
        adc xlo
        pha
        lda #0
        sta VC_FIELD
        adc xhi                 ; C sigue siendo el acarreo de X
        sta xt
        pla
        jsr oam_write           ; X
        lda sy
        jsr oam_write           ; Y
        lda stile
        inc stile
        jsr oam_write           ; TILE
        lda sflags
        ldx xt
        beq @nb
        ora #VC_SPR_XBIT8
@nb:    jsr oam_write           ; FLAGS
        lda #$24
        jsr oam_write           ; COLL = centro
        inc VC_SPRIDX
        rts
