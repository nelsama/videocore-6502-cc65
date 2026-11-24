; void vc_pal_set(uint8_t entrada, uint16_t rgb444)
        .include "vc.inc"
        .export _vc_pal_set
_vc_pal_set:
        pha
        jsr popa                ; conserva X
        sta VID_PAL_PTR
        pla
        sta VID_PAL_LO
        stx VID_PAL_HI          ; escribe la entrada y PAL_PTR++
        rts
