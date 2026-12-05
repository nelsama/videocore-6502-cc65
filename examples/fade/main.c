/* examples/fade - Prueba del fundido por hardware (registro $D825, Fase 24)
 *
 * Fondo de franjas con las 8 paletas, texto y 16 bolas que rebotan. En bucle:
 *   normal -> fundido a NEGRO -> negro -> vuelta -> normal
 *          -> fundido a BLANCO -> blanco -> vuelta
 * El fundido se hace con vc_fade(n) una vez por frame: las bolas siguen
 * moviendose mientras la imagen se oscurece (el juego no se para). Al salir
 * ('q') se usa vc_fade_out, que espera los frames por su cuenta.
 * Todo se ve a ojo; por la UART se anuncia cada fase.
 * Necesita el core con fundido (Fase 24): en uno anterior la imagen no cambia.
 */
#include <stdint.h>
#include "video.h"
#include "romapi.h"

#define T_FRANJAS   1
#define P_BOLA      3
#define N_BOLAS     16

static const uint8_t franjas_p0[8] = {0xC7,0xC7,0xC7,0xC7,0xC7,0xC7,0xC7,0xC7};
static const uint8_t franjas_p1[8] = {0x3F,0x3F,0x3F,0x3F,0x3F,0x3F,0x3F,0x3F};
static const uint8_t bola_p0[8] = {0x3C,0x7E,0xFF,0xFF,0xFF,0xFF,0x7E,0x3C};
static const uint8_t bola_p1[8] = {0x3C,0x42,0x81,0x81,0x81,0x81,0x42,0x3C};

#define oam VC_OAM_SHADOW
static uint8_t  atrib[2048];
static uint16_t bx[N_BOLAS];
static int8_t   vx[N_BOLAS], vy[N_BOLAS];

/* Fases: duracion en frames, frames por paso de fundido, destino, texto */
typedef struct { uint8_t frames; uint8_t paso; int8_t dir; uint8_t blanco; const char *txt; } fase_t;
static const fase_t fases[] = {
    { 90, 0,  0, 0, "normal" },
    { 30, 2,  1, 0, "fundido a NEGRO (15 pasos, 2 frames por paso)" },
    { 40, 0,  0, 0, "negro" },
    { 30, 2, -1, 0, "vuelta desde negro" },
    { 60, 0,  0, 0, "normal" },
    { 15, 1,  1, 1, "fundido a BLANCO (1 frame por paso)" },
    { 40, 0,  0, 1, "blanco" },
    { 15, 1, -1, 1, "vuelta desde blanco" },
};
#define N_FASES (sizeof(fases) / sizeof(fases[0]))

static uint8_t check_quit(void) {
    while (rom_uart_rx_ready()) {
        char c = rom_uart_getc();
        if (c == 'q' || c == 'Q') return 1;
    }
    return 0;
}

static void poner_x(vc_sprite_t *s, uint16_t x, uint8_t flags) {
    s->x_lo  = (uint8_t)x;
    s->flags = (uint8_t)(flags | ((x & 0x100) ? VC_SPR_XBIT8 : 0));
}

static void escena(void) {
    uint16_t i;
    vc_wait_ready();
    vc_fade(0);
    vc_wait_vblank();
    vc_clear_vram();
    vc_wait_setup();
    vc_set_raster(0xFF, 0xFF);
    vc_set_scroll_x(0);
    vc_set_scroll_y(0);
    vc_load_bg_pattern(T_FRANJAS, franjas_p0, franjas_p1);
    vc_load_spr_pattern(P_BOLA, bola_p0, bola_p1);
    vc_fill_tilemap(T_FRANJAS);
    for (i = 0; i < 2048; i++) atrib[i] = (uint8_t)((i >> 7) & 7);   /* 2 filas por paleta */
    vc_copy_attr(atrib);
    for (i = 0; i < 3; i++)
        vc_put_str_pal(0, (uint8_t)i, "                                        ", VC_BGPAL_0);
    vc_put_str_pal(1, 1, "FUNDIDO POR HARDWARE ($D825)", VC_BGPAL_0);
    vc_put_str_pal(30, 2, "'q' sale", VC_BGPAL_0);
    for (i = 0; i < VC_NUM_SPRITES; i++) {
        oam[i].y = 248;
        oam[i].tile = P_BOLA;
        oam[i].coll = VC_COLL_CENTER;
        poner_x(&oam[i], 0, 0);
    }
    for (i = 0; i < N_BOLAS; i++) {
        bx[i] = (uint16_t)(20 + i * 17);
        oam[i].y = (uint8_t)(40 + (i * 23) % 150);
        vx[i] = (int8_t)((i & 1) ? 1 : -1) * (int8_t)(1 + (i % 3));
        vy[i] = (int8_t)((i & 2) ? 1 : -1) * (int8_t)(1 + (i % 2));
    }
    vc_oam_commit();
}

static void mover(void) {
    uint8_t k;
    uint16_t x;
    for (k = 0; k < N_BOLAS; k++) {
        x = (uint16_t)(bx[k] + vx[k]);
        if (x < 4 || x > 308) vx[k] = (int8_t)-vx[k];
        else bx[k] = x;
        oam[k].y = (uint8_t)(oam[k].y + vy[k]);
        if (oam[k].y < 32 || oam[k].y > 220) vy[k] = (int8_t)-vy[k];
        poner_x(&oam[k], bx[k], VC_SPR_PAL(k));
    }
    vc_oam_commit();
}

int main(void) {
    uint8_t f = 0, t = 0, nivel = 0;
    const fase_t *p;

    rom_uart_puts("\r\nPrueba de fundido ($D825). 'q' sale.\r\n"
                  "Las bolas siguen moviendose durante el fundido.\r\n");
    escena();
    p = &fases[0];
    rom_uart_puts("- "); rom_uart_puts(p->txt); rom_uart_puts("\r\n");

    while (!check_quit()) {
        vc_wait_vblank();
        /* fundido: un paso cada p->paso frames, hacia 15 (dir 1) o 0 (dir -1) */
        if (p->paso && (t % p->paso) == 0) {
            if (p->dir > 0 && nivel < VC_FADE_MAX) nivel++;
            if (p->dir < 0 && nivel > 0) nivel--;
            vc_fade((uint8_t)(nivel | (p->blanco ? VC_FADE_WHITE : 0)));
        }
        mover();
        vc_wait_vblank_end();
        if (++t >= p->frames) {
            t = 0;
            if (++f >= N_FASES) f = 0;
            p = &fases[f];
            rom_uart_puts("- "); rom_uart_puts(p->txt); rom_uart_puts("\r\n");
        }
    }

    rom_uart_puts("\r\nSaliendo: fundido a negro con vc_fade_out(2)...\r\n");
    vc_fade_in(1);                      /* vuelve a la imagen normal (desde negro o blanco) */
    vc_fade(0);                         /* y de ahi a negro */
    vc_fade_out(2);
    vc_clear_vram();
    vc_fade(0);
    rom_uart_puts("Saliendo al monitor...\r\n");
    return 0;
}
