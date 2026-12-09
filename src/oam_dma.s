; void vc_oam_dma(const vc_sprite_t *oam)
;   Copia los 240 bytes de 'oam' (48 sprites x 5 campos, el formato de
;   vc_sprite_t) a la OAM sombra ($D900-$D9EF) y pide la copia a la OAM
;   ($D81D), que el hardware hace al empezar el proximo VBLANK. ~1 ms.
;   Con el core de 32 sprites, los bytes 160-239 no van a ningun lado.
; void vc_oam_commit(void)
;   Solo pide la copia (para quien escribe la sombra directamente).
;   Necesitan el core con OAM sombra; en uno anterior no hacen nada.
        .include "vc.inc"
        .importzp ptr1
        .export _vc_oam_dma, _vc_oam_commit
_vc_oam_dma:
        sta ptr1
        stx ptr1+1
        ldy #239
@copia: lda (ptr1),y
        sta VID_OAM_SHADOW,y
        dey
        bne @copia
        lda (ptr1),y            ; Y = 0
        sta VID_OAM_SHADOW
_vc_oam_commit:
        sta VID_OAM_COMMIT      ; cualquier valor: pide la copia
        rts
