/* fx_intro.c - Escena 0: arranque al estilo Commodore 64
 * Pantalla azul con borde celeste, texto que aparece y se teclea, y el borde
 * que parpadea en colores mientras "carga". Termina con un destello a blanco.
 */
#include <string.h>
#include "common.h"

typedef struct { uint16_t t; uint8_t row; uint8_t vel; const char *s; } ev_t;

static const ev_t ev[] = {
    {   0,  3, 0, "**** TANG NANO 9K 6502 V3 ****" },
    {   0,  5, 0, " 32K RAM SYSTEM  30208 BYTES FREE" },
    {   0,  7, 0, "READY." },
    {  50,  8, 4, "LOAD\"AURORA\",8,1" },
    { 140, 10, 0, "SEARCHING FOR AURORA" },
    { 190, 11, 0, "LOADING" },
    { 330, 12, 0, "READY." },
    { 360, 13, 6, "RUN" },
};
#define N_EV (sizeof(ev) / sizeof(ev[0]))

static uint8_t prog[N_EV];
static uint8_t cur_col, cur_row, prev_col, prev_row;

/* colores de la paleta del C64, para el borde mientras carga */
static const uint16_t c64[16] = {
    0x000, 0xFFF, 0x833, 0x7CC, 0x839, 0x5A4, 0x327, 0xBC7,
    0x852, 0x540, 0xB66, 0x444, 0x777, 0x9E8, 0x65B, 0xAAA,
};

#define C64_BLUE  0x327
#define C64_LBLUE 0x65B

void intro_init(void) {
    uint8_t r, c;
    memset(prog, 0, sizeof(prog));
    map_clear();
    /* borde: 2 columnas y 2 filas de tiles solidos (color 2 de la paleta 0) */
    for (r = 0; r < 30; ++r)
        for (c = 0; c < 40; ++c)
            if (r < 2 || r >= 28 || c < 2 || c >= 38)
                mapbuf[r * 64 + c] = T_C2;
    map_upload();
    pal(15, C64_BLUE);                 /* BG_COLOR: el azul de la pantalla */
    pal(BGE(0, 2), C64_LBLUE);         /* borde */
    pal(BGE(0, 3), C64_LBLUE);         /* texto */
    cur_col = prev_col = 2; cur_row = prev_row = 8;
}

void intro_frame(void) {
    uint8_t i, k, len, quiere;
    const ev_t *e;

    vc_put_cell(prev_col, prev_row, 0);          /* quita el cursor anterior */
    for (i = 0; i < N_EV; ++i) {
        e = &ev[i];
        if (st < e->t) continue;
        len = (uint8_t)strlen(e->s);
        if (e->vel == 0) quiere = len;
        else {
            quiere = (uint8_t)((st - e->t) / e->vel + 1);
            if (quiere > len) quiere = len;
        }
        while (prog[i] < quiere) {
            k = prog[i]++;
            vc_put_cell((uint8_t)(2 + k), e->row, (uint8_t)e->s[k]);
            cur_col = (uint8_t)(3 + k);
            cur_row = e->row;
        }
        if (prog[i] == len && i + 1 < N_EV && st < ev[i + 1].t) {
            /* esperando el siguiente: el cursor va a la linea de abajo */
            cur_col = 2; cur_row = (uint8_t)(e->row + 1);
        }
    }
    /* cursor parpadeante (en una celda siempre vacia: tras lo tecleado) */
    if (st & 16) vc_put_cell(cur_col, cur_row, T_C3);
    prev_col = cur_col; prev_row = cur_row;

    /* borde de carga */
    if (st >= 200 && st < 330) pal(BGE(0, 2), c64[rnd8() & 15]);
    else pal(BGE(0, 2), C64_LBLUE);
}
