/* fx_plasma.c - Escena 3: plasma liquido a pantalla completa
 *
 * Cada celda del mapa (64x32) es un tile solido de una de las 23 ranuras de
 * color (8 paletas x 3 colores, menos BG_COLOR), elegida por una suma de
 * senos. Lo que se mueve es la paleta: los 23 colores recorren un degradado
 * ciclico de 48 tonos. Las tablas de scroll X e Y por linea, a la vez y con
 * fases distintas, ondulan la imagen como si fuera liquido.
 * Las dos tablas se cargan directamente desde una onda precalculada: no se
 * calcula nada por linea en cada frame.
 */
#include "common.h"

#define wy ((uint16_t *)attrbuf)     /* 1 KB, libre tras map_upload() */
static uint8_t entrada[N_SLOTS];

static const char texto[] =
    "                     PLASMA: 23 COLORES QUE GIRAN EN 8 PALETAS ... "
    "Y LAS TABLAS DE SCROLL X E Y POR LINEA ONDULANDO A LA VEZ ...     ";

void plasma_init(void) {
    uint8_t cx, cy, k;
    int16_t v;
    uint16_t c, i;

    for (k = 0; k < N_SLOTS; ++k) entrada[k] = slot_entry(k);
    for (cy = 0; cy < 32; ++cy) {
        for (cx = 0; cx < 64; ++cx) {
            v = sin256[(uint8_t)(cx * 10)] + sin256[(uint8_t)(cy * 14)]
              + sin256[(uint8_t)((cx + cy) * 7 + 40)];
            k = (uint8_t)((v + 384) >> 5);
            if (k > N_SLOTS - 1) k = N_SLOTS - 1;
            c = (uint16_t)cy * 64 + cx;
            mapbuf[c] = slot_tile(k);
            attrbuf[c] = slot_pal(k);
        }
        sync_music();
    }
    map_upload();
    for (k = 0; k < 8; ++k) {
        pal(SPE(k, 1), 0xFFF);
        pal(SPE(k, 2), 0x000);
        pal(SPE(k, 3), rainbow[k * 2]);
    }
    make_wave(4, 2);                                    /* X: +-7 px */
    for (i = 0; i < 256; ++i) {                         /* Y: +-3 px, 3 ondas */
        wy[i] = (uint16_t)(sin256[(uint8_t)(i * 3)] >> 5) & 0x7FF;
        wy[i + 256] = wy[i];
    }
    vc_line_scroll_enable(VC_LS_X | VC_LS_Y);
    scroller_start(texto, 12);
}

void plasma_frame(void) {
    uint8_t k, idx;

    idx = (uint8_t)(st % 48);
    for (k = 0; k < N_SLOTS; ++k) {
        PAL_PTR = entrada[k];
        PAL_LO = (uint8_t)plasma_rgb[idx];
        PAL_HI = (uint8_t)(plasma_rgb[idx] >> 8);
        idx += 2;
        if (idx >= 48) idx -= 48;
    }
    vc_line_scroll_load(VC_LS_X, 0, 240, &wave[(uint8_t)(st << 1)]);
    vc_line_scroll_load(VC_LS_Y, 0, 240, &wy[(uint8_t)(st * 3)]);
    scroller_step(0, 210, 3);
    vc_oam_commit();
}
