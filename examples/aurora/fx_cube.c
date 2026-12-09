/* fx_cube.c - Escena 5: del cubo de puntos al cubo solido con texturas
 *
 * Fase 1: 32 puntos (8 vertices y 2 por arista) que giran en dos ejes sobre
 *   el campo de estrellas. Cada punto son 10 multiplicaciones y 2 divisiones
 *   con signo en el multiplicador/divisor del core: 384 operaciones por frame
 *   (cube.s). Los puntos cercanos van al doble y los que se tocan (colision
 *   sprite-sprite del core) brillan.
 *
 * Destello a blanco y...
 *
 * Fase 2: un cubo solido, con texturas y luz, que gira y rebota. Son 8
 *   fotogramas precalculados (tools/gen_cubo.py) de un cuarto de vuelta: las
 *   caras laterales son iguales, asi que el bucle parece un giro continuo.
 *   Sus 344 tiles se cargan de CUBO.DAT (SD) en la VRAM al arrancar la demo,
 *   en bancos que no usa nadie mas; animarlo es reescribir 64 celdas. Se
 *   mueve con el scroll de la banda del medio y tapa (PRIO de celda) a un
 *   campo de estrellas 3D hecho con los 48 sprites y el divisor.
 *   Si CUBO.DAT no esta, la escena se queda con el cubo de puntos.
 */
#include <string.h>
#include "common.h"
#include "mathhw.h"
#include "romapi.h"

/* ---- fase 1 (cube.s) ---- */
extern int16_t cb_cy, cb_sy, cb_cx, cb_sx, cb_zz;
extern uint8_t cb_pxl[32], cb_pxh[32], cb_pyl[32], cb_pyh[32], cb_pzl[32], cb_pzh[32];
void cube_points(void);
void cubo_blit(const uint8_t *mapa);

static const uint16_t dep_c1[7] = { 0x116, 0x228, 0x33A, 0x44C, 0x48E, 0x6CF, 0x9EF };
static const uint16_t dep_c2[7] = { 0x003, 0x014, 0x116, 0x228, 0x33A, 0x44C, 0x68E };

/* ---- fase 2: datos de CUBO.DAT ---- */
#define T_CAMBIO  480            /* frame del destello            */
#define T_BLANCO  16             /* frames de subida y de bajada  */
static uint8_t  cubo_ok;         /* 1 = patrones cargados          */
static uint8_t  montado;         /* 1 = fase 2 ya preparada         */
static uint8_t  cubo_nf;         /* fotogramas                     */
static uint16_t cubo_pal[6 * 3];
static uint16_t cubo_mapas_off;  /* posicion de los mapas en el archivo */
static uint16_t cubo_mapas_len;
static const uint8_t cubo_pid[6] = { 0, 1, 2, 4, 5, 6 };
static const char cubo_nombre[] = "CUBO.DAT";
#define cubo_mapas (attrbuf)     /* libre tras map_upload() */

/* estrellas 3D (fase 2) */
#define NSTAR VC_NUM_SPRITES       /* 48 (con el core de 32 se ven 32) */
static int8_t  sx3[NSTAR], sy3[NSTAR];
static uint8_t sz3[NSTAR];

static uint8_t leer(void *buf, uint16_t n) {
    return (uint8_t)(rom_mfs_read_via_zp(buf, n) == n);
}

/* Al arrancar la demo: sube los patrones del cubo a la VRAM. El primer
 * tile va al 128 del banco 0 y, a partir del 128.o, al banco 1. */
void cubo_load(void) {
    uint16_t nt, k, i, lote;
    uint8_t *h = mapbuf;
    cubo_ok = 0;
    if (rom_mfs_open(cubo_nombre) != MFS_OK) return;
    if (!leer(h, 16) || memcmp(h, "CUB1", 4) != 0 || h[5] != 8 || h[6] != 8 || h[7] != 6) {
        rom_mfs_close();
        return;
    }
    cubo_nf = h[4];
    nt = h[8] | ((uint16_t)h[9] << 8);
    if (nt > 384 || !leer(cubo_pal, sizeof(cubo_pal))) { rom_mfs_close(); return; }
    for (k = 0; k < nt; k += lote) {
        lote = nt - k > 64 ? 64 : nt - k;              /* 64 tiles = 1 KB */
        if (!leer(mapbuf, lote * 16)) { rom_mfs_close(); return; }
        for (i = 0; i < lote; ++i) {
            if (k + i < 128)
                vc_load_bg_pattern((uint8_t)(128 + k + i), &mapbuf[i * 16], &mapbuf[i * 16 + 8]);
            else
                vc_load_bg_pattern_bank(1, (uint8_t)(k + i - 128), &mapbuf[i * 16], &mapbuf[i * 16 + 8]);
        }
    }
    rom_mfs_close();
    cubo_mapas_off = 16 + sizeof(cubo_pal) + nt * 16;
    cubo_mapas_len = (uint16_t)cubo_nf * 128;
    cubo_ok = 1;
}

/* mapas de los fotogramas a attrbuf (al empezar la escena) */
static void cubo_mapas_leer(void) {
    if (!cubo_ok) return;
    if (rom_mfs_open(cubo_nombre) != MFS_OK ||
        rom_mfs_seek(cubo_mapas_off) != MFS_OK ||
        !leer(cubo_mapas, cubo_mapas_len))
        cubo_ok = 0;
    rom_mfs_close();
}

void cube_init(void) {
    uint8_t v, b, n, w;
    int8_t c[8][3];
    int8_t px, py, pz;

    map_clear();
    pal(15, 0x001);
    starfield_build(0);
    text_center(26, "CUBO 3D CON MUL/DIV POR HARDWARE", 7);
    text_center(27, "384 OPERACIONES POR FRAME", 6);
    text_center(28, "LOS PUNTOS QUE SE TOCAN BRILLAN", 5);
    map_upload();
    vc_line_scroll_fill(VC_LS_X, 0);
    vc_line_scroll_enable(VC_LS_X);
    cubo_mapas_leer();
    sync_music();
    montado = 0;

    for (v = 0; v < 8; ++v) {
        c[v][0] = (v & 1) ? 70 : -70;
        c[v][1] = (v & 2) ? 70 : -70;
        c[v][2] = (v & 4) ? 70 : -70;
    }
    n = 0;
    for (v = 0; v < 8; ++v) {
        cb_pxl[n] = (uint8_t)c[v][0]; cb_pxh[n] = (c[v][0] < 0) ? 0xFF : 0;
        cb_pyl[n] = (uint8_t)c[v][1]; cb_pyh[n] = (c[v][1] < 0) ? 0xFF : 0;
        cb_pzl[n] = (uint8_t)c[v][2]; cb_pzh[n] = (c[v][2] < 0) ? 0xFF : 0;
        ++n;
    }
    for (v = 0; v < 8; ++v)
        for (b = 0; b < 3; ++b) {
            if (v & (1 << b)) continue;
            w = (uint8_t)(v | (1 << b));
            for (px = 1; px <= 2; ++px) {          /* a 1/3 y 2/3 de la arista */
                py = (int8_t)(c[v][1] + (c[w][1] - c[v][1]) * px / 3);
                pz = (int8_t)(c[v][2] + (c[w][2] - c[v][2]) * px / 3);
                cb_pyl[n] = (uint8_t)py; cb_pyh[n] = (py < 0) ? 0xFF : 0;
                cb_pzl[n] = (uint8_t)pz; cb_pzh[n] = (pz < 0) ? 0xFF : 0;
                pz = (int8_t)(c[v][0] + (c[w][0] - c[v][0]) * px / 3);
                cb_pxl[n] = (uint8_t)pz; cb_pxh[n] = (pz < 0) ? 0xFF : 0;
                ++n;
            }
        }
    for (v = 0; v < 7; ++v) {
        pal(SPE(v, 1), dep_c2[v]);
        pal(SPE(v, 3), dep_c1[v]);
    }
    pal(SPE(7, 1), 0xFF8);
    pal(SPE(7, 3), 0xFFF);
    for (v = 0; v < NSTAR; ++v) {
        SPR[v].tile = P_DOT;
        SPR[v].coll = VC_COLL_CENTER;
        sx3[v] = (int8_t)rnd8();
        sy3[v] = (int8_t)rnd8();
        sz3[v] = rnd8() | 16;
    }
}

/* paso a la fase 2, con la pantalla en blanco */
static void cubo_montar(void) {
    uint8_t i;
    vc_line_scroll_enable(0);
    vc_fill_tilemap(0);
    sync_music();
    vc_clear_attr();
    sync_music();
    for (i = 0; i < 18; ++i)
        pal(BGE(cubo_pid[i / 3], i % 3 + 1), cubo_pal[i]);
    pal(BGE(7, 3), 0xFFF);
    vc_put_str_pal(0, 31, "CUBO SOLIDO: 344 TILES CARGADOS DE LA SD", 7);
    vc_set_raster(0xFF, 207);          /* abajo: banda con el texto (fila 31) */
    vc_set_band3_scroll(0, 40);
    cubo_blit(cubo_mapas);
}

/* estrellas 3D con los 48 sprites: x, y en -128..127, z de 255 a 16 */
static void estrellas3d(void) {
    static uint8_t n, z, f, cls;
    static int16_t X, Y;
    MU_CTRL = 1;
    for (n = 0; n < NSTAR; ++n) {
        z = sz3[n];
        z -= 3;
        if (z < 16) {
            sx3[n] = (int8_t)rnd8(); sy3[n] = (int8_t)rnd8(); z = 255;
        }
        sz3[n] = z;
        MU_A = (uint16_t)((int16_t)sx3[n] << 7); MU_B = z;
        X = 160 + (int16_t)MU_Q;
        MU_A = (uint16_t)((int16_t)sy3[n] << 7); MU_B = z;
        Y = 104 + (int16_t)MU_Q;
        if (z < 64) { f = VC_SPR_SCALE2X; X -= 8; Y -= 8; }
        else        { f = 0;              X -= 4; Y -= 4; }
        if (Y < 0 || Y > 200) { SPR[n].y = VC_SPR_DISABLED; continue; }
        cls = (uint8_t)(6 - (z >> 5));
        if (cls > 6) cls = 0;
        spr_put(n, X, (uint8_t)Y, P_DOT, (uint8_t)(f | VC_SPR_PAL(cls)));
    }
    MU_CTRL = 0;
}

void cube_frame(void) {
    static uint8_t ay, ax, fr, fr_ant;
    static uint16_t t2;

    /* ---- destello: sube a blanco, cambia todo y baja ---- */
    if (cubo_ok && st >= T_CAMBIO - T_BLANCO && st < T_CAMBIO + T_BLANCO) {
        fade_libre = 1;
        if (st < T_CAMBIO) {
            vc_fade((uint8_t)(VC_FADE_WHITE | (st - (T_CAMBIO - T_BLANCO))));
        } else {
            if (!montado) { cubo_montar(); montado = 1; fr_ant = 0xFF; }
            vc_fade((uint8_t)(VC_FADE_WHITE | (T_CAMBIO + T_BLANCO - 1 - st)));
        }
    }

    if (!cubo_ok || st < T_CAMBIO) {
        /* ---- fase 1: cubo de puntos ---- */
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
        return;
    }

    /* ---- fase 2: cubo con texturas ---- */
    if (st >= T_CAMBIO + T_BLANCO) fade_libre = 0;
    t2 = st - T_CAMBIO;
    fr = (uint8_t)((t2 >> 2) & 7);                 /* un fotograma cada 4 frames */
    if (fr != fr_ant) {
        cubo_blit(&cubo_mapas[fr * 128]);
        fr_ant = fr;
    }
    /* se mueve con el scroll de la banda del medio: va y viene y rebota */
    vc_set_scroll_x((uint16_t)(-((int16_t)sin256[(uint8_t)(t2 >> 1)] * 3 >> 2)) & 2047);
    vc_set_scroll_y((uint16_t)(sin256[(uint8_t)(t2 * 3) & 127] >> 2) & 2047);
    estrellas3d();
    vc_oam_commit();
}
