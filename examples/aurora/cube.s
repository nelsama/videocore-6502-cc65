; ============================================================================
; cube.s - Rotacion y perspectiva de los 32 puntos del cubo (escena 5)
; ============================================================================
; Con el multiplicador/divisor del core ($C050), con signo:
;   x1 = (x*cy - z*sy) >> 8        z1 = (x*sy + z*cy) >> 8
;   y1 = (y*cx - z1*sx) >> 8       z2 = (y*sx + z1*cx) >> 8
;   X  = 160 + x1*240 / (z2 + zz)  Y  = 120 + y1*240 / (z2 + zz)
; (a*b) >> 8 se lee directamente de los bytes 1-2 del producto.
; Entradas (las pone C): _cb_cy, _cb_sy, _cb_cx, _cb_sx, _cb_zz (16 bits) y
; los puntos _cb_px/_py/_pz (lo/hi).
; Despues coloca cada punto en la OAM sombra ($D900): al doble si esta cerca
; (z2 < -40), paleta por profundidad (6 = cerca, 0 = lejos) y la 7 si el
; core marco que el sprite toco a otro ($D821-$D824).
; ~650 ciclos por punto, contando 12 operaciones de la unidad.
; ============================================================================
        .export _cube_points
        .export _cb_cy, _cb_sy, _cb_cx, _cb_sx, _cb_zz
        .export _cb_pxl, _cb_pxh, _cb_pyl, _cb_pyh, _cb_pzl, _cb_pzh

MU_A    = $C050
MU_B    = $C052
MU_P    = $C054
MU_Q    = $C058
MU_CTRL = $C05C

        .bss
_cb_cy: .res 2
_cb_sy: .res 2
_cb_cx: .res 2
_cb_sx: .res 2
_cb_zz: .res 2
_cb_pxl: .res 32
_cb_pxh: .res 32
_cb_pyl: .res 32
_cb_pyh: .res 32
_cb_pzl: .res 32
_cb_pzh: .res 32
px16:   .res 2                  ; X e Y proyectados
py16:   .res 2
offs:   .res 1                  ; desplazamiento del centro (4 u 8)
flg:    .res 1
cls:    .res 1
oamx:   .res 1                  ; n * 5
vx:     .res 2
vy:     .res 2
vz:     .res 2
x1:     .res 2
y1:     .res 2
z1:     .res 2
z2:     .res 2
tt:     .res 2
den:    .res 2
idx:    .res 1

; (a * b) >> 8 -> A = byte bajo, X = byte alto
.macro MUL fa, fb
        lda fa
        sta MU_A
        lda fa+1
        sta MU_A+1
        lda fb
        sta MU_B
        lda fb+1
        sta MU_B+1
        lda MU_P+1
        ldx MU_P+2
.endmacro

; dst = tt - (A/X)
.macro RESTA dst
        sta dst                 ; guarda el sustraendo
        stx dst+1
        sec
        lda tt
        sbc dst
        sta dst
        lda tt+1
        sbc dst+1
        sta dst+1
.endmacro

; dst = tt + (A/X)
.macro SUMA dst
        clc
        adc tt
        sta dst
        txa
        adc tt+1
        sta dst+1
.endmacro

; out = 240 * src / den + base
.macro PROY src, base, out
        lda src
        sta MU_A
        lda src+1
        sta MU_A+1
        lda #240
        sta MU_B
        lda #0
        sta MU_B+1
        lda MU_P                ; producto (cabe en 16 bits)
        ldx MU_P+1
        sta MU_A
        stx MU_A+1
        lda den
        sta MU_B
        lda den+1
        sta MU_B+1              ; la division termina en 2,5 ciclos de CPU
        clc
        lda MU_Q
        adc #<base
        sta out
        lda MU_Q+1
        adc #>base
        sta out+1
.endmacro

        .code
_cube_points:
        lda #1
        sta MU_CTRL             ; con signo
        ldy #0
@pt:    sty idx
        lda _cb_pxl,y
        sta vx
        lda _cb_pxh,y
        sta vx+1
        lda _cb_pyl,y
        sta vy
        lda _cb_pyh,y
        sta vy+1
        lda _cb_pzl,y
        sta vz
        lda _cb_pzh,y
        sta vz+1

        MUL vx, _cb_cy          ; x1 = x*cy - z*sy
        sta tt
        stx tt+1
        MUL vz, _cb_sy
        RESTA x1
        MUL vx, _cb_sy          ; z1 = x*sy + z*cy
        sta tt
        stx tt+1
        MUL vz, _cb_cy
        SUMA z1
        MUL vy, _cb_cx          ; y1 = y*cx - z1*sx
        sta tt
        stx tt+1
        MUL z1, _cb_sx
        RESTA y1
        MUL vy, _cb_sx          ; z2 = y*sx + z1*cx
        sta tt
        stx tt+1
        MUL z1, _cb_cx
        SUMA z2

        clc                     ; den = z2 + zz
        lda z2
        adc _cb_zz
        sta den
        lda z2+1
        adc _cb_zz+1
        sta den+1

        PROY x1, 160, px16
        PROY y1, 120, py16
        jsr coloca

        ldy idx
        iny
        cpy #32
        beq @fin
        jmp @pt
@fin:   lda #0
        sta MU_CTRL
        rts

; ---------------------------------------------------------------------------
; coloca el punto idx en la OAM sombra
coloca:
        ; cerca: z2 + 40 < 0 -> al doble, centro a 8 px
        clc
        lda z2
        adc #40
        lda z2+1
        adc #0
        bmi @cerca
        lda #4
        sta offs
        lda #0
        sta flg
        beq @prof
@cerca: lda #8
        sta offs
        lda #$10                ; VC_SPR_SCALE2X
        sta flg
        ; profundidad: c = (z2 + 128) >> 5, entre 0 y 6; cls = 6 - c
@prof:  clc
        lda z2
        adc #128
        sta tt
        lda z2+1
        adc #0
        bmi @c0                 ; < 0 -> c = 0
        bne @c6                 ; >= 256 -> c = 6
        lda tt
        cmp #224
        bcs @c6
        lsr a
        lsr a
        lsr a
        lsr a
        lsr a
        bpl @cok                ; siempre
@c0:    lda #0
        beq @cok
@c6:    lda #6
@cok:   sta cls
        lda #6
        sec
        sbc cls
        sta cls
        ; colision: bit (idx & 7) de $D821 + (idx >> 3)
        lda idx
        lsr a
        lsr a
        lsr a
        tax
        lda idx
        and #7
        tay
        lda $D821,x
        and bit8,y
        beq @nohit
        lda #7
        sta cls
@nohit: ldy cls
        lda flg
        ora paltab,y
        sta flg
        ; X -= offs, Y -= offs
        sec
        lda px16
        sbc offs
        sta px16
        lda px16+1
        sbc #0
        sta px16+1
        sec
        lda py16
        sbc offs
        sta py16
        lda py16+1
        sbc #0
        sta py16+1
        ; direccion en la OAM: idx * 5
        lda idx
        asl a
        asl a
        clc
        adc idx
        tax
        ; fuera de pantalla: Y < 0 o Y > 232, X < 0 o X > 319
        lda py16+1
        bne @fuera
        lda py16
        cmp #233
        bcs @fuera
        lda px16+1
        bmi @fuera
        beq @xok
        cmp #1
        bne @fuera
        lda px16
        cmp #64
        bcs @fuera
        lda flg
        ora #$04                ; VC_SPR_XBIT8
        sta flg
@xok:   lda px16
        sta $D900,x             ; X
        lda py16
        sta $D901,x             ; Y
        lda #5                  ; P_DOT
        sta $D902,x
        lda flg
        sta $D903,x
        rts
@fuera: lda #248                ; VC_SPR_DISABLED
        sta $D901,x
        rts

        .rodata
bit8:   .byte $01, $02, $04, $08, $10, $20, $40, $80
paltab: .byte $00, $01, $02, $03, $08, $09, $0A, $0B   ; VC_SPR_PAL(0..7)

; ============================================================================
; void cubo_blit(const uint8_t *mapa)   (cc65 fastcall: puntero en A/X)
; Escribe un fotograma del cubo con texturas: 8x8 celdas de (tile, atributo)
; en el mapa, desde la columna 16 y la fila 12 (direccion $310).
; ~45 ciclos por celda.
; ============================================================================
        .export _cubo_blit
        .importzp ptr1

VID_ADDR_LO = $D800
VID_ADDR_HI = $D801
VID_DATA    = $D802
CUBO_DIR    = 12 * 64 + 16

        .bss
fila:   .res 1
dlo:    .res 1
dhi:    .res 1
cols:   .res 1

        .code
_cubo_blit:
        sta ptr1
        stx ptr1+1
        lda #<CUBO_DIR
        sta dlo
        lda #>CUBO_DIR
        sta dhi
        lda #8
        sta fila
        ldy #0
@fila:  lda #8
        sta cols
        ldx dlo
@celda: stx VID_ADDR_LO
        lda dhi                 ; tilemap (area 00)
        sta VID_ADDR_HI
        lda (ptr1),y
        sta VID_DATA
        iny
        lda dhi
        ora #$40                ; atributos (area 01)
        sta VID_ADDR_HI
        lda (ptr1),y
        sta VID_DATA
        iny
        inx
        dec cols
        bne @celda
        clc                     ; siguiente fila del mapa: +64
        lda dlo
        adc #64
        sta dlo
        bcc :+
        inc dhi
:       dec fila
        bne @fila
        rts
