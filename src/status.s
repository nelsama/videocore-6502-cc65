; uint8_t vc_status(void)
        .include "vc.inc"
        .export _vc_status
_vc_status:
        lda VID_STATUS
        ldx #0
        rts
