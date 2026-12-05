; ============================================================================
; fade.s - Fundido a negro o a blanco por hardware (registro $D825, Fase 24)
; ============================================================================
;   void vc_fade(uint8_t valor);       escribe FADE: bits 3:0 = nivel (0 normal,
;                                      15 negro o blanco), bit 4 = a blanco
;   void vc_fade_out(uint8_t frames);  sube el nivel hasta 15, un paso cada
;                                      'frames' VBLANK (0 = 1)
;   void vc_fade_in(uint8_t frames);   baja el nivel hasta 0
;   uint8_t vc_fade_level;             ultimo valor escrito (con el bit 4)
; El core aplica el nivel al empezar el VBLANK siguiente. Las rutinas de
; fundido esperan el VBLANK leyendo STATUS (no necesitan la IRQ instalada).
; ============================================================================
        .include "vc.inc"
        .export _vc_fade, _vc_fade_out, _vc_fade_in, _vc_fade_level
        .import _vc_wait_vblank, _vc_wait_vblank_end
        .importzp tmp1

        .bss
_vc_fade_level: .res 1

        .code
_vc_fade:
        and #$1F
        sta _vc_fade_level
        sta VID_FADE
        rts

_vc_fade_out:
        jsr frames
@l:     lda _vc_fade_level
        and #$0F
        cmp #$0F
        beq @fin
        jsr espera
        inc _vc_fade_level              ; nivel < 15: no toca el bit 4
        lda _vc_fade_level
        sta VID_FADE
        jmp @l
@fin:   rts

_vc_fade_in:
        jsr frames
@l:     lda _vc_fade_level
        and #$0F
        beq @fin
        jsr espera
        dec _vc_fade_level              ; nivel > 0: no toca el bit 4
        lda _vc_fade_level
        sta VID_FADE
        jmp @l
@fin:   rts

; A = frames por paso (0 -> 1), en tmp1
frames: cmp #0
        bne :+
        lda #1
:       sta tmp1
        rts

; espera tmp1 VBLANK (sale de uno y entra en el siguiente)
espera: ldx tmp1
@e:     jsr _vc_wait_vblank_end
        jsr _vc_wait_vblank
        dex
        bne @e
        rts
