/* fx_swarm.c - Escena 4: 96 sprites en pantalla (el core tiene 48)
 *
 * Dos enjambres de 48 bolas en curvas de Lissajous. El de arriba (lineas
 * 13-107) esta en la OAM sombra; en la linea 116 la IRQ de linea (mux.s)
 * reescribe los 48 sprites con el enjambre de abajo (lineas 139-233). Al
 * empezar el VBLANK el core vuelve a copiar la sombra y todo se repite.
 * Los pasos de fase en Y (11 arriba, 13 abajo) dejan como mucho 12 bolas por
 * linea, lejos del limite de 16. Con el core de 32 sprites se ven 64.
 *
 * El fondo es una rejilla en tres bandas de raster: la de arriba se desplaza
 * a la izquierda, la de abajo a la derecha y la del medio (el texto) queda
 * quieta.
 */
#include <string.h>
#include "common.h"

#define NS VC_NUM_SPRITES          /* 48 */
extern uint8_t lowtab[NS * 4];
extern void mux_hook(void);

/* tablas en attrbuf, libre tras map_upload() */
#define tx_lo (attrbuf)           /* X (8 bits bajos)          */
#define tx_f  (attrbuf + 256)     /* VC_SPR_XBIT8 si X >= 256  */
#define ty    (attrbuf + 512)
#define lowwork (attrbuf + 768)   /* NS * 4 = 192 bytes */

void swarm_init(void) {
    uint16_t i;
    int16_t x;
    uint8_t k;

    map_clear();
    memset(mapbuf, T_GRID, 2048);
    memset(attrbuf, 2, 2048);
    memset(&mapbuf[14 * 64], 0, 128);
    text_center(14, "96 SPRITES A LA VEZ", 0);
    text_center(15, "MULTIPLEXADOS CON LA IRQ DE LINEA", 1);
    map_upload();
    pal(15, 0x103);
    pal(BGE(2, 1), 0x427);
    pal(BGE(0, 3), 0xFFF);
    pal(BGE(1, 3), 0xFD4);
    for (k = 0; k < 8; ++k) {
        pal(SPE(k, 1), rainbow[k * 2]);
        pal(SPE(k, 2), rainbow_d[k * 2]);
        pal(SPE(k, 3), 0xFFF);
    }
    for (i = 0; i < 256; ++i) {
        x = 152 + ((int16_t)sin256[i] * 35 >> 5);       /* 14..290 */
        tx_lo[i] = (uint8_t)x;
        tx_f[i] = (x & 0x100) ? VC_SPR_XBIT8 : 0;
        ty[i] = (uint8_t)(56 + ((int16_t)sin256[i] * 11 >> 5));   /* 13..99 */
    }
    for (k = 0; k < NS; ++k) {
        SPR[k].tile = P_BALL;
        SPR[k].coll = VC_COLL_CENTER;
    }
    memset(lowwork, 0, NS * 4);
    for (k = 0; k < NS; ++k) lowwork[k * 4 + 1] = VC_SPR_DISABLED;
    memcpy(lowtab, lowwork, NS * 4);
    vc_set_raster(111, 127);
    vc_irq_line(116, mux_hook);
}

void swarm_frame(void) {
    static uint8_t i, a1, b1, a2, b2;
    static uint8_t *w;
    static vc_sprite_t *s;

    /* la mitad de abajo calculada el frame anterior (antes de la linea 116) */
    memcpy(lowtab, lowwork, NS * 4);

    a1 = (uint8_t)(st << 1);
    b1 = (uint8_t)(st * 3);
    a2 = (uint8_t)(st * 3 + 128);
    b2 = (uint8_t)(st << 1);
    s = SPR;
    w = lowwork;
    for (i = 0; i < NS; ++i, ++s, w += 4) {
        s->x_lo = tx_lo[a1];
        s->y = ty[b1];
        s->flags = (uint8_t)(tx_f[a1] | VC_SPR_PAL(i & 7));
        w[0] = tx_lo[a2];
        w[1] = (uint8_t)(ty[b2] + 126);
        w[2] = P_BALL;
        w[3] = (uint8_t)(tx_f[a2] | VC_SPR_PAL((i + 4) & 7));
        a1 += 5; b1 += 11; a2 += 5; b2 += 13;
    }
    vc_oam_commit();

    vc_set_band2_scroll(st & 2047, 0);
    vc_set_band3_scroll((uint16_t)(-st) & 2047, 0);
}
