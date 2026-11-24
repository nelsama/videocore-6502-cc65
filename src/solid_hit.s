; uint8_t vc_solid_hit(void)   0 o 1 (no la mascara). 1 frame de latencia.
        .include "vc.inc"
        .export _vc_solid_hit
_vc_solid_hit:
        lda VID_STATUS
        and #ST_SOLID
        beq @no
        lda #1
@no:    ldx #0
        rts
