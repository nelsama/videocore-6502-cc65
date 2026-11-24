; void vc_sprite_move(uint8_t spr, uint16_t x, uint8_t y, uint8_t base_flags)
;   X, Y y FLAGS. El bit 8 de X manda sobre el bit 2 de base_flags.
        .include "vc.inc"
        .import oam_write
        .export _vc_sprite_move
_vc_sprite_move:
        and #<(~VC_SPR_XBIT8)
        sta ptr2                ; flags
        jsr popa
        sta ptr2+1              ; y
        jsr popax
        sta ptr1                ; x lo
        stx ptr1+1              ; x hi
        jsr popa
        sta VC_SPRIDX
        lda #0
        sta VC_FIELD
        lda ptr1
        jsr oam_write
        lda ptr2+1
        jsr oam_write
        inc VC_FIELD            ; salta TILE
        lda ptr2
        ldx ptr1+1
        beq @wr
        ora #VC_SPR_XBIT8
@wr:    jmp oam_write
