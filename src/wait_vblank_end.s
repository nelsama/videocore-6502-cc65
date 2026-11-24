; void vc_wait_vblank_end(void)   espera a SALIR de VBLANK
        .include "vc.inc"
        .export _vc_wait_vblank_end
_vc_wait_vblank_end:
        bit VID_STATUS
        bmi _vc_wait_vblank_end
        rts
