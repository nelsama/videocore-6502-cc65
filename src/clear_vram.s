; void vc_clear_vram(void)
;   Setup por hardware ($D816): limpia tilemap, atributos, patrones de fondo 0-7
;   y de sprite 0-2, y re-expande la fuente. El setup NO toca el OAM: se apaga
;   aparte. Espera a BUSY=0 porque mientras tanto el core ignora las escrituras.
        .include "vc.inc"
        .import _vc_wait_setup, _vc_clear_oam
        .export _vc_clear_vram
_vc_clear_vram:
        lda #1
        sta VID_SETUP
        jsr _vc_wait_setup
        jmp _vc_clear_oam
