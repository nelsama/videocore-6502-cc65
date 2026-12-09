; ============================================================================
; mux.s - Multiplexado de sprites (escena 4 de AURORA)
; ============================================================================
; El core tiene 48 sprites. Para ver 96, la mitad de arriba sale de la OAM
; sombra (que el core copia a la OAM al empezar cada VBLANK) y, cuando el haz
; ya paso por ella, esta rutina reescribe los 48 sprites por el puerto
; indirecto con las posiciones de la mitad de abajo. La llama la IRQ de linea
; de la libreria (vc_irq_line), con A, X e Y ya guardados.
;
; _lowtab: 48 sprites x 4 bytes (X, Y, TILE, FLAGS); COLL no se toca.
; Tarda ~3400 ciclos de CPU (unas 16 lineas logicas: de la 116 a la ~132, antes
; del enjambre de abajo, que empieza en la 139).
; ============================================================================
        .export _mux_hook, _lowtab

VID_ADDR_LO = $D800
VID_ADDR_HI = $D801
VID_DATA    = $D802

        .bss
_lowtab: .res 192

        .code
_mux_hook:
        lda #$C0                ; area OAM, direccion alta 0
        sta VID_ADDR_HI
        ldx #0                  ; indice en _lowtab
        ldy #0                  ; direccion en la OAM (sprite*5 + campo)
@spr:   sty VID_ADDR_LO         ; X
        lda _lowtab,x
        sta VID_DATA
        iny
        inx
        sty VID_ADDR_LO         ; Y
        lda _lowtab,x
        sta VID_DATA
        iny
        inx
        sty VID_ADDR_LO         ; TILE
        lda _lowtab,x
        sta VID_DATA
        iny
        inx
        sty VID_ADDR_LO         ; FLAGS
        lda _lowtab,x
        sta VID_DATA
        iny
        iny                     ; COLL: sin cambios
        inx
        cpx #192
        bne @spr
        rts
