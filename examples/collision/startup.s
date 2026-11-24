; ============================================
; startup.s - Código de inicio para programas C
; ============================================
; Inicializa el runtime CC65 para programas cargados en RAM
; Se ejecuta desde $0800
; ============================================

.export _init
.export __STARTUP__ : absolute = 1

.import _main
.import __BSS_RUN__, __BSS_SIZE__
.import __STACKSTART__
.importzp c_sp, ptr1

.segment "STARTUP"

_init:
    ; Deshabilitar interrupciones durante init
    sei
    cld

    ; Inicializar stack pointer del 6502
    ldx #$FF
    txs

    ; Inicializar stack pointer de CC65 (software stack)
    ; El tope lo define programa.cfg ($7FFF)
    lda #<__STACKSTART__
    sta c_sp
    lda #>__STACKSTART__
    sta c_sp+1

    ; Inicializar BSS a ceros (ptr1 del runtime: no gasta Zero Page)
    lda #<__BSS_RUN__
    sta ptr1
    lda #>__BSS_RUN__
    sta ptr1+1
    lda #0
    tay
    ldx #>__BSS_SIZE__
    beq @resto
@pagina:                    ; paginas completas
    sta (ptr1),y
    iny
    bne @pagina
    inc ptr1+1
    dex
    bne @pagina
@resto:                     ; bytes sueltos (aqui Y = 0)
    cpy #<__BSS_SIZE__
    beq @listo
    sta (ptr1),y
    iny
    bne @resto
@listo:

    ; Llamar a main
    jsr _main

    ; Si main retorna, saltar al monitor en ROM
    jmp $8000
