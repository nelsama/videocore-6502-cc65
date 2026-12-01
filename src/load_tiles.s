; void vc_load_tiles(uint8_t tile_base, uint8_t count,
;                    const uint8_t *pat0, const uint8_t *pat1)
; void vc_load_tiles_bank(uint8_t banco, uint8_t tile_base, uint8_t count,
;                         const uint8_t *pat0, const uint8_t *pat1)
;   banco 0 = tiles 0-255, banco 1 = tiles 256-511. vc_load_tiles() = banco 0.
;   No cruza de banco: tile_base + count debe ser <= 256.
        .include "vc.inc"
        .import vc_patwr
        .export _vc_load_tiles, _vc_load_tiles_bank
_vc_load_tiles_bank:
        jsr args
        jsr popa                ; banco
        ldy #AREA_PAT_BG0 >> 3
        lsr a
        bcc @b0
        ldy #AREA_PAT_BG0_B1 >> 3
@b0:    sty tmp4
        jmp go
_vc_load_tiles:
        jsr args
        lda #AREA_PAT_BG0 >> 3
        sta tmp4
go:     lda tmp2
        beq @fin
@loop:  lda tmp3
        ldy tmp4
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

; args: ptr2 = pat1 (A/X), ptr1 = pat0, tmp2 = count, tmp3 = tile_base
args:   sta ptr2
        stx ptr2+1
        jsr popax
        sta ptr1
        stx ptr1+1
        jsr popa
        sta tmp2                ; count
        jsr popa
        sta tmp3                ; tile
        rts
