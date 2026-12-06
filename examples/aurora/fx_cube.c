/* fx_cube.c - Escena 5: cubo 3D sobre el campo de estrellas
 *
 * 32 puntos (8 vertices y 2 por cada una de las 12 aristas) que giran en dos
 * ejes y se proyectan en perspectiva. Cada punto son 10 multiplicaciones y 2
 * divisiones con signo en el multiplicador/divisor del core ($C050): 384
 * operaciones por frame (cube.s), imposibles a esta velocidad con la
 * aritmetica de cc65. Los puntos cercanos se dibujan al doble; el color
 * depende de la profundidad y, si un punto toca a otro (colision
 * sprite-sprite del core), brilla.
 */
#include "common.h"

static int8_t px[32], py[32], pz[32];

/* cube.s: rota y proyecta los 32 puntos con el multiplicador/divisor y
 * los coloca en la OAM sombra */
extern int16_t cb_cy, cb_sy, cb_cx, cb_sx, cb_zz;
extern uint8_t cb_pxl[32], cb_pxh[32], cb_pyl[32], cb_pyh[32], cb_pzl[32], cb_pzh[32];
void cube_points(void);

static const uint16_t dep_c1[7] = { 0x116, 0x228, 0x33A, 0x44C, 0x48E, 0x6CF, 0x9EF };
static const uint16_t dep_c2[7] = { 0x003, 0x014, 0x116, 0x228, 0x33A, 0x44C, 0x68E };

void cube_init(void) {
    uint8_t v, b, n, w;
    int8_t c[8][3];

    map_clear();
    pal(15, 0x001);
    starfield_build(0);
    text_center(26, "CUBO 3D CON MUL/DIV POR HARDWARE", 7);
    text_center(27, "384 OPERACIONES POR FRAME", 6);
    text_center(28, "LOS PUNTOS QUE SE TOCAN BRILLAN", 5);
    map_upload();
    vc_line_scroll_fill(VC_LS_X, 0);
    vc_line_scroll_enable(VC_LS_X);

    for (v = 0; v < 8; ++v) {
        c[v][0] = (v & 1) ? 70 : -70;
        c[v][1] = (v & 2) ? 70 : -70;
        c[v][2] = (v & 4) ? 70 : -70;
        px[v] = c[v][0]; py[v] = c[v][1]; pz[v] = c[v][2];
    }
    n = 8;
    for (v = 0; v < 8; ++v)
        for (b = 0; b < 3; ++b) {
            if (v & (1 << b)) continue;
            w = (uint8_t)(v | (1 << b));
            px[n] = (int8_t)(c[v][0] + (c[w][0] - c[v][0]) / 3);
            py[n] = (int8_t)(c[v][1] + (c[w][1] - c[v][1]) / 3);
            pz[n] = (int8_t)(c[v][2] + (c[w][2] - c[v][2]) / 3);
            ++n;
            px[n] = (int8_t)(c[v][0] + (c[w][0] - c[v][0]) * 2 / 3);
            py[n] = (int8_t)(c[v][1] + (c[w][1] - c[v][1]) * 2 / 3);
            pz[n] = (int8_t)(c[v][2] + (c[w][2] - c[v][2]) * 2 / 3);
            ++n;
        }
    for (v = 0; v < 32; ++v) {                 /* a 16 bits para cube.s */
        cb_pxl[v] = (uint8_t)px[v]; cb_pxh[v] = (px[v] < 0) ? 0xFF : 0;
        cb_pyl[v] = (uint8_t)py[v]; cb_pyh[v] = (py[v] < 0) ? 0xFF : 0;
        cb_pzl[v] = (uint8_t)pz[v]; cb_pzh[v] = (pz[v] < 0) ? 0xFF : 0;
    }
    for (v = 0; v < 7; ++v) {
        pal(SPE(v, 1), dep_c2[v]);
        pal(SPE(v, 3), dep_c1[v]);
    }
    pal(SPE(7, 1), 0xFF8);
    pal(SPE(7, 3), 0xFFF);
    for (v = 0; v < 32; ++v) {
        SPR[v].tile = P_DOT;
        SPR[v].coll = VC_COLL_CENTER;
    }
}

void cube_frame(void) {
    static uint8_t ay, ax;

    starfield_step();
    ay = (uint8_t)(st << 1);
    ax = (uint8_t)(st * 3);
    cb_cy = (int16_t)sin256[(uint8_t)(ay + 64)] * 2;
    cb_sy = (int16_t)sin256[ay] * 2;
    cb_cx = (int16_t)sin256[(uint8_t)(ax + 64)] * 2;
    cb_sx = (int16_t)sin256[ax] * 2;
    cb_zz = 450 + (sin256[(uint8_t)st] >> 1);      /* distancia de la camara */
    cube_points();
    vc_oam_commit();
}
