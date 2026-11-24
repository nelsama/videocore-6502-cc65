; void vc_wait_setup(void)   espera BUSY=0 (bit 0 de $D817)
        .include "vc.inc"
        .export _vc_wait_setup
_vc_wait_setup:
        lda VID_SETUP_ST
        lsr a
        bcs _vc_wait_setup
        rts
