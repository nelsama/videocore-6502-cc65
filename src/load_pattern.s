; void vc_load_bg_pattern(uint8_t tile, const uint8_t *plan0, const uint8_t *plan1)
; void vc_load_bg_pattern_bank(uint8_t banco, uint8_t tile,
;                              const uint8_t *plan0, const uint8_t *plan1)
; void vc_load_spr_pattern(uint8_t spr, const uint8_t *plan0, const uint8_t *plan1)
;   banco 0 = tiles 0-255 (area $80/$A0), banco 1 = tiles 256-511 ($90/$B0).
;   vc_load_bg_pattern() es el banco 0. Sprites: patrones 0-255.
        .include "vc.inc"
        .export _vc_load_bg_pattern, _vc_load_bg_pattern_bank
        .export _vc_load_spr_pattern, vc_patwr
_vc_load_bg_pattern_bank:
        sta ptr2                ; plano 1
        stx ptr2+1
        jsr popax
        sta ptr1                ; plano 0
        stx ptr1+1
        jsr popa                ; tile
        sta tmp2
        jsr popa                ; banco
        ldy #AREA_PAT_BG0 >> 3
        lsr a                   ; C = bit 0 del banco
        bcc @b0
        ldy #AREA_PAT_BG0_B1 >> 3
@b0:    lda tmp2
        jmp vc_patwr
_vc_load_spr_pattern:
        ldy #AREA_PAT_SPR0 >> 3
        SKIP2
_vc_load_bg_pattern:
        ldy #AREA_PAT_BG0 >> 3
        sty tmp1
        sta ptr2                ; plano 1
        stx ptr2+1
        jsr popax
        sta ptr1                ; plano 0
        stx ptr1+1
        jsr popa                ; indice
        ldy tmp1
; vc_patwr: A = indice, Y = area>>3, ptr1/ptr2 = planos. Destruye tmp1.
;   El indice (0-255) * 8 ocupa 11 bits: los 3 altos van a $D801 bits 2:0.
;   area|dir_alta = (area>>3):indice << 3 ; dir_baja = indice << 3 (0 en 2:0)
vc_patwr:
        sty tmp1
        ldy #3
@shl:   asl a
        rol tmp1
        dey
        bne @shl                ; al salir Y = 0
        tax
@loop:  stx VID_ADDR_LO
        lda tmp1
        sta VID_ADDR_HI
        lda (ptr1),y
        sta VID_DATA
        lda tmp1
        ora #$20                ; plano 1
        sta VID_ADDR_HI
        lda (ptr2),y
        sta VID_DATA
        inx
        iny
        cpy #8
        bne @loop
        rts
