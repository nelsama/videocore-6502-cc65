/* fx_twist.c - Escena 6: twister sobre el agua (se ejecuta desde la PSRAM)
 *
 * Una columna de seccion cuadrada, con caras naranjas y azules, que gira, se
 * retuerce y ondula; abajo, el agua la refleja al reves y con ondas.
 *
 * - El mapa tiene 128 "rebanadas" de la columna, una por linea, cada una
 *   girada 1,4 grados mas (tools/gen_twister.py, 136 tiles en TWIST.DAT). La
 *   tabla de scroll Y por linea elige que rebanada ve cada linea de pantalla
 *   y la tabla X la mueve de lado: la CPU solo escribe 2 x 240 entradas.
 * - El reflejo lee las mismas rebanadas en orden inverso. En la linea de la
 *   orilla, la IRQ de linea cambia las 7 paletas y el fondo por tonos de agua.
 *
 * Este archivo y twist.s van en la ventana de PSRAM ($E000, segmentos OVL*):
 * no gastan RAM del programa. AURORA.OVL (este codigo + TWIST.DAT) se copia
 * de la SD a la PSRAM al arrancar la demo (main.c).
 */
#include <string.h>
#include "common.h"
#include "psram.h"

#pragma code-name   (push, "OVLCODE")
#pragma rodata-name (push, "OVLRODATA")
#pragma data-name   (push, "OVLDATA")
#pragma bss-name    (push, "OVLBSS")

#define W 172                              /* orilla (igual que en twist.s) */

extern uint16_t tw_a0, tw_k, tw_bx;
extern uint8_t  tw_p1, tw_p2, tw_p3, tw_p4;
extern int8_t   tw_xwl[256], tw_xwh[256], tw_tb[256], tw_rp[256], tw_rxl[256], tw_rxh[256];
extern uint16_t tw_pal[22], tw_wpal[22];
void tw_lines(void);
void tw_irq(void);
void tw_pal_load(const uint16_t *p);

static const char texto[] =
    "                     ESTA ESCENA SE EJECUTA DESDE LA PSRAM: SU CODIGO Y SUS TILES "
    "VIENEN DE AURORA.OVL Y CORREN EN LA VENTANA DE $E000 ... EL TWISTER SON 128 REBANADAS "
    "DE UNA LINEA Y LA TABLA Y ELIGE CUAL VE CADA LINEA DE LA PANTALLA ... EL AGUA LAS LEE "
    "AL REVES Y LA IRQ DE LINEA LE CAMBIA LAS PALETAS ...     ";

/* firma al principio del overlay ($E000): main.c la compara con las
 * direcciones que tiene de esta compilacion */
#pragma rodata-name (push, "OVLSIG")
void (*const ovl_firma[2])(void) = { twist_init, twist_frame };
#pragma rodata-name (pop)

/* lee n bytes (1-256; 0 = 256) del puerto de la PSRAM: sin la biblioteca,
 * para que su codigo no ocupe RAM del programa */
static void lee(uint8_t *d, uint8_t n) {
    do { *d++ = PS_DATA; } while (--n);
}

void twist_init(void) {
    static uint8_t h[16];
    static uint16_t i, nt;
    static uint8_t r, c, rows, w, np;
    static int16_t v;

    PS_PTR_L = (uint16_t)(OVL_DIR + 4096);   /* TWIST.DAT, tras los 4 KB de codigo */
    PS_PTR_H = (uint8_t)((OVL_DIR + 4096) >> 16);
    lee(h, 16);
    w = h[5]; rows = h[6]; np = h[7];
    nt = h[8] | ((uint16_t)h[9] << 8);
    lee((uint8_t *)tw_pal, np * 6);
    lee((uint8_t *)tw_wpal, np * 6);
    tw_pal[21] = 0x102;                      /* cielo */
    tw_wpal[21] = 0x025;                     /* agua  */
    for (i = 0; i < nt; ++i) {
        lee(h, 16);
        if (i < 128) vc_load_bg_pattern((uint8_t)(128 + i), h, h + 8);
        else         vc_load_bg_pattern_bank(1, (uint8_t)(i - 128), h, h + 8);
        if ((i & 31) == 0) sync_music();
    }
    map_clear();
    for (r = 0; r < rows; ++r)
        for (c = 0; c < w; ++c) {
            lee(h, 2);
            mapbuf[r * 64 + c] = h[0];
            attrbuf[r * 64 + c] = h[1];
        }
    map_upload();

    for (i = 0; i < 256; ++i) {
        v = -((int16_t)sin256[i] * 26 >> 7);              /* onda X: +-26 px */
        tw_xwl[i] = (int8_t)v; tw_xwh[i] = v < 0 ? -1 : 0;
        tw_tb[i] = (int8_t)((int16_t)sin256[i] * 10 >> 7);  /* curva: +-10 rebanadas */
        tw_rp[i] = (int8_t)(sin256[i] >> 6);               /* agua: +-2 lineas */
        v = sin256[i] >> 5;                                /* agua: +-4 px */
        tw_rxl[i] = (int8_t)v; tw_rxh[i] = v < 0 ? -1 : 0;
    }
    for (c = 0; c < 8; ++c) {                /* letras: arco iris con brillo */
        pal(SPE(c, 1), rainbow[c * 2]);
        pal(SPE(c, 2), rainbow_d[c * 2]);
        pal(SPE(c, 3), 0xFFF);
    }
    scroller_start(texto, 10);
    tw_pal_load(tw_pal);
    tw_a0 = 0; tw_k = 0;
    tw_bx = (uint16_t)(52 - 160);
    tw_lines();
    vc_line_scroll_enable(VC_LS_X | VC_LS_Y);
    vc_irq_line(W, tw_irq);
}

void twist_frame(void) {
    static int16_t g;
    tw_pal_load(tw_pal);                     /* colores de arriba (VBLANK) */
    tw_a0 = st * 400;                        /* gira ~2,2 grados por frame */
    /* giro por linea: empieza recto y va y viene (+-1,5 rebanadas) */
    tw_k = (uint16_t)((int16_t)sin256[(uint8_t)(st >> 2)] * 3);
    tw_p1 = (uint8_t)(st * 3);
    tw_p2 = (uint8_t)(st << 1);
    tw_p3 = (uint8_t)(st << 2);
    tw_p4 = (uint8_t)(st * 5);
    g = (int16_t)sin256[(uint8_t)((st >> 1) + 64)] * 44 >> 7;   /* va y viene */
    tw_bx = (uint16_t)(52 - 160 - g);
    tw_lines();
    scroller_step(0, 14, 2);
    vc_oam_commit();
}
