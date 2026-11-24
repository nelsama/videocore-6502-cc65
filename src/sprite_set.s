; void vc_sprite_set(uint8_t spr, const vc_sprite_t *s)   los 5 campos
        .include "vc.inc"
        .import oam_write
        .export _vc_sprite_set
_vc_sprite_set:
        sta ptr1
        stx ptr1+1
        jsr popa
        sta VC_SPRIDX
        ldy #0
        sty VC_FIELD
@loop:  lda (ptr1),y
        jsr oam_write
        ldy VC_FIELD
        cpy #5
        bne @loop
        rts
