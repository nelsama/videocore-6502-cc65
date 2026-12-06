/* fx_swarm.c - Escena 4: 64 sprites en pantalla (el core tiene 32)
 *
 * Dos enjambres de 32 bolas en curvas de Lissajous. El de arriba (lineas
 * 13-107) esta en la OAM sombra; en la linea 116 la IRQ de linea (mux.s)
 * reescribe los 32 sprites con el enjambre de abajo (lineas 139-233). Al
 * empezar el VBLANK el core vuelve a copiar la sombra y todo se repite.
 *
 * El fondo es una rejilla en tres bandas de raster: la de arriba se desplaza
 * a la izquierda, la de abajo a la derecha y la del medio (el texto) queda
 * quieta.
 */
#include <string.h>
#include "common.h"

extern uint8_t lowtab[128];
extern void mux_hook(void);

static uint8_t lowwork[128];
/* tablas en attrbuf, libre tras map_upload() */
#define tx_lo (attrbuf)           /* X (8 bits bajos)          */
#define tx_f  (attrbuf + 256)     /* VC_SPR_XBIT8 si X >= 256  */
#define ty    (attrbuf + 512)

void swarm_init(void) {
    uint16_t i;
    int16_t x;
    uint8_t k;

    map_clear();
    memset(mapbuf, T_GRID, 2048);
    memset(attrbuf, 2, 2048);
    memset(&mapbuf[14 * 64], 0, 128);
    text_center(14, "64 SPRITES A LA VEZ", 0);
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
    for (k = 0; k < 32; ++k) {
        SPR[k].tile = P_BALL;
        SPR[k].coll = VC_COLL_CENTER;
    }
    memset(lowwork, 0, sizeof(lowwork));
    for (k = 0; k < 32; ++k) lowwork[k * 4 + 1] = VC_SPR_DISABLED;
    memcpy(lowtab, lowwork, sizeof(lowwork));
    vc_set_raster(111, 127);
    vc_irq_line(116, mux_hook);
}

void swarm_frame(void) {
    static uint8_t i, a1, b1, a2, b2;
    static uint8_t *w;
    static vc_sprite_t *s;

    /* la mitad de abajo calculada el frame anterior (antes de la linea 116) */
    memcpy(lowtab, lowwork, sizeof(lowwork));

    a1 = (uint8_t)(st << 1);
    b1 = (uint8_t)(st * 3);
    a2 = (uint8_t)(st * 3 + 128);
    b2 = (uint8_t)(st << 1);
    s = SPR;
    w = lowwork;
    for (i = 0; i < 32; ++i, ++s, w += 4) {
        s->x_lo = tx_lo[a1];
        s->y = ty[b1];
        s->flags = (uint8_t)(tx_f[a1] | VC_SPR_PAL(i & 7));
        w[0] = tx_lo[a2];
        w[1] = (uint8_t)(ty[b2] + 126);
        w[2] = P_BALL;
        w[3] = (uint8_t)(tx_f[a2] | VC_SPR_PAL((i + 4) & 7));
        a1 += 8; b1 += 11; a2 += 8; b2 += 13;
    }
    vc_oam_commit();

    vc_set_band2_scroll(st & 2047, 0);
    vc_set_band3_scroll((uint16_t)(-st) & 2047, 0);
}
