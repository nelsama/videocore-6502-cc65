; void vc_sprite_disable(uint8_t spr)
;   Y=248 solo apaga el DIBUJADO: el barrido de colision no filtra por Y. Por
;   eso tambien X=0, FLAGS=0 y COLL=0: el punto cae en la fila 31, columna 0
;   (no la marques como solida).
        .include "vc.inc"
        .import oam_write
        .export _vc_sprite_disable
_vc_sprite_disable:
        sta VC_SPRIDX
        lda #0
        sta VC_FIELD
        jsr oam_write           ; X = 0
        lda #VC_SPR_DISABLED
        jsr oam_write           ; Y
        inc VC_FIELD            ; salta TILE
        lda #0
        jsr oam_write           ; FLAGS
        lda #0
        jmp oam_write           ; COLL
