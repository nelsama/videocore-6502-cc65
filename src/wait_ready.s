; void vc_wait_ready(void)
        .include "vc.inc"
        .export _vc_wait_ready
_vc_wait_ready:
        lda VID_STATUS
        and #ST_READY
        beq _vc_wait_ready
        rts
