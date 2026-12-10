/**
 * ============================================================================
 * video.h - Biblioteca del Core de Vídeo para el Monitor 6502 / Tang Nano 9K
 * ============================================================================
 * Modelo: coprocesador gráfico estilo NES/VIC-II (tiles + sprites, SIN
 * framebuffer). El CPU no dibuja píxeles: escribe VRAM y registros.
 *
 * Comunicación con el core:
 *   - Puerto indirecto de 3 registros para memoria (VRAM/OAM/patrones):
 *         $D800 = dirección baja
 *         $D801 = área + dirección alta   (ver encoding abajo)
 *         $D802 = dato  (escribirlo DISPARA la escritura)
 *   - Registros directos para scroll, split de raster y status.
 *
 * IMPORTANTE:
 *   - Toda escritura a OAM/VRAM/scroll debe hacerse en VBLANK (vc_wait_vblank).
 *   - Al arrancar, esperar VIDEO_READY antes de tocar la VRAM (vc_wait_ready).
 *   - El puerto indirecto NO auto-incrementa: hay que reescribir $D800/$D801
 *     antes de cada $D802. Las funciones de esta librería lo hacen por ti.
 *
 * Referencia: 07-MANUAL-PROGRAMACION.md
 * ============================================================================
 */

#ifndef VIDEO_H
#define VIDEO_H

#include <stdint.h>

/* ===========================================================================
 * 1. REGISTROS DEL CORE (acceso directo)
 * =========================================================================== */

/* ===========================================================================
 * 1. REGISTROS DEL CORE (acceso directo)
 * ===========================================================================
 * Con TEST_HOOKS (tests de host en sim65) los registros se redirigen a RAM
 * ($F000+), igual que hace vc.inc, para que el test pueda leer lo escrito.
 * En el 6502 real no existe RAM direccionable en $D800, y en sim65 escribir
 * ahi no tiene efecto observable. */

#ifdef TEST_HOOKS
#define VID_ADDR_LO     (*(volatile uint8_t *)0xF000)
#define VID_ADDR_HI     (*(volatile uint8_t *)0xF001)
#define VID_DATA        (*(volatile uint8_t *)0xF002)
#define VID_STATUS      (*(volatile uint8_t *)0xF003)
#define VID_SCROLL_X_LO (*(volatile uint8_t *)0xF004)
#define VID_SCROLL_X_HI (*(volatile uint8_t *)0xF005)
#define VID_SCROLL_Y_LO (*(volatile uint8_t *)0xF006)
#define VID_SCROLL_Y_HI (*(volatile uint8_t *)0xF007)
#define VID_MAP_STRIDE  (*(volatile uint8_t *)0xF008)
#define VID_RASTER_LINE0 (*(volatile uint8_t *)0xF009)
#define VID_BAND2_X_LO  (*(volatile uint8_t *)0xF00A)
#define VID_BAND2_X_HI  (*(volatile uint8_t *)0xF00B)
#define VID_BAND2_Y_LO  (*(volatile uint8_t *)0xF00C)
#define VID_BAND2_Y_HI  (*(volatile uint8_t *)0xF00D)
#define VID_RASTER_LINE1 (*(volatile uint8_t *)0xF00E)
#define VID_BAND3_X_LO  (*(volatile uint8_t *)0xF00F)
#define VID_BAND3_X_HI  (*(volatile uint8_t *)0xF010)
#define VID_BAND3_Y_LO  (*(volatile uint8_t *)0xF011)
#define VID_BAND3_Y_HI  (*(volatile uint8_t *)0xF012)
#define VID_PAL_PTR     (*(volatile uint8_t *)0xF013)
#define VID_PAL_LO      (*(volatile uint8_t *)0xF014)
#define VID_PAL_HI      (*(volatile uint8_t *)0xF015)
#define VID_SETUP       (*(volatile uint8_t *)0xF016)
#define VID_SETUP_ST    (*(volatile uint8_t *)0xF017)
#define VID_FONT_COLOR  (*(volatile uint8_t *)0xF018)
#define VID_LS_CTRL     (*(volatile uint8_t *)0xF019)
#define VID_LS_LINE     (*(volatile uint8_t *)0xF01A)
#define VID_LS_LO       (*(volatile uint8_t *)0xF01B)
#define VID_LS_HI       (*(volatile uint8_t *)0xF01C)
#define VID_OAM_COMMIT  (*(volatile uint8_t *)0xF01D)
#define VID_IRQ_CTRL    (*(volatile uint8_t *)0xF01E)
#define VID_IRQ_LINE    (*(volatile uint8_t *)0xF01F)
#define VID_IRQ_STAT    (*(volatile uint8_t *)0xF020)
#define VID_SPR_COLL    ((volatile uint8_t *)0xF021)
#define VID_FADE        (*(volatile uint8_t *)0xF025)
#define VID_SPR_COLL2   ((volatile uint8_t *)0xF026)
#define VID_LS_COUNT    (*(volatile uint8_t *)0xF028)
#define VID_STEP        (*(volatile uint8_t *)0xF02E)
#define VID_DATA_INC    (*(volatile uint8_t *)0xF02F)
#else
#define VID_ADDR_LO   (*(volatile uint8_t *)0xD800)  /* W: dir baja VRAM     */
#define VID_ADDR_HI   (*(volatile uint8_t *)0xD801)  /* W: área + dir alta   */
#define VID_DATA      (*(volatile uint8_t *)0xD802)  /* W: dato (dispara)    */
#define VID_STATUS    (*(volatile uint8_t *)0xD803)  /* R: STATUS            */
#define VID_SCROLL_X_LO (*(volatile uint8_t *)0xD804) /* W: scroll X lo      */
#define VID_SCROLL_X_HI (*(volatile uint8_t *)0xD805) /* W: scroll X bits 2:0*/
#define VID_SCROLL_Y_LO (*(volatile uint8_t *)0xD806) /* W: scroll Y lo      */
#define VID_SCROLL_Y_HI (*(volatile uint8_t *)0xD807) /* W: scroll Y bits 2:0*/
#define VID_MAP_STRIDE  (*(volatile uint8_t *)0xD808) /* W: stride (fijo 64) */
#define VID_RASTER_LINE0 (*(volatile uint8_t *)0xD809)/* W: fin banda sup    */
#define VID_BAND2_X_LO  (*(volatile uint8_t *)0xD80A) /* W: scroll X banda 2 */
#define VID_BAND2_X_HI  (*(volatile uint8_t *)0xD80B)
#define VID_BAND2_Y_LO  (*(volatile uint8_t *)0xD80C) /* W: scroll Y banda 2 */
#define VID_BAND2_Y_HI  (*(volatile uint8_t *)0xD80D)
#define VID_RASTER_LINE1 (*(volatile uint8_t *)0xD80E)/* W: fin banda media  */
#define VID_BAND3_X_LO  (*(volatile uint8_t *)0xD80F) /* W: scroll X banda 3 */
#define VID_BAND3_X_HI  (*(volatile uint8_t *)0xD810)
#define VID_BAND3_Y_LO  (*(volatile uint8_t *)0xD811) /* W: scroll Y banda 3 */
#define VID_BAND3_Y_HI  (*(volatile uint8_t *)0xD812)
#define VID_PAL_PTR     (*(volatile uint8_t *)0xD813) /* W: entrada de paleta */
#define VID_PAL_LO      (*(volatile uint8_t *)0xD814) /* W: color bits 7:0   */
#define VID_PAL_HI      (*(volatile uint8_t *)0xD815) /* W: bits 11:8 + dispara+inc */
#define VID_SETUP       (*(volatile uint8_t *)0xD816) /* W: dispara setup de VRAM */
#define VID_SETUP_ST    (*(volatile uint8_t *)0xD817) /* R: estado del setup      */
#define VID_FONT_COLOR  (*(volatile uint8_t *)0xD818) /* W: color del trazo (0-3) */
#define VID_LS_CTRL     (*(volatile uint8_t *)0xD819) /* W: tabla por línea: bit0 X, bit1 Y */
#define VID_LS_LINE     (*(volatile uint8_t *)0xD81A) /* W: línea a escribir (avanza sola) */
#define VID_LS_LO       (*(volatile uint8_t *)0xD81B) /* W: valor bits 7:0           */
#define VID_LS_HI       (*(volatile uint8_t *)0xD81C) /* W: bits 2:0 + bit7 tabla Y: escribe */
#define VID_OAM_COMMIT  (*(volatile uint8_t *)0xD81D) /* W: copia la sombra a la OAM en el próximo VBLANK */
#define VID_IRQ_CTRL    (*(volatile uint8_t *)0xD81E) /* W: bit0 IRQ de VBLANK, bit1 IRQ de línea */
#define VID_IRQ_LINE    (*(volatile uint8_t *)0xD81F) /* W: línea lógica (0..239) de la IRQ de línea */
#define VID_IRQ_STAT    (*(volatile uint8_t *)0xD820) /* R: pendientes; W: 1 = acuse  */
#define VID_SPR_COLL    ((volatile uint8_t *)0xD821)  /* R: [0..3] colisión sprite<->sprite 0-31 */
#define VID_FADE        (*(volatile uint8_t *)0xD825) /* W: fundido: nivel 0-15, bit4 a blanco */
#define VID_SPR_COLL2   ((volatile uint8_t *)0xD826)  /* R: [0..1] colisión de los sprites 32-47 */
#define VID_LS_COUNT    (*(volatile uint8_t *)0xD828) /* W: líneas por LS_HI (Fase 28; 0 = 256)  */
#define VID_STEP        (*(volatile uint8_t *)0xD82E) /* W: paso del auto-incremento (Fase 27)   */
#define VID_DATA_INC    (*(volatile uint8_t *)0xD82F) /* R/W: como $D802 y después dir += paso  */
#endif

/* ===========================================================================
 * 2. BITS DE STATUS ($D803)
 * =========================================================================== */

#define VC_STATUS_VBLANK      0x80  /* 1 = fuera de zona visible (seguro)    */
#define VC_STATUS_OVERFLOW    0x40  /* 1 = línea con 12 o más sprites (*)     */
#define VC_STATUS_SOLID_HIT   0x20  /* 1 = algún sprite tocó tile sólido      */
#define VC_STATUS_VIDEO_READY 0x10  /* 1 = init de VRAM terminada             */
#define VC_STATUS_SPR_HIT     0x08  /* 1 = dos sprites se tocaron (frame ant.) */

/* Bits de $D81E (IRQ_CTRL) y $D820 (IRQ_STAT) */
#define VC_IRQ_VBLANK         0x01
#define VC_IRQ_LINE           0x02

/* (*) OVERFLOW se recalcula EN CADA LÍNEA y se activa al llegar a 12 aunque no
 * se pierda ninguno. Leído en VBLANK solo informa de la línea 239; para otra
 * línea hay que leerlo mientras se dibuja (manual del core, §B.5). */

/* Bits de $D817 (SETUP_ST) */
#define VC_SETUP_BUSY         0x01  /* 1 = setup de VRAM en curso             */

/* ===========================================================================
 * 3. ÁREAS DEL PUERTO INDIRECTO ($D801)
 * =========================================================================== */

#define VC_AREA_TILEMAP       0x00  /* tilemap        (dir 0..2047)           */
#define VC_AREA_ATTR          0x40  /* atributos      (dir 0..2047)           */
#define VC_AREA_PAT_BG0       0x80  /* patrón fondo plano 0 (tile*8+fila)     */
#define VC_AREA_PAT_BG1       0xA0  /* patrón fondo plano 1                   */
#define VC_AREA_PAT_BG0_B1    0x90  /* ídem, BANCO 1 (tiles 256-511), plano 0 */
#define VC_AREA_PAT_BG1_B1    0xB0  /* ídem, BANCO 1, plano 1                 */
#define VC_AREA_OAM           0xC0  /* OAM            (dir 0..159)            */
#define VC_AREA_PAT_SPR0      0xC8  /* patrón sprite plano 0 (patron*8+fila)  */
#define VC_AREA_PAT_SPR1      0xE8  /* patrón sprite plano 1                  */

/* ===========================================================================
 * 4. GEOMETRÍA / LÍMITES
 * =========================================================================== */

#define VC_SCREEN_W           320   /* píxeles lógicos                        */
#define VC_SCREEN_H           240
#define VC_SCREEN_COLS        40    /* tiles visibles                         */
#define VC_SCREEN_ROWS        30
#define VC_MAP_COLS           64    /* mapa de fondo                          */
#define VC_MAP_ROWS           32
#define VC_TILE_SIZE          8
#define VC_NUM_TILES          512   /* patrones de fondo (2 bancos de 256)    */
#define VC_NUM_TILES_BANK     256   /* patrones por banco                     */
#define VC_NUM_SPRITE_PAT     256   /* patrones de sprite utilizables (0..255)*/
#define VC_NUM_SPRITES        48    /* slots de OAM (core anterior: 32)       */
#define VC_SPRITES_PER_LINE   16    /* máximo por línea (del 17.º no se ven; core anterior: 12) */
#define VC_MIN_SPACE          0x20  /* fuente ASCII $20-$7F ocupa estos tiles */

/* Tile vacío: color 0 del fondo = transparente (se ve BG_COLOR).
 * Su patrón debe estar a 0 (lo garantiza vc_clear_bg_patterns/vc_clear_vram). */
#define VC_TILE_BLANK         0x00
#define VC_CHAR_SPACE         0x20  /* espacio en la fuente ASCII */

/* ===========================================================================
 * 5. PALETAS
 * =========================================================================== */

/* Paletas de FONDO: 8 paletas (0-7) de 4 colores. La paleta de la celda son
 * los bits 2:0 de su atributo; el color (0-3), los bits del patrón.
 * Color 0 del fondo = transparente (se ve BG_COLOR).
 * Color 3 = tinta de la fuente de texto.
 *
 * Nombres NEUTROS (VC_BGPAL_0..7): la paleta es reprogramable, así que su color
 * NO es fijo. Los valores por defecto (al arrancar) son:
 *   0: — / azul / cian / blanco      (texto / cielo)
 *   1: — / marrón / gris / blanco    (terreno)
 *   2: — / verde / verde osc / verde (vegetación)
 *   3: — / gris / marrón / verde     (entrada 15 = BG_COLOR)
 *   4-7: COPIA de 0-3 (la 7 no es BG_COLOR: su color 3 es independiente)
 * Si reescribes una paleta (§4.4), estos colores cambian.
 * Las paletas 4-7 necesitan el core con 8+8 paletas (en uno anterior el bit 2
 * del atributo se ignora y se verían como 0-3). */
#define VC_BGPAL_0            0     /* preset: azul / cian / blanco           */
#define VC_BGPAL_1            1     /* preset: marrón / gris / blanco         */
#define VC_BGPAL_2            2     /* preset: verde / verde osc / verde      */
#define VC_BGPAL_3            3     /* preset: gris / marrón / verde          */
#define VC_BGPAL_4            4     /* preset: copia de la 0                  */
#define VC_BGPAL_5            5     /* preset: copia de la 1                  */
#define VC_BGPAL_6            6     /* preset: copia de la 2                  */
#define VC_BGPAL_7            7     /* preset: copia de la 3                  */

/* --- Colores por nombre: ÍNDICE dentro de la paleta (0-3) ---
 * El COLOR de un píxel lo determina el PATRÓN del tile, no el atributo de la
 * celda. Estos índices son los bits 1:0 del byte del patrón. El color real que
 * se ve depende de la PALETA elegida para la celda (que es reprogramable).
 *
 *   idx  (los colores de abajo son los PRESET por defecto)
 *   ---  ----------------------------------------------
 *   0    siempre transparente
 *   1    color de la paleta en la posición 1
 *   2    color de la paleta en la posición 2
 *   3    color de la paleta en la posición 3 (tinta de la fuente)
 */
#define VC_COLOR0             0     /* siempre transparente en el fondo       */
#define VC_COLOR1             1
#define VC_COLOR2             2
#define VC_COLOR3             3     /* color que usa la fuente de texto       */

/* Tinta de texto: la fuente pinta SIEMPRE el color 3 (VC_COLOR3), así que el
 * color de la letra lo elige la PALETA de la celda, no un índice de color.
 * VC_TINTA(paleta) devuelve la paleta que se pasa a vc_put_str_pal/etc. */
#define VC_TINTA(paleta)      ((uint8_t)(paleta))   /* paleta = VC_BGPAL_0..7 */

/* Paletas de SPRITE: 8 paletas (0-7), color 0 = transparente. Nombres NEUTROS
 * (VC_SPPAL_0..7): la paleta es reprogramable. Colores por defecto (manual §4.2):
 *   0: — / piel #FF8800 / marrón #884400 / negro #000000
 *   1: — / azul #0000FF / cian  #00FFFF / blanco #FFFFFF
 *   2: — / magenta #FF00FF / rojo #FF0000 / blanco #FFFFFF
 *   3: — / verde #00FF00 / naranja #FF8800 / blanco #FFFFFF
 *   4-7: COPIA de 0-3
 *
 * OJO: en FLAGS la paleta NO es contigua: bits 1:0 = paleta(1:0) y bit 3 =
 * paleta(2) (el bit 2 es VC_SPR_XBIT8). Por eso VC_SPPAL_4..7 valen $08-$0B:
 * ya están codificadas para FLAGS. Se pueden pasar igual a vc_pal_set_spr /
 * vc_pal_load_spr / VC_PAL_SPR, que aceptan tanto 0-7 como $08-$0B.
 * Para un número de paleta calculado (0-7) usa VC_SPR_PAL(n). */
#define VC_SPPAL_0            0x00  /* preset: piel / marrón / negro          */
#define VC_SPPAL_1            0x01  /* preset: azul / cian / blanco           */
#define VC_SPPAL_2            0x02  /* preset: magenta / rojo / blanco        */
#define VC_SPPAL_3            0x03  /* preset: verde / naranja / blanco       */
#define VC_SPPAL_4            0x08  /* preset: copia de la 0                  */
#define VC_SPPAL_5            0x09  /* preset: copia de la 1                  */
#define VC_SPPAL_6            0x0A  /* preset: copia de la 2                  */
#define VC_SPPAL_7            0x0B  /* preset: copia de la 3                  */

/* Paleta de sprite 0-7 -> bits de FLAGS (bits 1:0 y bit 3). */
#define VC_SPR_PAL(n)         ((uint8_t)(((n) & 0x03) | (((n) & 0x04) << 1)))

/* Los colores de sprite usan los mismos índices VC_COLOR0..3 dentro de la paleta
 * elegida en FLAGS. Ej.: sprite con paleta VC_SPPAL_1 y patrón de color 3 =
 * blanco (con el preset por defecto). */

/* --- Paletas PROGRAMABLES ($D813-$D815) ---
 * Por defecto valen lo de arriba, pero el CPU puede REESCRIBIR cualquier entrada
 * en cualquier momento (RGB444, con auto-incremento). Útil para fundidos,
 * parpadeos, paletas por nivel, o tu propia paleta.
 * Entradas (PAL_PTR de 6 bits):
 *    0-15 fondo  0-3      16-31 sprite 0-3     (como en el core de 4+4)
 *   32-47 fondo  4-7      48-63 sprite 4-7     (core de 8+8)
 * El auto-incremento se detiene en 63. Usa VC_PAL_BG/VC_PAL_SPR para calcularla. */

/* Color RGB444 desde componentes 0-15 (un nibble por canal). */
#define VC_RGB444(r,g,b)   ((uint16_t)((((r) & 0x0F) << 8) | \
                                        (((g) & 0x0F) << 4) | \
                                         ((b) & 0x0F)))

/* Convierte un RGB888 (0xRRGGBB) a RGB444 tomando el nibble alto de cada canal. */
#define VC_RGB888(hex)     ((uint16_t)((((hex) >> 12) & 0x0F00) | \
                                        (((hex) >> 8)  & 0x00F0) | \
                                        (((hex) >> 4)  & 0x000F)))

/* Entrada de paleta (para las funciones vc_pal_*). La paleta vale 0-7 (o
 * $08-$0B, la forma de FLAGS de VC_SPPAL_4..7). Las paletas 4-7 saltan 16
 * entradas: fondo 4-7 = 32-47, sprite 4-7 = 48-63. */
#define VC__PALN(p)                  ((((p) & 0x08) != 0) ? (4 | ((p) & 0x03)) : ((p) & 0x07))
#define VC_PAL_ENTRY(paleta, color)  ((uint8_t)(VC__PALN(paleta) * 4 + (color) + \
                                               ((VC__PALN(paleta) >= 4) ? 16 : 0)))
#define VC_PAL_BG(paleta, color)     ((uint8_t)(VC_PAL_ENTRY(paleta, color)))
#define VC_PAL_SPR(paleta, color)    ((uint8_t)(16 + VC_PAL_ENTRY(paleta, color)))

/* Índices de paleta por defecto (ver las tablas de arriba). */
#define VC_PAL_BG_COUNT       16    /* paletas 0-3 x 4 colores (fondo)        */
#define VC_PAL_SPR_BASE       16    /* primera entrada de sprite (paleta 0)   */
#define VC_PAL_BG_HI_BASE     32    /* primera entrada de fondo 4-7           */
#define VC_PAL_SPR_HI_BASE    48    /* primera entrada de sprite 4-7          */

/* --- BG_COLOR: color de fondo global (manual §4.3) ---
 * Es lo que se ve en el margen de la pantalla y en el fondo vacio (donde el
 * tile tiene color 0 y no hay sprite). NO tiene registro propio: es la
 * entrada 15 del banco de FONDO (paleta 3, color 3). Al cambiar la entrada 15
 * tambien cambia el color 3 de la paleta 3 (comparten entrada, ver manual). */
#define VC_PAL_BGCOLOR        15    /* entrada de BG_COLOR (= VC_PAL_BG(3,3)) */
#define VC_BG_COLOR_DEFAULT   0x48C /* azul cielo por defecto                 */

/* Fija el color de fondo global (BG_COLOR) con un RGB444. */
void     vc_set_bgcolor(uint16_t rgb444);

/* ===========================================================================
 * 6. ATRIBUTO DEL FONDO (bytes de $D801 área ATTR)
 * ===========================================================================
 *   bit  7   = PRIO   : los píxeles opacos de la celda tapan a los sprites
 *                       (aunque el sprite tenga PRIO=0). Para pasar POR DETRÁS
 *                       de columnas, arbustos, puertas...
 *   bit  6   = FLIP_Y : el tile se dibuja volteado en vertical
 *   bit  5   = FLIP_X : el tile se dibuja volteado en horizontal
 *   bit  4   = SOLIDO : celda sólida (colisión sprite-tile)
 *   bit  3   = BANK1  : el tile de la celda es del BANCO 1 (tiles 256-511):
 *                       es el noveno bit del índice de tile
 *   bits 2:0 = paleta de fondo (0-7)
 *
 * PRIO, FLIP_X, FLIP_Y, las paletas 4-7 y BANK1 necesitan el core nuevo; en
 * uno anterior esos bits se ignoran. La colisión (SOLIDO) no cambia con los
 * flips ni con el banco: es por celda.
 * El banco 1 está entero libre para gráficos (la fuente vive en el banco 0,
 * $20-$7F) y el setup (vc_clear_vram) no lo toca.
 * =========================================================================== */

#define VC_ATTR_PRIO          0x80  /* la celda tapa a los sprites            */
#define VC_ATTR_FLIP_Y        0x40  /* volteo vertical del tile               */
#define VC_ATTR_FLIP_X        0x20  /* volteo horizontal del tile             */
#define VC_ATTR_SOLID         0x10  /* celda sólida (colisión)                */
#define VC_ATTR_BANK1         0x08  /* tile del banco 1 (256-511)             */
/* bits 2:0 = paleta (0-7). vc_set_cell_attr(col, fila, paleta, flags) los
 * combina: flags = VC_ATTR_* (bits 7:3).
 *
 * Un tile de 0 a 511 se reparte entre la celda (8 bits bajos) y el atributo
 * (BANK1). Estas macros lo hacen:
 *   vc_put_cell(c, f, VC_TILE_LO(t));
 *   vc_set_cell_attr(c, f, paleta, flags | VC_TILE_BANK(t));                */
#define VC_TILE_LO(t)         ((uint8_t)((t) & 0xFF))
#define VC_TILE_BANK(t)       ((uint8_t)((((t) >> 8) & 1) ? VC_ATTR_BANK1 : 0))

/* ===========================================================================
 * 7. FLAGS DE SPRITE (campo +3 del OAM)
 * =========================================================================== */

#define VC_SPR_FLIP_Y         0x80
#define VC_SPR_FLIP_X         0x40
#define VC_SPR_PRIO           0x20  /* 1 = detrás del fondo                   */
#define VC_SPR_SCALE2X        0x10  /* dibuja al doble (16x16 en pantalla)    */
#define VC_SPR_PAL_HI         0x08  /* paleta(2): paletas 4-7 (core 8+8)      */
#define VC_SPR_XBIT8          0x04  /* bit 8 de la coordenada X (X de 9 bits) */
/* bits 1:0 = paleta(1:0). Paleta completa: VC_SPPAL_0..7 o VC_SPR_PAL(n). */

/* Y >= este valor deshabilita el sprite */
#define VC_SPR_DISABLED       248

/* Campos del OAM (offset dentro del sprite) */
#define VC_OAM_X              0
#define VC_OAM_Y              1
#define VC_OAM_TILE           2
#define VC_OAM_FLAGS          3
#define VC_OAM_COLL           4

/* Puntos de colisión predefinidos (para COLL_POINT, offset 0-7) */
#define VC_COLL_TOPLEFT       0x00  /* dx=0, dy=0  -> esquina sup-izq         */
#define VC_COLL_CENTER        0x24  /* dx=4, dy=4  → centro                   */
#define VC_COLL_FEET          0x3C  /* dx=4, dy=7  → pie                      */
#define VC_COLL_HEAD          0x04  /* dx=4, dy=0  → cabeza                   */
#define VC_COLL_LEFT          0x20  /* dx=0, dy=4  → borde izquierdo          */
#define VC_COLL_RIGHT         0x27  /* dx=7, dy=4  → borde derecho            */
#define VC_COLL_POINT(dx, dy) ((((dy) & 7) << 3) | ((dx) & 7))

/* ===========================================================================
 * 8. PRIMITIVAS (un modulo .s por funcion)
 * ===========================================================================
 * Primitivas de bajo nivel. Son las funciones rápidas de acceso a VRAM/OAM.
 * =========================================================================== */

/* --- Sincronización --- */
void     vc_wait_ready(void);       /* espera VIDEO_READY al arrancar        */
void     vc_wait_vblank(void);      /* espera ENTRAR en VBLANK               */
void     vc_wait_vblank_end(void);  /* espera SALIR de VBLANK                */
uint8_t  vc_status(void);           /* lee STATUS ($D803)                    */

/* --- Setup de VRAM por hardware ($D816/$D817) ---
 * Dispara el setup del core: limpia tilemap/atributos/patrones y re-expande la
 * fuente (~120-275 us). vc_clear_vram() lo usa internamente. */
void     vc_wait_setup(void);       /* espera a que el setup termine         */

/* --- Direccion lineal de una celda del tilemap: row*64 + col ---
 *
 * Version FUNCION de la macro VC_CELL. Cuesta 24 B en la libreria, pero con 8
 * usos de argumentos variables ahorra ~144 B en el binario del juego (la macro
 * repite el producto en CADA uso).
 *
 * Cuando usar cada una:
 *   - ambos argumentos constantes      -> VC_CELL   (se pliega, 0 coste)
 *   - columna constante                -> VC_CELL   (cc65 la reduce a incaxN)
 *   - bucle sobre una fila o columna   -> VC_CELL una vez + ir incrementando
 *   - llamadas sueltas con variables   -> vc_cell()
 *
 * Sirve para la MISMA direccion en tilemap y atributos (solo cambia el area). */
uint16_t vc_cell(uint8_t col, uint8_t row);

/* --- Color de la fuente ($D818) ---
 * Elige qué entrada de paleta (0-3) usa el TRAZO de la fuente. Es GLOBAL: un
 * solo valor para todo el texto, y por defecto 3 (blanco en las paletas 0-1).
 *
 * OJO: escribir $D818 no repinta. Los patrones ya están expandidos en la
 * BSRAM, así que hay que re-expandir con el setup ($D816) — y el setup LIMPIA
 * el tilemap, de modo que este cambio obliga a redibujar la pantalla.
 *
 * Para texto de varios colores SIN repintar, usa la paleta de cada celda
 * (bits 1:0 del atributo): con el color de trazo 3 ya tienes hasta 4 colores
 * distintos a la vez, uno por paleta de fondo. */
void     vc_set_font_color(uint8_t color);   /* 0-3; 0 = invisible           */

/* --- Escritura indirecta rápida (no auto-incrementa) --- */
void     vc_write(uint8_t area, uint16_t addr, uint8_t data);

/* --- Puerto de VRAM con lectura y auto-incremento (core Fase 27) ---
 * La VRAM se puede LEER: $D802 devuelve el dato de la dirección actual (el
 * core lo trae por adelantado al fijar la dirección). $D82F lee o escribe y
 * después avanza la dirección VC_VRAM_STEP posiciones (1 al arrancar; 64 =
 * una celda hacia abajo en el mapa de 64 columnas). En los patrones $D82F
 * alterna plano 0 / plano 1 y avanza tras el plano 1. Con $D82F usar solo
 * instrucciones absolutas (LDA/STA $D82F): las indexadas y las de
 * lectura-modificación-escritura hacen lecturas fantasma que también avanzan.
 *   area = VC_AREA_TILEMAP, VC_AREA_ATTR, VC_AREA_PAT_BG (| VC_AREA_BANK1)
 *          o VC_AREA_PAT_SPR; addr = dirección (celda = fila*64 + col; patrón:
 *          tile*8 + fila).
 * Ej.: leer la celda (c, f): vc_read(VC_AREA_TILEMAP, f * 64 + c)
 *      columna de 30 celdas:  vc_vram_step(64); vc_write_n(VC_AREA_TILEMAP,
 *                             c, col, 30); vc_vram_step(1);
 * Con el core anterior la lectura no responde y el paso no existe. */
#define VC_AREA_TILEMAP 0x00
#define VC_AREA_ATTR    0x40
#define VC_AREA_PAT_BG  0x80
#define VC_AREA_BANK1   0x10
#define VC_AREA_PAT_SPR 0xC8
void     vc_vram_step(uint8_t paso);
uint8_t  vc_read(uint8_t area, uint16_t addr);
void     vc_write_n(uint8_t area, uint16_t addr, const uint8_t *src, uint8_t n);
void     vc_read_n(uint8_t area, uint16_t addr, uint8_t *dst, uint8_t n);

/* --- Tilemap y atributos --- */
void     vc_put_cell(uint8_t col, uint8_t row, uint8_t tile);
void     vc_put_attr(uint8_t col, uint8_t row, uint8_t attr);

/* --- Patrones --- */
void     vc_load_bg_pattern(uint8_t tile, const uint8_t *plan0, const uint8_t *plan1);
/* Igual, eligiendo banco: 0 = tiles 0-255 (como vc_load_bg_pattern), 1 = 256-511.
 * 'tile' es el índice dentro del banco (0-255). */
void     vc_load_bg_pattern_bank(uint8_t banco, uint8_t tile,
                                 const uint8_t *plan0, const uint8_t *plan1);
void     vc_load_spr_pattern(uint8_t spr, const uint8_t *plan0, const uint8_t *plan1); /* 0-255 */

/* --- OAM --- */
void     vc_oam_put(uint8_t spr, uint8_t field, uint8_t data);

/* --- Volcados masivos (rápidos; las versiones sin sufijo no tocan el área) --- */
void     vc_fill_tilemap(uint8_t tile);                    /* 2048 celdas     */
void     vc_clear_attr(void);                              /* 2048 attrs a 0  */
void     vc_clear_bg_patterns(void);                       /* 512 patrones bg (2 bancos) */
void     vc_clear_spr_patterns(void);                      /* 256 patrones de sprite */
void     vc_copy_tilemap(const uint8_t *src);              /* 2048 bytes      */
void     vc_copy_attr(const uint8_t *src);                 /* 2048 bytes      */
void     vc_clear_oam(void);                               /* Y=disabled (todas) */

/* --- Scroll --- */
void     vc_set_scroll_x(uint16_t x);
void     vc_set_scroll_y(uint16_t y);

/* --- Split de raster (bandas) --- */
void     vc_set_raster(uint8_t line0, uint8_t line1);      /* 0xFF = sin banda */
void     vc_set_band2_scroll(uint16_t x, uint16_t y);
void     vc_set_band3_scroll(uint16_t x, uint16_t y);

/* --- Tabla de scroll por línea ($D819-$D81C) ---
 * Un scroll X y/o Y distinto para CADA línea lógica (0-239), que el hardware
 * aplica solo, sin gastar CPU: parallax de muchas franjas, ondas de agua o de
 * calor, carreteras pseudo-3D... Con la tabla de un eje activa, ese eje ignora
 * el scroll normal y las bandas; el otro eje sigue como siempre.
 * Apagada por defecto. Necesita el core con tabla por línea (en uno anterior
 * estas funciones no hacen nada visible).
 *   eje / ejes: VC_LS_X, VC_LS_Y (en _enable se pueden combinar con |). */
#define VC_LS_X               0x01  /* tabla del scroll X                     */
#define VC_LS_Y               0x02  /* tabla del scroll Y                     */
#define VC_LS_LINES           240   /* líneas lógicas con efecto (0-239)      */
void     vc_line_scroll_enable(uint8_t ejes);               /* 0 = apagada    */
void     vc_line_scroll_set(uint8_t eje, uint8_t linea, uint16_t valor);
void     vc_line_scroll_load(uint8_t eje, uint8_t primera, uint8_t cuantas,
                             const uint16_t *valores);      /* cuantas líneas */
void     vc_line_scroll_fill(uint8_t eje, uint16_t valor);  /* todas las líneas */
/* Franja (core Fase 28): el mismo valor en 'cuantas' líneas seguidas (0 = 256)
 * con UNA escritura (LS_COUNT, $D828): una franja de parallax de 80 líneas
 * cuesta lo mismo que una línea. Las líneas que cambian una a una (agua, calor)
 * siguen con _set/_load. Con un core anterior solo se escribe la primera. */
void     vc_line_scroll_run(uint8_t eje, uint8_t primera, uint8_t cuantas,
                            uint16_t valor);

/* --- Paletas programables ($D813-$D815) ---
 * Fija el puntero de entrada (0-63: ver el mapa de §5, VC_PAL_BG/VC_PAL_SPR).
 * Escríbelo una vez y luego usa vc_pal_set/vc_pal_load (auto-incrementan). */
void     vc_pal_ptr(uint8_t entrada);

/* Escribe UNA entrada con un color RGB444 (auto-incrementa el puntero). */
void     vc_pal_set(uint8_t entrada, uint16_t rgb444);

/* Carga 'count' colores RGB444 consecutivos desde un array (auto-incrementa). */
void     vc_pal_load(uint8_t entrada, const uint16_t *colores, uint8_t count);

/* --- Helpers de paleta: por (paleta, color) o paleta completa ---
 * OJO: una entrada de paleta es COMPARTIDA. Cambiarla afecta a todo lo que la
 * use: los tiles graficos Y el texto de esa paleta. No es "el color del texto".
 * Truco: reserva una paleta entera para el texto y no la uses para graficos.
 * La entrada (3,3) es BG_COLOR: ver vc_set_bgcolor().
 * paleta = 0-7 (para sprites vale también VC_SPPAL_4..7, es decir $08-$0B). */
void     vc_pal_set_bg(uint8_t paleta, uint8_t color, uint16_t rgb444);
void     vc_pal_set_spr(uint8_t paleta, uint8_t color, uint16_t rgb444);
void     vc_pal_load_bg(uint8_t paleta, const uint16_t *colores4);
void     vc_pal_load_spr(uint8_t paleta, const uint16_t *colores4);

/* ===========================================================================
 * 9. CAPA DE ALTO NIVEL
 * =========================================================================== */

/* --- Atributos por paleta/flags (wrapper cómodo) --- */
void     vc_set_cell_attr(uint8_t col, uint8_t row, uint8_t paleta,
                         uint8_t flags);          /* flags: VC_ATTR_*        */
void     vc_free_cell(uint8_t col, uint8_t row);  /* tile 0, attr 0          */

/* --- Sprites --- */
typedef struct {
    uint8_t  x_lo;      /* X bits 7:0                                                */
    uint8_t  y;         /* Y (>= VC_SPR_DISABLED deshabilita)                        */
    uint8_t  tile;      /* patrón 0-255 (core anterior: 0-127, el bit 7 se ignoraba) */
    uint8_t  flags;     /* VC_SPR_* | paleta                                         */
    uint8_t  coll;      /* VC_COLL_*                                                 */
} vc_sprite_t;

/* --- OAM sombra ($D900-$D9EF) y copia en el VBLANK ($D81D) ---
 * La OAM sombra es una copia de la OAM de 240 bytes (48 sprites x 5 campos, el
 * mismo formato que vc_sprite_t), mapeada en $D900. Se LEE y se ESCRIBE como
 * memoria normal (sin el puerto $D800-$D802) cuando se quiera;
 * escribir $D81D pide copiarla entera a la OAM al EMPEZAR el próximo VBLANK
 * (el hardware tarda ~6 us; el CPU no se para). El frame en curso no cambia:
 * el cambio de los 48 sprites es atómico, sin parpadeos ni sprites a medias.
 *
 *   Recomendado - la sombra ES la tabla de sprites del juego (0 bytes de RAM):
 *       VC_OAM_SHADOW[n].y += vy; ...   // leer, modificar, escribir
 *       vc_oam_commit();                // una vez por frame
 *   Alternativa - array propio en RAM (código anterior):
 *       vc_sprite_t oam[VC_NUM_SPRITES];
 *       ... oam[n].x_lo = x; oam[n].y = y; ...
 *       vc_oam_dma(oam);     // copia los 240 bytes a la sombra + pide la copia
 *
 * vc_oam_dma() tarda ~0,7 ms (copia por software) y se puede llamar en
 * cualquier momento del frame. Las escrituras por el puerto ($D800-$D802)
 * siguen funcionando, pero la próxima copia las pisa (la sombra manda).
 * La sombra arranca sin definir: rellenarla entera antes del primer commit.
 * Necesita el core con OAM sombra; en uno anterior no hace nada.
 *
 * Sprites 32-47 (core de 48 sprites, Fase 26): van a continuación, en
 * $D9A0-$D9EF y en las direcciones 160-239 del puerto. El reset y el SETUP
 * ($D816, vc_clear_vram) los ocultan, y la copia solo los incluye desde que
 * el programa escribe algo en $D9A0-$D9EF: un programa de 32 sprites no los
 * ve. Con el core de 32 sprites esas escrituras no hacen nada (solo se ven
 * los 32 primeros). vc_oam_dma() copia VC_NUM_SPRITES = 48: el array tiene
 * que ser de VC_NUM_SPRITES. */
#define VC_OAM_SHADOW   ((vc_sprite_t *)0xD900)
void     vc_oam_dma(const vc_sprite_t *oam);
void     vc_oam_commit(void);

void     vc_sprite_set(uint8_t spr, const vc_sprite_t *s);
void     vc_sprite_move(uint8_t spr, uint16_t x, uint8_t y, uint8_t base_flags);
void     vc_sprite_disable(uint8_t spr);
void     vc_sprite16_set(uint8_t first, uint16_t x, uint8_t y,
                         uint8_t tile0, uint8_t flags); /* objeto 16x16 (4 sprites) */

/* --- Colisión --- */
uint8_t  vc_solid_hit(void);                        /* flag global            */

/* Colisión SPRITE <-> SPRITE por hardware (core con IRQ de vídeo, Fase 23).
 * Al empezar cada VBLANK el core deja en $D821-$D824 (sprites 0-31) y
 * $D826-$D827 (sprites 32-47, core de 48 sprites) qué sprites tocaron a
 * otro durante el frame que acaba de dibujarse (un píxel OPACO de los dos en
 * el mismo punto; los transparentes no cuentan). VC_STATUS_SPR_HIT dice si
 * hubo alguna. Con tres sprites en el mismo píxel solo se marcan los dos de
 * menor índice en ese píxel. Uso típico, tras vc_wait_vblank():
 *     if (vc_spr_hit(JUGADOR)) { ...buscar con quién por cajas... }
 * Ventaja: el juego solo compara cajas cuando el hardware ya vio un choque. */
uint8_t  vc_spr_hit(uint8_t n);     /* != 0: el sprite n (0-47) tocó a otro   */

/* --- Fundido por hardware (core con fundido, Fase 24; registro $D825) ---
 * Oscurece (o aclara) TODA la imagen sin tocar las paletas: cada componente
 * R, G, B (0-15) sale como c*(15-nivel)/15 a negro, o se acerca a 15 a blanco.
 * El nivel nuevo se aplica al empezar el VBLANK siguiente.
 *     vc_fade_out(2);                 // a negro en 15 pasos, 2 frames por paso
 *     ...cambiar de pantalla...
 *     vc_fade_in(2);                  // vuelve a la imagen normal
 *     vc_fade(VC_FADE_WHITE); vc_fade_out(1);   // destello a blanco
 * vc_fade_out/vc_fade_in esperan el VBLANK leyendo STATUS (bloquean). Para
 * hacerlo sin parar el juego, llamar a vc_fade(n) una vez por frame. */
#define VC_FADE_WHITE  0x10         /* bit 4: fundido a blanco                 */
#define VC_FADE_MAX    15           /* nivel máximo: todo negro (o blanco)     */
extern uint8_t vc_fade_level;       /* último valor escrito con vc_fade*()     */
void     vc_fade(uint8_t valor);    /* nivel 0-15 (| VC_FADE_WHITE)            */
void     vc_fade_out(uint8_t frames); /* nivel -> 15, 'frames' por paso        */
void     vc_fade_in(uint8_t frames);  /* nivel -> 0                            */

/* Cajas AABB (núcleo en ensamblador, src/box_overlap.s). */
typedef struct {
    uint16_t x, y;      /* esquina superior izquierda (X 9 bits, Y 8 bits)   */
    uint16_t w, h;      /* ancho y alto en píxeles lógicos                   */
} vc_box_t;

/* 1 = la caja A solapa con la caja B. */
uint8_t  vc_box_overlap(const vc_box_t *a, const vc_box_t *b);

/* 1 = el punto (px,py) cae dentro de la caja b. */
uint8_t  vc_box_contains(const vc_box_t *b, uint16_t px, uint16_t py);

/* Construye una caja desde un sprite 8x8 en (x,y) (o 16x16/32x32). */
void     vc_box_from_sprite(vc_box_t *box, uint16_t x, uint16_t y,
                            uint8_t size);          /* size = 8, 16 o 32 */

/* --- Texto (modo texto: tile = ASCII, paleta 0, color 3 = tinta) --- */
void     vc_text_init(void);                        /* limpia 40x30 con espacio*/
void     vc_put_char(uint8_t col, uint8_t row, char c);
void     vc_put_str(uint8_t col, uint8_t row, const char *s);
void     vc_put_str_pal(uint8_t col, uint8_t row, const char *s, uint8_t paleta);

/* --- Fondo: carga de tileset y volcado de pantalla --- */
void     vc_clear_vram(void);                       /* limpia TODA la VRAM     */
void     vc_load_tiles(uint8_t tile_base, uint8_t count,
                       const uint8_t *pat0, const uint8_t *pat1);
/* Igual en el banco elegido (0 = tiles 0-255, 1 = 256-511). No cruza de banco:
 * tile_base + count <= 256. */
void     vc_load_tiles_bank(uint8_t banco, uint8_t tile_base, uint8_t count,
                            const uint8_t *pat0, const uint8_t *pat1);
void     vc_blit_screen(const uint8_t *src);        /* copia 40x30 = 1200 B    */

/* ===========================================================================
 * 9b. IRQ DE VÍDEO (core con IRQ de vídeo, Fase 23; monitor v3.6.0 o posterior)
 * ===========================================================================
 * El core puede pedir IRQ al empezar el VBLANK y en una línea elegida. El
 * monitor v3.6.0 salta por un vector en RAM ($077E); vc_irq_install() pone ahí
 * un manejador que cuenta frames y vuelve al vector anterior para las IRQ que
 * no son de vídeo. Al volver al monitor, éste restaura su vector.
 *
 *     vc_irq_install();
 *     for (;;) {
 *         uint8_t n = vc_wait_frame();   // frames pasados: 1 normalmente
 *         mover(n);                      // velocidad constante aunque el
 *         ...                            // bucle tarde más de un frame
 *     }
 *
 * vc_wait_frame() no se pierde un VBLANK aunque el bucle se retrase (cuenta la
 * IRQ), a diferencia de esperar el bit de STATUS.
 * La rutina de vc_irq_line() se ejecuta DENTRO de la IRQ: debe ser de
 * ensamblador y no usar el runtime de C (stack de cc65, ptr1, tmp1...). Llega
 * al empezar a dibujarse la línea lógica pedida; lo que cambie (scroll,
 * paleta...) se nota a partir de ahí. Para scroll por línea es mejor la tabla
 * por línea (vc_line_scroll_*), que no gasta CPU. */
extern volatile uint8_t vc_frames;  /* +1 en cada VBLANK (con la IRQ instalada) */
void     vc_irq_install(void);      /* instala el manejador + IRQ de VBLANK, CLI */
void     vc_irq_remove(void);       /* apaga las IRQ de vídeo y deja el vector  */
uint8_t  vc_wait_frame(void);       /* espera un VBLANK; devuelve frames pasados */
void     vc_irq_line(uint8_t linea, void (*rutina)(void)); /* rutina 0 = apagar */

/* ===========================================================================
 * 10. MACROS DE CONVENIENCIA (rápidas, sin llamada)
 * =========================================================================== */

/* Escribe un dato en una dirección de VRAM ya conocida (2 accesos + disparo) */
#define VC_WRITE(area, addr, data) do {          \
    VID_ADDR_LO = (uint8_t)(addr);               \
    VID_ADDR_HI = (uint8_t)((area)) | (uint8_t)(((addr) >> 8) & 0x07); \
    VID_DATA    = (data);                        \
} while (0)

/* Celda del tilemap: fila*64 + col */
#define VC_CELL(col, row) ((uint16_t)((row) * VC_MAP_COLS + (col)))

/* Dirección de patrón de fondo: tile*8 + fila */
#define VC_BG_PAT_ADDR(tile, fila) ((uint16_t)((tile) * 8 + (fila)))

/* Dirección de patrón de sprite: patron*8 + fila (patron = índice 0..127) */
#define VC_SPR_PAT_ADDR(patron, fila) ((uint16_t)((patron) * 8 + (fila)))

/* Byte de OAM: sprite*5 + campo */
#define VC_OAM_ADDR(spr, field) ((uint16_t)((spr) * 5 + (field)))

#endif /* VIDEO_H */
