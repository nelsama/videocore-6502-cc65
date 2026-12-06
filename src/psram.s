; ============================================================================
; psram.s - Bancos de PSRAM: 4 MB por puerto y por ventana ($C060-$C06F)
; ============================================================================
;   void     ps_seek(uint32_t dir);                 puntero del puerto
;   uint32_t ps_tell(void);
;   void     ps_write(const void *src, uint16_t n); RAM -> PSRAM (avanza)
;   void     ps_read(void *dst, uint16_t n);        PSRAM -> RAM (avanza)
;   void     ps_fill(uint8_t v, uint16_t n);        rellena (avanza)
;   void     ps_to_vram(uint16_t vdir, uint16_t n); PSRAM -> mapa/atributos
;   void     ps_window(uint16_t banco);             $E000-$EFFF = banco (0-1023)
; Unos 20 ciclos por byte. Una IRQ que use el puerto debe guardar el puntero.
; ============================================================================
        .include "vc.inc"
        .importzp sreg
        .export _ps_seek, _ps_tell, _ps_write, _ps_read, _ps_fill
        .export _ps_to_vram, _ps_window

_ps_seek:
        sta PS_PTR
        stx PS_PTR+1
        lda sreg
        sta PS_PTR+2
        rts

_ps_tell:
        lda PS_PTR+2
        sta sreg
        lda #0
        sta sreg+1
        lda PS_PTR
        ldx PS_PTR+1
        rts

_ps_window:
        sta PS_WIN
        stx PS_WIN+1
        rts

; n en A/X -> tmp1 = paginas completas, tmp2 = resto; puntero en ptr1
cuenta: sta tmp2
        stx tmp1
        jsr popax
        sta ptr1
        stx ptr1+1
        ldy #0
        rts

_ps_write:
        jsr cuenta
        ldx tmp1
        beq @resto
@pag:   lda (ptr1),y
        sta PS_DATA
        iny
        bne @pag
        inc ptr1+1
        dex
        bne @pag
@resto: ldx tmp2
        beq @fin
@b:     lda (ptr1),y
        sta PS_DATA
        iny
        dex
        bne @b
@fin:   rts

_ps_read:
        jsr cuenta
        ldx tmp1
        beq @resto
@pag:   lda PS_DATA
        sta (ptr1),y
        iny
        bne @pag
        inc ptr1+1
        dex
        bne @pag
@resto: ldx tmp2
        beq @fin
@b:     lda PS_DATA
        sta (ptr1),y
        iny
        dex
        bne @b
@fin:   rts

_ps_fill:
        sta tmp2
        stx tmp1
        jsr popa
        ldx tmp1
        beq @resto
        ldy #0
@pag:   sta PS_DATA
        iny
        bne @pag
        dex
        bne @pag
@resto: ldx tmp2
        beq @fin
@b:     sta PS_DATA
        dex
        bne @b
@fin:   rts

; vdir: byte alto = valor de $D801 (area | dir 10:8), byte bajo = $D800.
; Sirve para el mapa y los atributos (las direcciones siguen de 1 en 1).
_ps_to_vram:
        jsr cuenta              ; ptr1 = vdir, tmp1/tmp2 = n
        ldy ptr1                ; Y = direccion baja
        lda ptr1+1
        sta VID_ADDR_HI
        ldx tmp2
        beq @n0
        inc tmp1                ; resto != 0: una vuelta mas de X
@n0:    lda tmp1
        beq @fin               ; n = 0
@b:     sty VID_ADDR_LO
        lda PS_DATA
        sta VID_DATA
        iny
        bne @nc
        inc ptr1+1
        lda ptr1+1
        sta VID_ADDR_HI
@nc:    dex
        bne @b
        dec tmp1
        bne @b
@fin:   rts
