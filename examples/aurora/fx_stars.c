/* fx_stars.c - Escena 1: campo de estrellas en parallax y logo "6502"
 *
 * Estrellas: cada linea logica tiene su propia velocidad en la tabla de
 * scroll X por linea, asi que cada estrella (un pixel en un tile) se mueve a
 * su ritmo, sin sprites y sin dibujar nada: solo se actualizan 240 scrolls.
 * El brillo depende de la velocidad (7 paletas, de gris oscuro a blanco).
 * El mapa repite sus 32 primeras columnas en las 32 siguientes para que el
 * scroll pueda envolver cada 256 pixeles.
 *
 * Logo: "6502" con la fuente ampliada 8x (cada pixel, un tile con relieve),
 * una paleta por fila que recorre el arco iris y una onda en la tabla X.
 */
#include <string.h>
#include "common.h"

/* en stars.s: posicion y velocidad 8.8 por linea, lineas fijas y su scroll */
extern uint8_t pos_lo[240], pos_hi[240], spd_lo[240], spd_hi[240];
extern uint8_t fija[240], fix_lo[240], fix_hi[240];

/* paletas de las 7 clases de velocidad (la 3 no: su color 3 es BG_COLOR) */
static const uint8_t cls_pal[7] = { 0, 1, 2, 4, 5, 6, 7 };
static const uint16_t cls_gris[7] = { 0x334, 0x556, 0x778, 0x99A, 0xBBC, 0xDDE, 0xFFF };

/* filas del mapa sin estrellas (fin = 255) */
static const uint8_t skip_s1[] = { 4, 5, 6, 7, 8, 9, 10, 13, 26, 255 };
static const uint8_t skip_s5[] = { 26, 27, 28, 255 };

static uint8_t skip_row(const uint8_t *lista, uint8_t r) {
    while (*lista != 255) if (*lista++ == r) return 1;
    return 0;
}

void starfield_build(uint8_t con_logo) {
    const uint8_t *skip = con_logo ? skip_s1 : skip_s5;
    uint16_t L, cell, s;
    uint8_t r, y, n, c, cls;

    for (cls = 0; cls < 7; ++cls) pal(BGE(cls_pal[cls], 3), cls_gris[cls]);
    for (L = 0; L < 240; ++L) {
        r = (uint8_t)(L >> 3);
        y = (uint8_t)(L & 7);
        pos_lo[L] = 0;
        pos_hi[L] = rnd8();
        s = 64 + (uint16_t)rnd8() * 3;          /* 0,25 .. 3,2 px por frame */
        spd_lo[L] = (uint8_t)s;
        spd_hi[L] = (uint8_t)(s >> 8);
        fix_lo[L] = fix_hi[L] = 0;
        fija[L] = skip_row(skip, r);
        if (fija[L]) continue;
        cls = (uint8_t)(s >> 7);
        for (n = 0; n < 2; ++n) {
            c = rnd8() & 31;
            cell = (uint16_t)r * 64 + c;
            if (mapbuf[cell]) continue;
            mapbuf[cell] = mapbuf[cell + 32] = (uint8_t)(T_STAR + y);
            attrbuf[cell] = attrbuf[cell + 32] = cls_pal[cls];
        }
    }
}

/* starfield_step() esta en stars.s: suma las velocidades y escribe la tabla X */

/* ---------------------------------------------------------------- escena 1 */
static const uint8_t logo_pal[7] = { 0, 1, 2, 4, 5, 6, 7 };

void stars_init(void) {
    uint8_t r, c;
    map_clear();
    pal(15, 0x001);
    starfield_build(1);
    for (r = 0; r < 7; ++r)
        for (c = 0; c < 32; ++c)
            if (logo_bits[r * 4 + (c >> 3)] & (0x80 >> (c & 7))) {
                mapbuf[(4 + r) * 64 + 4 + c] = T_BEVEL;
                attrbuf[(4 + r) * 64 + 4 + c] = logo_pal[r];
            }
    text_center(13, "TANG NANO 9K  -  VIDEOCORE 6502", 7);
    text_center(26, "AURORA . UNA DEMO EN 6502 REAL", 6);
    map_upload();
    make_wave(4, 2);
    vc_line_scroll_fill(VC_LS_X, 0);
    vc_line_scroll_enable(VC_LS_X);
}

void stars_frame(void) {
    static uint8_t r, i;
    static const uint16_t *w;
    w = &wave[(uint8_t)(st * 3)];                    /* logo en onda */
    for (r = 32; r < 32 + 56; ++r, ++w) {
        fix_lo[r] = (uint8_t)*w;
        fix_hi[r] = (uint8_t)(*w >> 8);
    }
    starfield_step();
    if ((st & 3) == 0) {
        for (r = 0; r < 7; ++r) {
            i = (uint8_t)((r + (st >> 2)) & 15);
            pal(BGE(logo_pal[r], 1), rainbow[i]);
            pal(BGE(logo_pal[r], 2), rainbow_d[i]);
        }
    }
}
