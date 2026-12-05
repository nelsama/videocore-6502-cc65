/**
 * ============================================================================
 * examples/raster/main.c - Prueba de TABLA POR LINEA, OAM SOMBRA y
 *                          16 SPRITES POR LINEA
 * ============================================================================
 * Pantalla de prueba para comprobar en la placa, de un vistazo:
 *
 *   1. TABLA DE SCROLL POR LINEA (vc_line_scroll_*), solo eje X:
 *      - lineas 0-23   : scroll 0 (la cabecera de texto queda QUIETA)
 *      - lineas 24-175 : una ONDA animada (cada linea con su desplazamiento)
 *      - lineas 176-239: PARALLAX de 4 franjas a 4 velocidades distintas
 *      El fondo son franjas verticales: se ven ondular y deslizarse.
 *   2. OAM SOMBRA: 16 bolas rebotan por la zona de la onda. La tabla de
 *      sprites del programa ES la sombra (VC_OAM_SHADOW, en $D900): se lee y
 *      se escribe como un array, sin copia en RAM, y vc_oam_commit() una vez
 *      por frame la pasa a la OAM en el VBLANK. No escribe ningun sprite por
 *      el puerto $D800-$D802.
 *   3. 16 SPRITES POR LINEA: una fila de 16 bolas en la MISMA linea (zona del
 *      parallax, abajo). Deben verse las 16.
 *
 * En un core ANTERIOR se veria: el fondo quieto (sin onda ni parallax), las
 * bolas que rebotan no aparecerian (la sombra no existe) y de la fila de abajo
 * solo se verian 12.
 *
 * Tecla 'q' por UART para salir al monitor.
 * ============================================================================
 */

#include <stdint.h>
#include "video.h"
#include "romapi.h"

#define T_FRANJAS   0x80   /* tile de fondo: franjas verticales            */
#define P_BOLA      3      /* patron de sprite: bola                       */

#define ONDA_INI    24     /* primera linea de la onda                     */
#define ONDA_N      152    /* lineas con onda (24..175)                    */
#define PARA_INI    176    /* primera linea del parallax                   */
#define PARA_N      64     /* 4 franjas de 16 lineas                       */

#define N_REBOTE    16     /* sprites 16..31 rebotan                       */
#define FILA_Y      200    /* linea de la fila de 16 sprites               */

/* Franjas: columnas 0-1 color 1, 2-4 color 2, 5-7 color 3 */
static const uint8_t franjas_p0[8] = {0xC7,0xC7,0xC7,0xC7,0xC7,0xC7,0xC7,0xC7};
static const uint8_t franjas_p1[8] = {0x3F,0x3F,0x3F,0x3F,0x3F,0x3F,0x3F,0x3F};
/* Bola: contorno 3, relleno 1 */
static const uint8_t bola_p0[8] = {0x3C,0x7E,0xFF,0xFF,0xFF,0xFF,0x7E,0x3C};
static const uint8_t bola_p1[8] = {0x3C,0x42,0x81,0x81,0x81,0x81,0x42,0x3C};

/* Seno de 32 pasos, amplitud 8, desplazado +8 (0..16): un periodo */
static const uint8_t seno32[32] = {
    8,10,11,12,14,15,15,16,16,16,15,15,14,12,11,10,
    8, 6, 5, 4, 2, 1, 1, 0, 0, 0, 1, 1, 2, 4, 5, 6
};

#define oam VC_OAM_SHADOW                   /* la tabla de sprites: la sombra */
static uint16_t onda[ONDA_N + 32];          /* onda periodica, para trocear */
static uint16_t para[PARA_N];               /* parallax de este frame       */
static uint8_t  atrib[2048];                /* atributos del mapa entero    */
static uint16_t bx[N_REBOTE];
static int8_t   vx[N_REBOTE], vy[N_REBOTE];

static uint8_t check_quit(void) {
    while (rom_uart_rx_ready()) {
        char c = rom_uart_getc();
        if (c == 'q' || c == 'Q') return 1;
    }
    return 0;
}

/* Pone la X (9 bits) de un sprite en el array, con el bit 8 en FLAGS. */
static void poner_x(vc_sprite_t *s, uint16_t x, uint8_t flags) {
    s->x_lo  = (uint8_t)x;
    s->flags = (uint8_t)(flags | ((x & 0x100) ? VC_SPR_XBIT8 : 0));
}

static void escena(void) {
    uint16_t i;

    vc_wait_ready();
    vc_wait_vblank();
    vc_clear_vram();
    vc_wait_setup();
    vc_set_raster(0xFF, 0xFF);
    vc_set_scroll_x(0);
    vc_set_scroll_y(0);

    vc_load_bg_pattern(T_FRANJAS, franjas_p0, franjas_p1);
    vc_load_spr_pattern(P_BOLA, bola_p0, bola_p1);

    /* Fondo: todo el mapa con franjas; paleta segun la fila (0-7) */
    vc_fill_tilemap(T_FRANJAS);
    for (i = 0; i < 2048; i++) atrib[i] = (uint8_t)((i >> 6) & 7);
    vc_copy_attr(atrib);
    /* Cabecera (filas 0-2): espacios y texto, paleta 0 */
    for (i = 0; i < 3; i++)
        vc_put_str_pal(0, (uint8_t)i, "                                        ", VC_BGPAL_0);
    vc_put_str_pal(1, 1, "TABLA LINEA + OAM SOMBRA + 16/LINEA", VC_BGPAL_0);
    vc_put_str_pal(30, 2, "'q' sale", VC_BGPAL_0);

    /* Onda periodica precalculada */
    for (i = 0; i < ONDA_N + 32; i++) onda[i] = seno32[i & 31];

    /* Tabla X: todo a 0 y activada (solo el eje X) */
    vc_line_scroll_fill(VC_LS_X, 0);
    vc_line_scroll_enable(VC_LS_X);

    /* Sombra: 16 en fila (misma linea) + 16 que rebotan (se rellena entera) */
    for (i = 0; i < VC_NUM_SPRITES; i++) {
        oam[i].tile = P_BOLA;
        oam[i].coll = VC_COLL_CENTER;
    }
    for (i = 0; i < 16; i++) {
        oam[i].y = FILA_Y;
        poner_x(&oam[i], (uint16_t)(12 + i * 19), VC_SPR_PAL((uint8_t)i));
    }
    for (i = 0; i < N_REBOTE; i++) {
        bx[i] = (uint16_t)(20 + i * 17);
        oam[16 + i].y = (uint8_t)(40 + (i * 23) % 120);   /* la Y vive en la sombra */
        vx[i] = (int8_t)((i & 1) ? 1 : -1) * (int8_t)(1 + (i % 3));
        vy[i] = (int8_t)((i & 2) ? 1 : -1) * (int8_t)(1 + (i % 2));
    }
}

int main(void) {
    uint8_t t = 0, k;
    uint16_t x;

    rom_uart_puts("\r\nPrueba raster: tabla por linea + OAM sombra + 16/linea. 'q' sale.\r\n");
    rom_uart_puts("1) El fondo ondula en el centro; abajo 4 franjas a 4 velocidades.\r\n");
    rom_uart_puts("2) 16 bolas rebotan (movidas en la OAM sombra, sin copia en RAM).\r\n");
    rom_uart_puts("3) Abajo, fila de 16 bolas en la misma linea: se ven las 16.\r\n");
    rom_uart_puts("   La cabecera de texto queda quieta.\r\n");

    escena();

    while (!check_quit()) {
        vc_wait_vblank();
        vc_line_scroll_load(VC_LS_X, ONDA_INI, ONDA_N, &onda[t & 31]);
        for (k = 0; k < PARA_N; k++)                        /* 4 velocidades */
            para[k] = (uint16_t)(t * (uint8_t)(1 + (k >> 4))) & 0x7FF;
        vc_line_scroll_load(VC_LS_X, PARA_INI, PARA_N, para);
        vc_wait_vblank_end();

        /* Mover las bolas en la sombra (se ve desde el proximo frame) */
        for (k = 0; k < N_REBOTE; k++) {
            x = (uint16_t)(bx[k] + vx[k]);
            if (x < 8 || x > 304) { vx[k] = (int8_t)-vx[k]; x = (uint16_t)(bx[k] + vx[k]); }
            bx[k] = x;
            oam[16 + k].y = (uint8_t)(oam[16 + k].y + vy[k]);   /* lee y escribe la sombra */
            if (oam[16 + k].y < 32 || oam[16 + k].y > 160) vy[k] = (int8_t)-vy[k];
            poner_x(&oam[16 + k], bx[k], VC_SPR_PAL(k));
        }
        vc_oam_commit();        /* 32 sprites: se ven desde el proximo frame */
        t++;
    }

    vc_line_scroll_enable(0);
    vc_wait_vblank();
    vc_clear_vram();
    rom_uart_puts("\r\nSaliendo al monitor...\r\n");
    return 0;
}
