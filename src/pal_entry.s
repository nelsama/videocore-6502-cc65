; vc_pal_entry (uso interno de vc_pal_set_bg/spr y vc_pal_load_bg/spr)
;   Entrada: A = paleta, tmp1 = base (0 fondo / 16 sprite, + color)
;            La paleta vale 0-7, o $08-$0B (codificacion de FLAGS de sprite:
;            VC_SPPAL_4..7, bit 3 = paleta alta), que se trata como 4-7.
;   Salida : A = paleta*4 + tmp1, y +16 si paleta >= 4. Conserva X e Y.
;   Mapa de PAL_PTR (6 bits):
;     0-15 fondo 0-3 | 16-31 sprite 0-3 | 32-47 fondo 4-7 | 48-63 sprite 4-7
        .include "vc.inc"
        .export vc_pal_entry
vc_pal_entry:
        and #$0F
        cmp #$08
        bcc @norm               ; 0-7: tal cual
        and #$03                ; $08-$0B -> 4-7
        ora #$04
@norm:  asl a
        asl a                   ; paleta*4 (0-28), C = 0
        cmp #16
        bcc @lo
        adc #15                 ; C = 1 -> +16 (paletas 4-7)
@lo:    clc
        adc tmp1
        rts
