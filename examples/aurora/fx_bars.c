/* fx_bars.c - Escena 2: barras de color, logo y scroller
 *
 * Barras "copper" sin tocar la paleta por linea: el mapa tiene 21 filas, una
 * por tono (3 barras x 7 tonos), y la tabla de scroll Y por linea elige, para
 * cada linea de pantalla, que fila del mapa se ve. Las barras se ordenan por
 * profundidad (la de delante tapa a las otras).
 * Arriba, el logo (filas 24-30 del mapa, con los tonos de las barras como
 * relieve) y una onda en la tabla X; abajo,
 * el scroller de letras-sprite. El fondo late con el envolvente de la bateria.
 */
#include <string.h>
#include "common.h"

#define BAR_TOP   64
#define BAR_END   184
#define ROW_VACIA 31          /* fila del mapa sin nada: se ve BG_COLOR */

#define col (attrbuf)          /* libre tras map_upload() */
static const uint8_t logo_pal[7] = { 0, 1, 2, 4, 5, 6, 7 };

static const char texto[] =
    "                     HOLA! ESTO ES AURORA, UNA DEMO PARA EL 6502 DE LA TANG NANO 9K ... "
    "LAS BARRAS NO USAN CAMBIOS DE PALETA: CADA LINEA DE PANTALLA ELIGE QUE LINEA DEL MAPA "
    "MOSTRAR CON LA TABLA DE SCROLL Y ... LAS LETRAS SON SPRITES AL DOBLE DE TAMANO ... "
    "LA MUSICA SALE DEL SID 6581 POR EL HDMI Y LOS LEDS BAILAN CON ELLA ...     ";

void bars_init(void) {
    uint8_t k, r, c, b, s;
    uint16_t L;

    map_clear();
    for (k = 0; k < 21; ++k) {
        b = k / 7; s = (uint8_t)(k % 7);
        memset(&mapbuf[k * 64], slot_tile(k), 64);
        memset(&attrbuf[k * 64], slot_pal(k), 64);
        pal(slot_entry(k), bars_rgb[b * 8 + s + 1]);
    }
    for (r = 0; r < 7; ++r)
        for (c = 0; c < 32; ++c)
            if (logo_bits[r * 4 + (c >> 3)] & (0x80 >> (c & 7))) {
                mapbuf[(24 + r) * 64 + 4 + c] = T_BEVEL;
                attrbuf[(24 + r) * 64 + 4 + c] = logo_pal[r];
            }
    map_upload();
    pal(15, 0x002);
    /* sprites del scroller: arco iris con brillo blanco */
    for (k = 0; k < 8; ++k) {
        pal(SPE(k, 1), rainbow[k * 2]);
        pal(SPE(k, 2), rainbow_d[k * 2]);
        pal(SPE(k, 3), 0xFFF);
    }
    /* tabla Y fija fuera de las barras */
    for (L = 0; L < 240; ++L) {
        if (L < 56) lsy[L] = 192;                          /* logo */
        else lsy[L] = (uint16_t)(ROW_VACIA * 8 - L);       /* vacio */
    }
    make_wave(4, 3);
    vc_line_scroll_fill(VC_LS_X, 0);
    vc_line_scroll_load(VC_LS_Y, 0, 240, lsy);
    vc_line_scroll_enable(VC_LS_X | VC_LS_Y);
    scroller_start(texto, 20);
}

void bars_frame(void) {
    static uint8_t b, i, j, k, sh, L, c, orden[3];
    static int8_t z[3];
    static int16_t cen;
    static uint16_t *p;

    /* profundidad y orden (de atras hacia delante) */
    for (b = 0; b < 3; ++b) {
        z[b] = sin256[(uint8_t)((st << 1) + b * 85 + 64)];
        orden[b] = b;
    }
    for (i = 0; i < 2; ++i)
        for (j = 0; j < 2 - i; ++j)
            if (z[orden[j]] > z[orden[j + 1]]) {
                k = orden[j]; orden[j] = orden[j + 1]; orden[j + 1] = k;
            }

    memset(&col[BAR_TOP], 255, BAR_END - BAR_TOP);
    for (i = 0; i < 3; ++i) {
        b = orden[i];
        cen = 124 + ((int16_t)sin256[(uint8_t)((st << 1) + b * 85)] * 7 >> 4);
        cen -= 6;
        k = (uint8_t)(b * 7);
        for (j = 0; j < 13; ++j, ++cen) {
            if (cen < BAR_TOP || cen >= BAR_END) continue;
            sh = (uint8_t)(j < 6 ? j : 12 - j);
            col[(uint8_t)cen] = (uint8_t)(k + sh);
        }
    }
    /* linea L muestra la linea del mapa 8*fila: scroll = 8*fila - L */
    p = &lsy[BAR_TOP];
    for (L = BAR_TOP; L < BAR_END; ++L, ++p) {
        c = col[L];
        *p = (c == 255) ? (uint16_t)(ROW_VACIA * 8 - L) : (uint16_t)(((uint16_t)c << 3) - L);
    }
    vc_line_scroll_load(VC_LS_Y, BAR_TOP, BAR_END - BAR_TOP, &lsy[BAR_TOP]);
    vc_line_scroll_load(VC_LS_X, 0, 56, &wave[(uint8_t)(st << 1)]);

    /* el fondo late con la bateria (envolvente de la voz 3) */
    pal(15, (uint16_t)(0x002 + ((*(volatile uint8_t *)0xD41C) >> 6) * 0x101));

    scroller_step(0, 196, 2);
    vc_oam_commit();
}
