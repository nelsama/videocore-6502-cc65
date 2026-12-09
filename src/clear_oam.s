; void vc_clear_oam(void)   Y = 248 y COLL = 0 en los 48 sprites
;   (con el core de 32 sprites, las direcciones 160-239 no hacen nada)
        .include "vc.inc"
        .export _vc_clear_oam
_vc_clear_oam:
        lda #AREA_OAM
        sta VID_ADDR_HI
        ldx #0
@loop:  inx
        stx VID_ADDR_LO         ; Y
        lda #VC_SPR_DISABLED
        sta VID_DATA
        inx
        inx
        inx
        stx VID_ADDR_LO         ; COLL
        lda #0
        sta VID_DATA
        inx
        cpx #240
        bne @loop
        rts
