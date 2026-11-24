; void vc_oam_put(uint8_t spr, uint8_t field, uint8_t data)
;
; oam_write: escribe A en el campo VC_FIELD del sprite VC_SPRIDX e incrementa
;   VC_FIELD. Destruye A. (Con TEST_HOOKS la aporta el test.)
        .include "vc.inc"
        .export _vc_oam_put
.ifdef TEST_HOOKS
        .import oam_write
.else
        .export oam_write
.endif
_vc_oam_put:
        pha
        jsr popa
        sta VC_FIELD
        jsr popa
        sta VC_SPRIDX
        pla
.ifdef TEST_HOOKS
        jmp oam_write
.else
oam_write:
        pha
        lda VC_SPRIDX
        asl a
        asl a
        clc
        adc VC_SPRIDX           ; *5
        clc
        adc VC_FIELD
        sta VID_ADDR_LO
        lda #AREA_OAM
        sta VID_ADDR_HI
        pla
        sta VID_DATA
        inc VC_FIELD
        rts
.endif
