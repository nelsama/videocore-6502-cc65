/* ============================================================================
 * AURORA - demo para el computador 6502 de la Tang Nano 9K
 * ============================================================================
 * Siete escenas encadenadas con musica SID de principio a fin:
 *   0 arranque al estilo C64      4 96 sprites (multiplexado por IRQ de linea)
 *   1 estrellas + logo "6502"     5 cubo 3D (mul/div por hardware, colisiones)
 *   2 barras de color + scroller  6 twister sobre el agua (PSRAM)
 *   3 plasma                      7 creditos
 * 'q' por la UART sale en cualquier momento. Necesita el core con fundido
 * (Fase 24) y el monitor v3.6.0 o posterior (IRQ por el vector en RAM).
 * ============================================================================ */
#include <stdint.h>
#include <string.h>
#include "common.h"
#include "music.h"
#include "romapi.h"
#include "psram.h"

uint8_t  mapbuf[2048];
uint8_t  attrbuf[2048];
uint16_t lsy[240];
uint16_t wave[512];
uint16_t st;
uint8_t  fade_libre;

static uint8_t mframe;
static uint8_t quit;
static uint8_t ovl_ok;              /* 1 = escena 6 cargada en la PSRAM */

/* ---------------------------------------------------------------- overlay */
/* AURORA.OVL de la SD a la PSRAM con la ROM API ps_load (monitor v3.7.0) y la
 * ventana $E000 en ese banco. Sin core con bancos, sin ese monitor o sin el
 * archivo (o si es de otra compilacion), la escena 6 se salta. */
static ps_load_t ovl_pl = { "AURORA.OVL", 0, 0, OVL_DIR, 0 };
extern void (*const ovl_firma[2])(void);    /* fx_twist.c, en $E000 */

static void ovl_load(void) {
    PS_PTR_L = 0x5AA5;
    if (PS_PTR_L != 0x5AA5 || !rom_has_ps_load() || rom_ps_load(&ovl_pl)) return;
    PS_WIN = OVL_BANCO;                     /* ventana $E000 */
    if (ovl_firma[0] == twist_init && ovl_firma[1] == twist_frame) {
        ovl_ok = 1;
        rom_uart_puts("Escena 6 (AURORA.OVL) en la PSRAM\r\n");
    }
}

/* ---------------------------------------------------------------- musica */
/* La musica avanza un paso por cada VBLANK que cuenta la IRQ: si una escena
 * tarda mas de un frame (o una inicializacion larga), se pone al dia. */
void sync_music(void) {
    while (mframe != vc_frames) {
        music_tick();
        ++mframe;
    }
}

/* ---------------------------------------------------------------- ayudas */
void pal(uint8_t entrada, uint16_t rgb) {
    PAL_PTR = entrada;
    PAL_LO = (uint8_t)rgb;
    PAL_HI = (uint8_t)(rgb >> 8);
}

void map_clear(void) {
    memset(mapbuf, 0, sizeof(mapbuf));
    memset(attrbuf, 0, sizeof(attrbuf));
}

void map_upload(void) {
    vc_copy_tilemap(mapbuf);
    sync_music();
    vc_copy_attr(attrbuf);
    sync_music();
}

void sprites_off(void) {
    uint8_t i;
    for (i = 0; i < VC_NUM_SPRITES; ++i) {
        SPR[i].y = VC_SPR_DISABLED;
        SPR[i].x_lo = 0;
        SPR[i].flags = 0;
        SPR[i].coll = VC_COLL_CENTER;
    }
    vc_oam_commit();
}

/* wave[i] = seno de periodo 256 / freq, desplazado a la derecha amp_shift
 * (valor de 11 bits con signo envuelto), duplicado para leer 256 + 240
 * entradas seguidas desde cualquier fase. */
void make_wave(uint8_t amp_shift, uint8_t freq) {
    uint16_t i;
    int16_t v;
    for (i = 0; i < 256; ++i) {
        v = sin256[(uint8_t)(i * freq)] >> amp_shift;
        wave[i] = (uint16_t)v & 0x7FF;
        wave[i + 256] = wave[i];
    }
}

void text(uint8_t col, uint8_t row, const char *s, uint8_t paleta) {
    uint16_t c = (uint16_t)row * 64 + col;
    while (*s) {
        mapbuf[c] = (uint8_t)*s++;
        attrbuf[c] = paleta;
        ++c;
    }
}

void text_center(uint8_t row, const char *s, uint8_t paleta) {
    text((uint8_t)((40 - strlen(s)) / 2), row, s, paleta);
}

void spr_put(uint8_t n, int16_t x, uint8_t y, uint8_t tile, uint8_t flags) {
    vc_sprite_t *s = &SPR[n];
    if (x < 0 || x > 319) { s->y = VC_SPR_DISABLED; return; }
    s->x_lo = (uint8_t)x;
    s->y = y;
    s->tile = tile;
    s->flags = (uint8_t)(flags | ((x & 0x100) ? VC_SPR_XBIT8 : 0));
}

/* Ranuras de color: las 24 entradas color 1-3 de las 8 paletas de fondo,
 * menos la 15 (paleta 3, color 3), que es BG_COLOR. k = 0..22. */
uint8_t slot_tile(uint8_t k) {
    if (k >= 11) ++k;
    return (uint8_t)(T_C1 + k % 3);
}
uint8_t slot_pal(uint8_t k) {
    if (k >= 11) ++k;
    return (uint8_t)(k / 3);
}
uint8_t slot_entry(uint8_t k) {
    uint8_t p, c;
    if (k >= 11) ++k;
    p = (uint8_t)(k / 3);
    c = (uint8_t)(k % 3 + 1);
    return BGE(p, c);
}

static uint16_t semilla = 0xACE1;
uint8_t rnd8(void) {
    semilla ^= semilla << 7;
    semilla ^= semilla >> 9;
    semilla ^= semilla << 8;
    return (uint8_t)semilla;
}

/* ---------------------------------------------------------------- scroller */
static const char *scr_txt;
static uint16_t scr_len, scr_pos;
static int8_t scr_y[256];             /* onda ya escalada a la amplitud */

void scroller_start(const char *texto, uint8_t amp) {
    uint16_t i;
    scr_txt = texto;
    scr_len = strlen(texto);
    scr_pos = 0;
    for (i = 0; i < 256; ++i)
        scr_y[i] = (int8_t)(((int16_t)sin256[i] * amp) >> 7);
}

/* 21 letras de 16 px (sprites 2x) desde el sprite 'primero', en onda */
void scroller_step(uint8_t primero, uint8_t ybase, uint8_t vel) {
    static uint8_t i, off, ch, fase, x, fl;
    static uint16_t idx;
    static vc_sprite_t *s;

    scr_pos += vel;
    if ((scr_pos >> 4) >= scr_len) scr_pos -= scr_len << 4;
    off = (uint8_t)(scr_pos & 15);
    idx = scr_pos >> 4;
    fase = (uint8_t)(st << 2);
    s = &SPR[primero];
    for (i = 0; i < 21; ++i, ++s) {
        ch = (uint8_t)scr_txt[idx];
        if (++idx == scr_len) idx = 0;
        /* x = i*16 - off: de -15 a 320; la primera letra sale por la izquierda */
        if (ch == ' ' || (i == 0 && off)) { s->y = VC_SPR_DISABLED; continue; }
        x = (uint8_t)((i << 4) - off);              /* 8 bits bajos */
        fl = (uint8_t)(VC_SPR_SCALE2X | VC_SPR_PAL(i & 7));
        if (i >= 16 && (i > 16 || off == 0)) fl |= VC_SPR_XBIT8;   /* x >= 256 */
        if (i == 20 && off == 0) { s->y = VC_SPR_DISABLED; continue; }   /* x = 320 */
        s->x_lo = x;
        s->y = (uint8_t)(ybase + scr_y[(uint8_t)(x + fase)]);
        s->tile = ch;
        s->flags = fl;
    }
}

/* ---------------------------------------------------------------- patrones */
static const uint8_t pz[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
static const uint8_t pf[8] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
/* relieve: fila 0 y columna 0 luz (3), fila 7 y columna 7 sombra (2), resto 1 */
static const uint8_t bev0[8] = { 0xFF, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0x80 };
static const uint8_t bev1[8] = { 0xFF, 0x81, 0x81, 0x81, 0x81, 0x81, 0x81, 0xFF };
static const uint8_t grid0[8] = { 0x80, 0, 0, 0, 0, 0, 0, 0 };
/* bola: contorno 2, cuerpo 1, brillo 3 */
static const uint8_t ball0[8] = { 0x00, 0x3C, 0x7E, 0x7E, 0x7E, 0x7E, 0x3C, 0x00 };
static const uint8_t ball1[8] = { 0x3C, 0x42, 0xB1, 0xA1, 0x81, 0x81, 0x42, 0x3C };
static const uint8_t dot0[8]  = { 0x00, 0x18, 0x3C, 0x7E, 0x7E, 0x3C, 0x18, 0x00 };
static const uint8_t dot1[8]  = { 0x00, 0x00, 0x18, 0x3C, 0x3C, 0x18, 0x00, 0x00 };

static void patterns(void) {
    uint8_t i, a[8];
    vc_load_bg_pattern(T_C1, pf, pz);
    vc_load_bg_pattern(T_C2, pz, pf);
    vc_load_bg_pattern(T_C3, pf, pf);
    vc_load_bg_pattern(T_BEVEL, bev0, bev1);
    vc_load_bg_pattern(T_GRID, grid0, pz);
    for (i = 0; i < 8; ++i) {               /* estrella en la fila i */
        memset(a, 0, 8);
        a[i] = (uint8_t)(0x80 >> ((i * 3) & 7));
        vc_load_bg_pattern((uint8_t)(T_STAR + i), a, a);
    }
    vc_load_spr_pattern(P_BALL, ball0, ball1);
    vc_load_spr_pattern(P_DOT, dot0, dot1);
    for (i = 0; i < 64; ++i)
        vc_load_spr_pattern((uint8_t)(0x20 + i), &font_p0[i * 8], &font_p1[i * 8]);
}

/* ---------------------------------------------------------------- escenas */
typedef struct {
    void (*init)(void);
    void (*frame)(void);
    uint16_t dur;
    uint8_t fx;           /* bit0: entra desde blanco, bit1: sale a blanco */
} scene_t;

static const scene_t scenes[] = {
    { intro_init,  intro_frame,  480, 2 },
    { stars_init,  stars_frame,  900, 1 },
    { bars_init,   bars_frame,  1200, 0 },
    { plasma_init, plasma_frame, 900, 0 },
    { swarm_init,  swarm_frame,  960, 0 },
    { cube_init,   cube_frame,  1020, 0 },
    { twist_init,  twist_frame, 1200, 0 },
    { end_init,    end_frame,    960, 0 },
};
#define N_SCENES (sizeof(scenes) / sizeof(scenes[0]))
#define FADE_T 16

static void check_quit(void) {
    while (rom_uart_rx_ready()) {
        char c = rom_uart_getc();
        if (c == 'q' || c == 'Q') quit = 1;
    }
}

/* deja el video en un estado neutro con la imagen ya fundida */
static void reset_video(void) {
    vc_irq_line(0, 0);
    vc_line_scroll_enable(0);
    vc_set_raster(0xFF, 0xFF);
    vc_set_scroll_x(0);
    vc_set_scroll_y(0);
    vc_set_band2_scroll(0, 0);
    vc_set_band3_scroll(0, 0);
    sprites_off();
    vc_wait_frame();
    sync_music();
    vc_clear_vram();
    vc_wait_setup();
    sync_music();
}

int main(void) {
    uint8_t i, n, lvl, blanco, maxn;
    uint16_t vueltas;
    const scene_t *sc;

    rom_uart_puts("\r\nAURORA - demo para Tang Nano 9K. 'q' sale.\r\n");
    if (!vc_rom_v2()) {             /* el video sale de la ROM (vcrom.lib) */
        rom_uart_puts("Necesita el monitor v3.9.0 (video en la ROM)\r\n");
        return 0;
    }
    vc_wait_ready();
    vc_fade(VC_FADE_MAX);
    vc_irq_install();
    vc_wait_frame();
    vc_wait_frame();
    vc_clear_vram();
    vc_wait_setup();
    patterns();
    cubo_load();                    /* CUBO.DAT de la SD, si esta */
    ovl_load();                     /* AURORA.OVL a la PSRAM, si esta */
    music_init();
    mframe = vc_frames;

    for (i = 0; i < N_SCENES && !quit; ++i) {
        sc = &scenes[i];
        if (sc->init == twist_init && !ovl_ok) continue;
        rom_uart_puts("- escena ");
        rom_uart_putc((char)('0' + i));
        rom_uart_puts("\r\n");
        /* fundido de entrada: desde negro o desde blanco */
        blanco = (sc->fx & 1) ? VC_FADE_WHITE : 0;
        vc_fade((uint8_t)(VC_FADE_MAX | blanco));
        reset_video();
        st = 0;
        fade_libre = 0;
        sc->init();
        sync_music();
        vc_wait_frame();
        sync_music();
        st = 0;
        maxn = 0;
        vueltas = 0;
        while (st < sc->dur && !quit) {
            n = vc_wait_frame();
            if (st > 2 && n > maxn) maxn = n;
            ++vueltas;
            sync_music();
            sc->frame();
            if (st < FADE_T) {
                lvl = (uint8_t)(FADE_T - 1 - st);
                blanco = (sc->fx & 1) ? VC_FADE_WHITE : 0;
                vc_fade((uint8_t)(lvl | blanco));
            } else if (st + FADE_T >= sc->dur) {
                lvl = (uint8_t)(st + FADE_T - sc->dur);
                if (lvl > 15) lvl = 15;
                blanco = (sc->fx & 2) ? VC_FADE_WHITE : 0;
                vc_fade((uint8_t)(lvl | blanco));
            } else if (vc_fade_level && !fade_libre) {
                vc_fade(0);
            }
            st += n;
            if ((st & 7) == 0) check_quit();
        }
        /* 1 = la escena nunca perdio un frame (60 por segundo) */
        rom_uart_puts("  frames por vuelta, maximo: ");
        rom_uart_putc((char)('0' + (maxn > 9 ? 9 : maxn)));
        rom_uart_puts(", frames por segundo: ");
        rom_uart_putc((char)('0' + (uint8_t)(vueltas * 6 / (st / 10)) / 10));
        rom_uart_putc((char)('0' + (uint8_t)(vueltas * 6 / (st / 10)) % 10));
        rom_uart_puts("\r\n");
    }

    /* salida */
    vc_fade(VC_FADE_MAX);
    vc_wait_frame();
    music_stop();
    vc_irq_remove();
    vc_line_scroll_enable(0);
    sprites_off();
    vc_wait_vblank_end();
    vc_wait_vblank();
    vc_clear_vram();
    vc_wait_setup();
    vc_fade(0);
    rom_uart_puts("Fin de AURORA. Volviendo al monitor...\r\n");
    return 0;
}
