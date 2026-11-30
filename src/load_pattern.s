; void vc_load_bg_pattern(uint8_t tile, const uint8_t *plan0, const uint8_t *plan1)
; void vc_load_spr_pattern(uint8_t spr, const uint8_t *plan0, const uint8_t *plan1)
        .include "vc.inc"
        .export _vc_load_bg_pattern, _vc_load_spr_pattern, vc_patwr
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
;   Sprites 0-127: dir_alta llega a 3 (bits 1:0 de $D801).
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
