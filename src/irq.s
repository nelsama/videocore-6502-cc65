; ============================================================================
; irq.s - IRQ de video: manejador, contador de frames e IRQ de linea
; ============================================================================
; Necesita el monitor v3.6.0 o posterior: la IRQ salta por el vector en RAM
; IRQ_VEC ($077E). Con un monitor anterior la IRQ no llega al programa.
;
;   void    vc_irq_install(void);   instala el manejador y activa la IRQ de VBLANK
;   void    vc_irq_remove(void);    la quita y deja el vector anterior
;   uint8_t vc_wait_frame(void);    espera el siguiente VBLANK; devuelve cuantos
;                                   frames pasaron desde la llamada anterior
;   void    vc_irq_line(uint8_t linea, void (*rutina)(void));
;                                   IRQ en la linea logica (0..239); rutina = 0
;                                   la desactiva
;   extern volatile uint8_t vc_frames;   +1 en cada VBLANK
;
; El manejador guarda A, X e Y, hace el acuse en IRQ_STAT y, si la IRQ no era
; del video (timer, UART...), sigue por el vector que habia antes.
; La rutina de linea se llama desde la IRQ: ensamblador, sin el runtime de C
; (no puede usar el stack de cc65 ni sus variables de pagina cero).
; ============================================================================
        .include "vc.inc"
        .export _vc_irq_install, _vc_irq_remove, _vc_wait_frame, _vc_irq_line
        .export _vc_frames

        .bss
_vc_frames:     .res 1
visto:          .res 1          ; vc_frames en la ultima vc_wait_frame
ctrl:           .res 1          ; copia de IRQ_CTRL (es de solo escritura)
hook:           .res 2          ; rutina de la IRQ de linea
previo:         .res 2          ; vector anterior

        .code
manejador:
        pha
        txa
        pha
        tya
        pha
        lda VID_IRQ_STAT
        and ctrl                ; solo las habilitadas (las otras tambien se
        beq @otra               ; marcan): ninguna -> no es del video
        sta VID_IRQ_STAT        ; acuse
        lsr a                   ; bit0 VBLANK -> C
        bcc @linea
        inc _vc_frames
@linea: lsr a                   ; bit1 LINEA -> C
        bcc @fin
        jsr @llama
@fin:   pla
        tay
        pla
        tax
        pla
        rti
@llama: jmp (hook)
@otra:  pla
        tay
        pla
        tax
        pla
        jmp (previo)

_vc_irq_install:
        php
        sei
        lda IRQ_VEC
        cmp #<manejador
        bne @guarda
        lda IRQ_VEC+1
        cmp #>manejador
        beq @ya                 ; ya instalado: no pisar 'previo'
@guarda:
        lda IRQ_VEC
        sta previo
        lda IRQ_VEC+1
        sta previo+1
        lda #<manejador
        sta IRQ_VEC
        lda #>manejador
        sta IRQ_VEC+1
@ya:    lda #3
        sta VID_IRQ_STAT        ; nada pendiente de antes
        lda _vc_frames
        sta visto
        lda ctrl
        ora #1
        sta ctrl
        sta VID_IRQ_CTRL
        plp
        cli
        rts

_vc_irq_remove:
        sei
        lda #0
        sta ctrl
        sta VID_IRQ_CTRL
        lda #3
        sta VID_IRQ_STAT
        lda IRQ_VEC
        cmp #<manejador
        bne @fin
        lda IRQ_VEC+1
        cmp #>manejador
        bne @fin
        lda previo
        sta IRQ_VEC
        lda previo+1
        sta IRQ_VEC+1
@fin:   cli
        rts

_vc_wait_frame:
@espera:
        lda _vc_frames
        cmp visto
        beq @espera
        tax                     ; valor leido: sera el nuevo 'visto'
        sec
        sbc visto
        stx visto
        ldx #0
        rts

; void vc_irq_line(uint8_t linea, void (*rutina)(void))  rutina en A/X
_vc_irq_line:
        php
        sei
        sta hook
        stx hook+1
        ora hook+1
        beq @off
        lda ctrl
        ora #2
        bne @pon
@off:   lda ctrl
        and #<~2
@pon:   sta ctrl
        jsr popa                ; linea
        sta VID_IRQ_LINE
        lda #2
        sta VID_IRQ_STAT        ; sin una de linea vieja pendiente
        lda ctrl
        sta VID_IRQ_CTRL
        plp
        rts
