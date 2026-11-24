; void vc_load_tiles(uint8_t tile_base, uint8_t count,
;                    const uint8_t *pat0, const uint8_t *pat1)
        .include "vc.inc"
        .import vc_patwr
        .export _vc_load_tiles
_vc_load_tiles:
        sta ptr2
        stx ptr2+1
        jsr popax
        sta ptr1
        stx ptr1+1
        jsr popa
        sta tmp2                ; count
        jsr popa
        sta tmp3                ; tile
        lda tmp2
        beq @fin
@loop:  lda tmp3
        ldy #AREA_PAT_BG0 >> 3
        jsr vc_patwr
        ldx #2                  ; ptr2 y luego ptr1 += 8 (son contiguos)
@add:   lda ptr1,x
        clc
        adc #8
        sta ptr1,x
        bcc @nc
        inc ptr1+1,x
@nc:    dex
        dex
        bpl @add
        inc tmp3
        dec tmp2
        bne @loop
@fin:   rts
