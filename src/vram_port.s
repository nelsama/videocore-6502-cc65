; ============================================================================
; vram_port.s - Puerto de VRAM con lectura y auto-incremento (core Fase 27)
; ============================================================================
;   void    vc_vram_step(uint8_t paso);     paso de $D82F (1 al arrancar; 64 =
;                                           una fila del mapa: columnas)
;   uint8_t vc_read(uint8_t area, uint16_t addr);   lee un byte por $D802
;   void    vc_write_n(uint8_t area, uint16_t addr, const uint8_t *src, uint8_t n);
;   void    vc_read_n (uint8_t area, uint16_t addr, uint8_t *dst, uint8_t n);
;                                           n bytes seguidos por $D82F (0 = 256)
; area = valor de $D801 sin la direccion: VC_AREA_TILEMAP ($00), _ATTR ($40),
; _PAT_BG ($80, banco 1 $90), _PAT_SPR ($C8). En los patrones los bloques van
; con los planos alternados (plano 0, plano 1, fila siguiente) y la direccion
; avanza tras el plano 1. Con el core anterior la lectura no responde.
; Las mismas funciones estan en la ROM (monitor v3.10.0, tabla V2).
; ============================================================================
        .include "vc.inc"
        .import popa, popax
        .importzp ptr1, tmp1, tmp2
        .export _vc_vram_step, _vc_read, _vc_write_n, _vc_read_n

_vc_vram_step:
        sta VID_STEP
        rts

_vc_read:
        sta VID_ADDR_LO
        stx tmp2
        jsr popa                ; area
        ora tmp2
        sta VID_ADDR_HI
        lda VID_DATA            ; el dato ya esta (lectura por adelantado)
        ldx #0
        rts

_vc_write_n:
        jsr fija
@w:     lda (ptr1),y
        sta VID_DATA_INC
        iny
        dex
        bne @w
        rts

_vc_read_n:
        jsr fija
@r:     lda VID_DATA_INC
        sta (ptr1),y
        iny
        dex
        bne @r
        rts

; A = n; pila: ptr, addr, area. Deja X = n (0 -> 256 vueltas), Y = 0.
fija:   sta tmp1
        jsr popax
        sta ptr1
        stx ptr1+1
        jsr popax               ; addr
        sta VID_ADDR_LO
        stx tmp2
        jsr popa                ; area
        ora tmp2
        sta VID_ADDR_HI
        ldx tmp1
        ldy #0
        rts
