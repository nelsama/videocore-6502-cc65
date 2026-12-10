; ============================================================================
; vc.inc - Definiciones comunes de los modulos en ensamblador
; ============================================================================
; CONVENCION DE LLAMADA (cc65): el ULTIMO parametro llega en A (8 bits) o A/X
; (16 bits); los anteriores por el stack software (popa/popax, el mas cercano
; al ultimo sale primero). Retorno en A (o A/X).
;
; El puerto indirecto NO auto-incrementa, pero $D800/$D801 conservan su valor.
;
; Un archivo .s por funcion (o grupo que comparte codigo): el linker descarta
; por archivo .o, asi cada juego solo paga lo que usa.
;
; Con TEST_HOOKS los registros se redirigen a RAM ($F000+) para sim65.
; ============================================================================
        .include "vc_zp.inc"
        .import popa, popax

.ifdef TEST_HOOKS
VID_BASE        = $F000
.else
VID_BASE        = $D800
.endif
VID_ADDR_LO     = VID_BASE + $00
VID_ADDR_HI     = VID_BASE + $01
VID_DATA        = VID_BASE + $02
VID_STATUS      = VID_BASE + $03
VID_SCROLL_X_LO = VID_BASE + $04
VID_SCROLL_X_HI = VID_BASE + $05
VID_SCROLL_Y_LO = VID_BASE + $06
VID_SCROLL_Y_HI = VID_BASE + $07
VID_RASTER_L0   = VID_BASE + $09
VID_BAND2_X_LO  = VID_BASE + $0A
VID_BAND2_X_HI  = VID_BASE + $0B
VID_BAND2_Y_LO  = VID_BASE + $0C
VID_BAND2_Y_HI  = VID_BASE + $0D
VID_RASTER_L1   = VID_BASE + $0E
VID_PAL_PTR     = VID_BASE + $13
VID_PAL_LO      = VID_BASE + $14
VID_PAL_HI      = VID_BASE + $15
VID_SETUP       = VID_BASE + $16
VID_SETUP_ST    = VID_BASE + $17
VID_FONT_COLOR  = VID_BASE + $18
VID_LS_CTRL     = VID_BASE + $19        ; tabla de scroll por linea: control
VID_LS_LINE     = VID_BASE + $1A        ;   linea a escribir (avanza sola)
VID_LS_LO       = VID_BASE + $1B        ;   valor bits 7:0
VID_LS_HI       = VID_BASE + $1C        ;   bits 2:0 + bit 7 (0 = X, 1 = Y): escribe
VID_OAM_COMMIT  = VID_BASE + $1D        ; copiar la OAM sombra a la OAM en el proximo VBLANK
VID_OAM_SHADOW  = $D900                 ; OAM sombra: 240 bytes de lectura y escritura ($D900-$D9EF)
VID_IRQ_CTRL    = VID_BASE + $1E        ; W: bit0 IRQ de VBLANK, bit1 IRQ de linea
VID_IRQ_LINE    = VID_BASE + $1F        ; W: linea logica de la IRQ de linea
VID_IRQ_STAT    = VID_BASE + $20        ; R: pendientes (bit0 VBLANK, bit1 linea); W: 1 = acuse
VID_SPR_COLL    = VID_BASE + $21        ; R: 4 bytes, colision sprite<->sprite 0-31 del frame anterior
VID_FADE        = VID_BASE + $25        ; W: fundido, bits 3:0 nivel, bit 4 a blanco (Fase 24)
VID_SPR_COLL2   = VID_BASE + $26        ; R: 2 bytes, colision de los sprites 32-47 (Fase 26)
VID_LS_COUNT    = VID_BASE + $28        ; W: lineas por escritura de LS_HI (Fase 28; 1 al arrancar, 0 = 256)
VID_STEP        = VID_BASE + $2E        ; W: paso del auto-incremento de $D82F (Fase 27)
VID_DATA_INC    = VID_BASE + $2F        ; R/W: como VID_DATA y despues dir += paso
.ifdef TEST_HOOKS
IRQ_VEC         = $F07E                 ; en sim65 $077E podria caer en el codigo
.else
IRQ_VEC         = $077E                 ; vector de IRQ en RAM (monitor v3.6.0+)
.endif

; Multiplicador / divisor ($C050-$C05F)
.ifdef TEST_HOOKS
MU_BASE         = $F050
.else
MU_BASE         = $C050
.endif
MU_A            = MU_BASE + $00         ; operando A (16 bits)
MU_B            = MU_BASE + $02         ; operando B (16 bits)
MU_P            = MU_BASE + $04         ; producto (32 bits)
MU_Q            = MU_BASE + $08         ; cociente
MU_R            = MU_BASE + $0A         ; resto
MU_CTRL         = MU_BASE + $0C         ; bit0 = con signo

; Bancos de PSRAM ($C060-$C06F, Fase 25)
.ifdef TEST_HOOKS
PS_BASE         = $F060
.else
PS_BASE         = $C060
.endif
PS_WIN          = PS_BASE + $00         ; banco de la ventana $E000-$EFFF (10 bits, 4 KB)
PS_PTR          = PS_BASE + $03         ; puntero del puerto (22 bits)
PS_DATA         = PS_BASE + $06         ; dato en el puntero, y puntero + 1
PS_PEEK         = PS_BASE + $07         ; dato en el puntero, sin moverlo

AREA_TILEMAP    = $00
AREA_ATTR       = $40
AREA_PAT_BG0    = $80
AREA_PAT_BG1    = $A0
AREA_PAT_BG0_B1 = $90                   ; patrones de fondo, banco 1 (tiles 256-511)
AREA_PAT_BG1_B1 = $B0
AREA_OAM        = $C0
AREA_PAT_SPR0   = $C8
AREA_PAT_SPR1   = $E8

VC_SPR_XBIT8    = $04
VC_SPR_DISABLED = 248
ST_SOLID        = $20
ST_SPRHIT       = $08
ST_READY        = $10
SCREEN_COLS     = 40
SCREEN_ROWS     = 30

; Truco: BIT abs, salta los 2 bytes siguientes (lee una direccion de ZP: inocuo)
.macro SKIP2
        .byte $2C
.endmacro

        .segment "CODE"
