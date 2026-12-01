/**
 * ============================================================================
 * examples/bancos/main.c - Prueba de 512 TILES y 256 PATRONES DE SPRITE
 * ============================================================================
 * Pantalla de prueba para comprobar en la placa, de un vistazo:
 *
 *   1. MISMO INDICE, OTRO BANCO: dos celdas con el MISMO indice de tile ($90).
 *      La de la izquierda es del banco 0 (rayas diagonales) y la de la
 *      derecha del banco 1 (VC_ATTR_BANK1, cuadros concentricos).
 *      Deben verse DISTINTAS.
 *   2. SPRITE 5 / 133: dos sprites con patron 5 (rombo) y 133 = 5 + 128 (aspa).
 *      Deben verse DISTINTOS.
 *   3. BANCO 1 COMPLETO: una rejilla de 16x16 con los 256 tiles del banco 1
 *      (tiles 256-511), cada uno con un dibujo distinto generado a partir de su
 *      numero. Ninguna celda debe quedar vacia ni repetir a su vecina.
 *   4. El TEXTO sigue saliendo bien: la fuente vive en el banco 0.
 *
 * En un core ANTERIOR se veria: las dos celdas de (1) iguales, los dos sprites
 * de (2) iguales (rombo), y la rejilla con los tiles del banco 0 (texto y
 * huecos) en vez de 256 dibujos distintos.
 *
 * Tecla 'q' por UART para salir al monitor.
 * ============================================================================
 */

#include <stdint.h>
#include "video.h"
#include "romapi.h"

#define T_PRUEBA   0x90    /* mismo indice en los dos bancos              */
#define P_ROMBO    5       /* patron de sprite bajo                       */
#define P_ASPA     (5 + 128)   /* patron de sprite alto                   */

/* Banco 0, tile $90: rayas diagonales (color 3) */
static const uint8_t rayas_p0[8] = {0x81,0x42,0x24,0x18,0x18,0x24,0x42,0x81};
static const uint8_t rayas_p1[8] = {0x81,0x42,0x24,0x18,0x18,0x24,0x42,0x81};
/* Banco 1, tile $90: cuadros concentricos (colores 1, 2 y 3) */
static const uint8_t cuadros_p0[8] = {0xFF,0x81,0xBD,0xA5,0xA5,0xBD,0x81,0xFF};
static const uint8_t cuadros_p1[8] = {0xFF,0x81,0x81,0x99,0x99,0x81,0x81,0xFF};

/* Sprite 5: rombo; sprite 133: aspa */
static const uint8_t rombo_p0[8] = {0x18,0x24,0x5A,0xBD,0xBD,0x5A,0x24,0x18};
static const uint8_t rombo_p1[8] = {0x18,0x3C,0x66,0xC3,0xC3,0x66,0x3C,0x18};
static const uint8_t aspa_p0[8]  = {0xC3,0xE7,0x7E,0x3C,0x3C,0x7E,0xE7,0xC3};
static const uint8_t aspa_p1[8]  = {0xC3,0x66,0x3C,0x18,0x18,0x3C,0x66,0xC3};

#define GRID_COL   12      /* rejilla 16x16 del banco 1                   */
#define GRID_FILA  10

static uint8_t check_quit(void) {
    while (rom_uart_rx_ready()) {
        char c = rom_uart_getc();
        if (c == 'q' || c == 'Q') return 1;
    }
    return 0;
}

/* Dibujo unico para el tile 'i' del banco 1: un "codigo de barras" del
 * numero, distinto en cada fila para que nunca quede vacio. */
static void cargar_banco1(void) {
    uint8_t p0[8], p1[8];
    uint8_t r;
    uint16_t i;
    for (i = 0; i < 256; i++) {
        for (r = 0; r < 8; r++) {
            p0[r] = (uint8_t)(i ^ (r * 0x11));
            p1[r] = (r & 1) ? (uint8_t)i : (uint8_t)~i;
        }
        vc_load_bg_pattern_bank(1, (uint8_t)i, p0, p1);
    }
}

static void escena(void) {
    uint16_t i;
    vc_sprite_t s;

    vc_wait_ready();
    vc_wait_vblank();
    vc_clear_vram();
    vc_wait_setup();

    vc_set_raster(0xFF, 0xFF);
    vc_set_scroll_x(0);
    vc_set_scroll_y(0);
    vc_set_bgcolor(VC_BG_COLOR_DEFAULT);

    /* Patrones */
    cargar_banco1();                                             /* 256 dibujos */
    vc_load_bg_pattern_bank(0, T_PRUEBA, rayas_p0,   rayas_p1);   /* $90 banco 0 */
    vc_load_bg_pattern_bank(1, T_PRUEBA, cuadros_p0, cuadros_p1); /* $90 banco 1 */
    vc_load_spr_pattern(P_ROMBO, rombo_p0, rombo_p1);
    vc_load_spr_pattern(P_ASPA,  aspa_p0,  aspa_p1);

    /* Texto: paleta 0 (su color 3 es blanco; la 3 es BG_COLOR) */
    vc_put_str_pal(1, 1, "512 TILES / 256 SPRITES", VC_BGPAL_0);

    /* 1. Mismo indice, otro banco */
    vc_put_str_pal(1, 3, "TILE $90:", VC_BGPAL_0);
    vc_put_cell(12, 4, T_PRUEBA);
    vc_set_cell_attr(12, 4, VC_BGPAL_0, 0);                  /* banco 0 */
    vc_put_cell(15, 4, T_PRUEBA);
    vc_set_cell_attr(15, 4, VC_BGPAL_1, VC_ATTR_BANK1);      /* banco 1 */
    vc_put_str_pal(11, 5, "B0", VC_BGPAL_0);
    vc_put_str_pal(14, 5, "B1", VC_BGPAL_0);

    /* 2. Sprites 5 y 133 */
    vc_put_str_pal(21, 3, "SPRITE 5 / 133", VC_BGPAL_0);
    s.y     = 4 * 8;
    s.coll  = VC_COLL_CENTER;
    s.x_lo  = 22 * 8;
    s.tile  = P_ROMBO;
    s.flags = VC_SPPAL_1 | VC_SPR_SCALE2X;
    vc_sprite_set(0, &s);
    s.x_lo  = 30 * 8;
    s.tile  = P_ASPA;
    s.flags = VC_SPPAL_2 | VC_SPR_SCALE2X;
    vc_sprite_set(1, &s);

    /* 3. Rejilla con los 256 tiles del banco 1 (tiles 256-511) */
    vc_put_str_pal(1, 8, "BANCO 1 COMPLETO (TILES 256-511)", VC_BGPAL_0);
    for (i = 0; i < 256; i++) {
        uint8_t c = (uint8_t)(GRID_COL + (i & 15));
        uint8_t f = (uint8_t)(GRID_FILA + (i >> 4));
        vc_put_cell(c, f, VC_TILE_LO(256 + i));
        vc_set_cell_attr(c, f, (uint8_t)((i >> 4) & 7), VC_TILE_BANK(256 + i));
    }

    vc_put_str_pal(1, 28, "'q' sale", VC_BGPAL_0);
}

int main(void) {
    rom_uart_puts("\r\nPrueba de bancos: 512 tiles / 256 sprites (vc). 'q' sale.\r\n");
    rom_uart_puts("1) TILE $90: B0 (rayas) y B1 (cuadros) deben ser distintos.\r\n");
    rom_uart_puts("2) Sprite 5 (rombo) y 133 (aspa) deben ser distintos.\r\n");
    rom_uart_puts("3) Rejilla 16x16: 256 dibujos distintos, ninguno vacio.\r\n");
    rom_uart_puts("4) El texto se ve bien (fuente en el banco 0).\r\n");

    escena();

    while (!check_quit()) {
        vc_wait_vblank();
        vc_wait_vblank_end();
    }

    vc_wait_vblank();
    vc_clear_vram();
    rom_uart_puts("\r\nSaliendo al monitor...\r\n");
    return 0;
}
