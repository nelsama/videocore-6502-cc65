; void vc_wait_vblank(void)   espera a ENTRAR en VBLANK (bit 7 = 1)
        .include "vc.inc"
        .export _vc_wait_vblank
_vc_wait_vblank:
        bit VID_STATUS
        bpl _vc_wait_vblank
        rts
