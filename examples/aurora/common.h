/* common.h - Definiciones compartidas de AURORA */
#ifndef COMMON_H
#define COMMON_H
#include <stdint.h>
#include "video.h"
#include "data.h"

/* vcrom.lib (puente del monitor): 1 si la ROM tiene la tabla de video "V2" */
uint8_t vc_rom_v2(void);

/* ---- patrones de fondo (>= 8: el SETUP borra los tiles 0-7) ---- */
#define T_C1      8      /* solido color 1 */
#define T_C2      9      /* solido color 2 */
#define T_C3      10     /* solido color 3 */
#define T_BEVEL   11     /* bloque con relieve: luz 3, cuerpo 1, sombra 2 */
#define T_GRID    12     /* punto de rejilla (color 1) */
#define T_STAR    16     /* 16..23: estrella en la fila 0..7 (color 3) */

/* ---- patrones de sprite (>= 3: el SETUP borra los 0-2) ---- */
#define P_BALL    4
#define P_DOT     5
/* letras: patron = codigo ASCII ($20-$5F) */

/* ---- registros directos ---- */
#define PAL_PTR   (*(volatile uint8_t *)0xD813)
#define PAL_LO    (*(volatile uint8_t *)0xD814)
#define PAL_HI    (*(volatile uint8_t *)0xD815)

/* entrada de paleta de fondo p (0-7), color c (0-3) */
#define BGE(p, c) ((uint8_t)(((p) < 4) ? ((p) * 4 + (c)) : (32 + ((p) - 4) * 4 + (c))))
/* entrada de paleta de sprite p (0-7), color c (1-3) */
#define SPE(p, c) ((uint8_t)(((p) < 4) ? (16 + (p) * 4 + (c)) : (48 + ((p) - 4) * 4 + (c))))

#define SPR       VC_OAM_SHADOW

/* ---- estado comun ---- */
extern uint8_t  mapbuf[2048];
extern uint8_t  attrbuf[2048];     /* tras map_upload() sirven de memoria de trabajo */
extern uint16_t lsy[240];
extern uint16_t wave[512];          /* onda periodica para cargar por puntero */
extern uint16_t st;                 /* frames desde el inicio de la escena   */
extern uint8_t  fade_libre;         /* 1 = la escena controla el fundido     */
void  cubo_load(void);              /* fx_cube.c: patrones de CUBO.DAT       */

/* AURORA.OVL en la PSRAM: 4 KB de codigo (ventana $E000) y luego TWIST.DAT */
#define OVL_DIR   0x080000UL        /* banco 128                             */
#define OVL_BANCO 128

void  sync_music(void);
void  pal(uint8_t entrada, uint16_t rgb);
void  map_clear(void);
void  map_upload(void);
void  sprites_off(void);
void  make_wave(uint8_t amp_shift, uint8_t freq);
void  text(uint8_t col, uint8_t row, const char *s, uint8_t paleta);
void  text_center(uint8_t row, const char *s, uint8_t paleta);
void  spr_put(uint8_t n, int16_t x, uint8_t y, uint8_t tile, uint8_t flags);
uint8_t rnd8(void);
#define N_SLOTS 23
uint8_t slot_tile(uint8_t k);       /* ranura de color k (0..22): tile solido */
uint8_t slot_pal(uint8_t k);        /* ... su paleta (atributo)               */
uint8_t slot_entry(uint8_t k);      /* ... su entrada en PAL_PTR              */

/* scroller de letras-sprite (2x) */
void  scroller_start(const char *texto, uint8_t amp);
void  scroller_step(uint8_t primero, uint8_t ybase, uint8_t vel);

/* escenas */
void intro_init(void);    void intro_frame(void);
void stars_init(void);    void stars_frame(void);
void bars_init(void);     void bars_frame(void);
void plasma_init(void);   void plasma_frame(void);
void swarm_init(void);    void swarm_frame(void);
void cube_init(void);     void cube_frame(void);
void twist_init(void);    void twist_frame(void);   /* en la PSRAM ($E000) */
void end_init(void);      void end_frame(void);

/* estrellas (las usan las escenas 1 y 5) */
void starfield_build(uint8_t con_logo);
void starfield_step(void);

#endif
