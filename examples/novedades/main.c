/**
 * ============================================================================
 * examples/novedades/main.c - Prueba de las NOVEDADES del core de video
 * ============================================================================
 * Pantalla de prueba para comprobar en la placa, de un vistazo, las tres
 * funciones nuevas del core (8+8 paletas y atributos de tile completos):
 *
 *   1. FLIP DE TILE (atributo bits 5/6): cada tile volteado por HARDWARE se
 *      dibuja junto a una REFERENCIA volteada por SOFTWARE (otro patron).
 *      Cada pareja debe verse IDENTICA.
 *   2. 8 PALETAS DE FONDO (atributo bits 2:0): ocho bloques de franjas, uno
 *      por paleta. Las 0-3 tienen los colores de siempre; las 4-7 se
 *      reprograman (rojo, amarillo, violeta, naranja) y deben verse distintas.
 *   3. 8 PALETAS DE SPRITE (FLAGS bits 1:0 y 3): ocho rombos, uno por paleta.
 *   4. PRIO DE CELDA (atributo bit 7): una cara (sprite) va y viene cruzando
 *      dos columnas de ladrillo. Pasa POR DELANTE de la columna NORMAL y POR
 *      DETRAS de la columna PRIO (se la ve solo por los huecos del ladrillo).
 *
 * Comprobacion extra: la paleta de fondo 7, color 3 (entrada 47) se pone en
 * naranja. El MARGEN de la pantalla (BG_COLOR = entrada 15) debe seguir AZUL.
 *
 * En un core ANTERIOR (sin estas funciones) se veria: parejas distintas en
 * los flips, bloques 4-7 iguales a 0-3, rombos 4-7 iguales a 0-3 y la cara
 * por delante de las dos columnas.
 *
 * Tecla 'q' por UART para salir al monitor.
 * ============================================================================
 */

#include <stdint.h>
#include "video.h"
#include "romapi.h"

/* --- Patrones de FONDO propios (rango $80-$FF: el setup no los toca) --- */
#define T_F        0x80    /* "F" de 3 colores, original                     */
#define T_F_X      0x81    /* referencia: volteada en X por software         */
#define T_F_Y      0x82    /* referencia: volteada en Y por software         */
#define T_F_XY     0x83    /* referencia: volteada en X e Y por software     */
#define T_FRANJAS  0x84    /* franjas verticales de colores 1, 2 y 3          */
#define T_LADRILLO 0x85    /* ladrillo con huecos (color 0 = transparente)   */

/* --- Patrones de SPRITE propios (el 0-2 los borra el setup) --- */
#define P_ROMBO    3
#define P_CARA     4

/* "F" asimetrica (colores: 3 contorno, 1 brazo superior, 2 brazo inferior):
 *   3 3 3 3 3 3 . .
 *   3 1 1 1 1 . . .
 *   3 1 . . . . . .
 *   3 3 3 3 . . . .
 *   3 2 2 . . . . .
 *   3 2 . . . . . .
 *   3 2 . . . . . .
 *   3 . . . . . . .                                                         */
static const uint8_t f_p0[8] = {0xFC,0xF8,0xC0,0xF0,0x80,0x80,0x80,0x80};
static const uint8_t f_p1[8] = {0xFC,0x80,0x80,0xF0,0xE0,0xC0,0xC0,0x80};

/* Franjas verticales: columnas 0-1 color 1, 2-4 color 2, 5-7 color 3. */
static const uint8_t franjas_p0[8] = {0xC7,0xC7,0xC7,0xC7,0xC7,0xC7,0xC7,0xC7};
static const uint8_t franjas_p1[8] = {0x3F,0x3F,0x3F,0x3F,0x3F,0x3F,0x3F,0x3F};

/* Ladrillo: fila superior color 3, resto color 2, juntas transparentes. */
static const uint8_t ladrillo_p0[8] = {0xEF,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
static const uint8_t ladrillo_p1[8] = {0xEF,0xEF,0xEF,0x00,0xBF,0xBF,0xBF,0x00};

/* Rombo de sprite: contorno 3, relleno 2, centro 1. */
static const uint8_t rombo_p0[8] = {0x18,0x24,0x5A,0xBD,0xBD,0x5A,0x24,0x18};
static const uint8_t rombo_p1[8] = {0x18,0x3C,0x66,0xC3,0xC3,0x66,0x3C,0x18};

/* Cara: relleno color 1, ojos y boca color 3. */
static const uint8_t cara_p0[8] = {0x3C,0x7E,0xFF,0xFF,0xFF,0xFF,0x7E,0x3C};
static const uint8_t cara_p1[8] = {0x00,0x00,0x24,0x24,0x00,0x42,0x3C,0x00};

/* --- Paletas nuevas (4-7). Color 0 no se usa (transparente). --- */
static const uint16_t bgpal4[4] = {0x000, 0x800, 0xC00, 0xF88};   /* rojo     */
static const uint16_t bgpal5[4] = {0x000, 0x880, 0xCC0, 0xFF8};   /* amarillo */
static const uint16_t bgpal6[4] = {0x000, 0x408, 0x80C, 0xC8F};   /* violeta  */
static const uint16_t bgpal7[4] = {0x000, 0x840, 0xC60, 0xFA4};   /* naranja  */

static const uint16_t sppal4[4] = {0x000, 0xF00, 0x800, 0xFCC};   /* rojos    */
static const uint16_t sppal5[4] = {0x000, 0xFF0, 0x880, 0x000};   /* cara     */
static const uint16_t sppal6[4] = {0x000, 0x0F8, 0x084, 0xCFE};   /* aguamar. */
static const uint16_t sppal7[4] = {0x000, 0xF0F, 0x808, 0xFCF};   /* rosas    */

/* Paletas de sprite 0-7 en forma de FLAGS. */
static const uint8_t sppal_flags[8] = {
    VC_SPPAL_0, VC_SPPAL_1, VC_SPPAL_2, VC_SPPAL_3,
    VC_SPPAL_4, VC_SPPAL_5, VC_SPPAL_6, VC_SPPAL_7
};

static const char digitos[] = "01234567";

/* Columnas de las dos columnas de ladrillo (prueba de PRIO). */
#define COL_NORMAL  10
#define COL_PRIO    26
#define FILA_COLS   20     /* primera fila de las columnas de ladrillo      */
#define ALTO_COLS   6

/* ===========================================================================
 * Utilidades
 * =========================================================================== */
static uint8_t check_quit(void) {
    while (rom_uart_rx_ready()) {
        char c = rom_uart_getc();
        if (c == 'q' || c == 'Q') return 1;
    }
    return 0;
}

static uint8_t rev8(uint8_t v) {
    uint8_t r = 0, i;
    for (i = 0; i < 8; i++) {
        r = (uint8_t)((r << 1) | (v & 1));
        v >>= 1;
    }
    return r;
}

/* Carga la "F" y sus tres referencias volteadas por software. */
static void cargar_f(void) {
    uint8_t x0[8], x1[8], y0[8], y1[8], xy0[8], xy1[8];
    uint8_t i;
    for (i = 0; i < 8; i++) {
        x0[i]      = rev8(f_p0[i]);          /* X: bits al reves            */
        x1[i]      = rev8(f_p1[i]);
        y0[i]      = f_p0[7 - i];            /* Y: filas al reves           */
        y1[i]      = f_p1[7 - i];
        xy0[i]     = rev8(f_p0[7 - i]);      /* XY: las dos cosas           */
        xy1[i]     = rev8(f_p1[7 - i]);
    }
    vc_load_bg_pattern(T_F,    f_p0, f_p1);
    vc_load_bg_pattern(T_F_X,  x0,   x1);
    vc_load_bg_pattern(T_F_Y,  y0,   y1);
    vc_load_bg_pattern(T_F_XY, xy0,  xy1);
}

/* Celda con tile, paleta y flags de atributo. */
static void celda(uint8_t col, uint8_t fila, uint8_t tile,
                  uint8_t paleta, uint8_t flags) {
    vc_put_cell(col, fila, tile);
    vc_set_cell_attr(col, fila, paleta, flags);
}

/* ===========================================================================
 * Escena
 * =========================================================================== */
static void escena(void) {
    uint8_t i, f;

    vc_wait_ready();
    vc_wait_vblank();
    vc_clear_vram();                 /* tilemap, atributos, OAM y fuente     */
    vc_wait_setup();

    vc_set_raster(0xFF, 0xFF);       /* sin bandas: todo con el scroll global */
    vc_set_scroll_x(0);
    vc_set_scroll_y(0);
    vc_set_bgcolor(VC_BG_COLOR_DEFAULT);

    /* Patrones */
    cargar_f();
    vc_load_bg_pattern(T_FRANJAS,  franjas_p0,  franjas_p1);
    vc_load_bg_pattern(T_LADRILLO, ladrillo_p0, ladrillo_p1);
    vc_load_spr_pattern(P_ROMBO, rombo_p0, rombo_p1);
    vc_load_spr_pattern(P_CARA,  cara_p0,  cara_p1);

    /* Paletas 4-7 (fondo y sprite) */
    vc_pal_load_bg(VC_BGPAL_4, bgpal4);
    vc_pal_load_bg(VC_BGPAL_5, bgpal5);
    vc_pal_load_bg(VC_BGPAL_6, bgpal6);
    vc_pal_load_bg(VC_BGPAL_7, bgpal7);     /* entrada 47: NO es BG_COLOR   */
    vc_pal_load_spr(VC_SPPAL_4, sppal4);
    vc_pal_load_spr(VC_SPPAL_5, sppal5);
    vc_pal_load_spr(VC_SPPAL_6, sppal6);
    vc_pal_load_spr(VC_SPPAL_7, sppal7);

    vc_put_str_pal(1, 1, "NOVEDADES DEL CORE DE VIDEO", VC_BGPAL_0);

    /* --- 1. Flips de tile: hardware | referencia --- */
    vc_put_str_pal(1, 3, "FLIP DE TILE  (hw / ref: iguales)", VC_BGPAL_0);
    celda( 4, 5, T_F,    VC_BGPAL_0, 0);
    celda( 6, 5, T_F,    VC_BGPAL_0, 0);
    celda(12, 5, T_F,    VC_BGPAL_0, VC_ATTR_FLIP_X);
    celda(14, 5, T_F_X,  VC_BGPAL_0, 0);
    celda(20, 5, T_F,    VC_BGPAL_0, VC_ATTR_FLIP_Y);
    celda(22, 5, T_F_Y,  VC_BGPAL_0, 0);
    celda(28, 5, T_F,    VC_BGPAL_0, VC_ATTR_FLIP_X | VC_ATTR_FLIP_Y);
    celda(30, 5, T_F_XY, VC_BGPAL_0, 0);
    vc_put_str_pal( 4, 6, "N",  VC_BGPAL_0);
    vc_put_str_pal(12, 6, "X",  VC_BGPAL_0);
    vc_put_str_pal(20, 6, "Y",  VC_BGPAL_0);
    vc_put_str_pal(28, 6, "XY", VC_BGPAL_0);

    /* --- 2. Paletas de fondo 0-7 --- */
    vc_put_str_pal(1, 8, "PALETAS DE FONDO 0-7", VC_BGPAL_0);
    for (i = 0; i < 8; i++) {
        celda((uint8_t)(2 + i * 4), 10, T_FRANJAS, i, 0);
        celda((uint8_t)(3 + i * 4), 10, T_FRANJAS, i, 0);
        celda((uint8_t)(4 + i * 4), 10, T_FRANJAS, i, 0);
        vc_put_cell((uint8_t)(3 + i * 4), 11, (uint8_t)digitos[i]);
        vc_set_cell_attr((uint8_t)(3 + i * 4), 11, i, 0);   /* digito en su paleta */
    }

    /* --- 3. Paletas de sprite 0-7 --- */
    vc_put_str_pal(1, 13, "PALETAS DE SPRITE 0-7", VC_BGPAL_0);
    for (i = 0; i < 8; i++) {
        vc_sprite_t s;
        s.x_lo  = (uint8_t)(16 + i * 32);
        s.y     = 15 * 8;
        s.tile  = P_ROMBO;
        s.flags = (uint8_t)(sppal_flags[i] | VC_SPR_SCALE2X);
        s.coll  = VC_COLL_CENTER;
        vc_sprite_set(i, &s);
        vc_put_char((uint8_t)(3 + i * 4), 17, digitos[i]);
    }

    /* --- 4. PRIO de celda --- */
    vc_put_str_pal(1, 19, "PRIO DE CELDA", VC_BGPAL_0);
    for (f = 0; f < ALTO_COLS; f++) {
        for (i = 0; i < 2; i++) {
            celda((uint8_t)(COL_NORMAL + i), (uint8_t)(FILA_COLS + f),
                  T_LADRILLO, VC_BGPAL_1, 0);
            celda((uint8_t)(COL_PRIO + i), (uint8_t)(FILA_COLS + f),
                  T_LADRILLO, VC_BGPAL_1, VC_ATTR_PRIO);
        }
    }
    vc_put_str_pal(COL_NORMAL - 2, FILA_COLS + ALTO_COLS, "NORMAL", VC_BGPAL_0);
    vc_put_str_pal(COL_PRIO - 1,   FILA_COLS + ALTO_COLS, "PRIO",   VC_BGPAL_0);

    vc_put_str_pal(1, 28, "margen azul?  'q' sale", VC_BGPAL_0);
}

/* ===========================================================================
 * MAIN
 * =========================================================================== */
int main(void) {
    uint16_t x = 24;
    int8_t   dx = 1;
    const uint8_t y_cara = (FILA_COLS + 2) * 8;

    rom_uart_puts("\r\nPrueba de novedades del core (vc). 'q' sale.\r\n");
    rom_uart_puts("1) FLIP: cada pareja hw|ref debe verse igual.\r\n");
    rom_uart_puts("2) Fondo: bloques 4-7 rojo/amarillo/violeta/naranja.\r\n");
    rom_uart_puts("3) Sprites: rombos 4-7 rojo/amarillo/aguamarina/rosa.\r\n");
    rom_uart_puts("4) PRIO: la cara pasa DELANTE de NORMAL y DETRAS de PRIO.\r\n");
    rom_uart_puts("   El margen debe seguir azul.\r\n");

    escena();

    /* La cara es el sprite 8. vc_sprite_move escribe X, Y y FLAGS pero NO el
     * TILE: sin esto el sprite queda con el patron 0, que el setup deja en
     * blanco, y la cara no se ve. */
    vc_oam_put(8, VC_OAM_TILE, P_CARA);
    vc_oam_put(8, VC_OAM_COLL, VC_COLL_CENTER);

    while (!check_quit()) {
        vc_wait_vblank();
        vc_sprite_move(8, x, y_cara, (uint8_t)(VC_SPPAL_5 | VC_SPR_SCALE2X));
        x = (uint16_t)(x + dx);
        if (x >= 280) dx = -1;
        if (x <= 24)  dx = 1;
        vc_wait_vblank_end();
    }

    vc_wait_vblank();
    vc_clear_vram();
    rom_uart_puts("\r\nSaliendo al monitor...\r\n");
    return 0;
}
