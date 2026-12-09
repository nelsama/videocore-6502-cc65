/* examples/sprites48 - Prueba de los 48 sprites (core de la Fase 26)
 *
 * Primero comprueba por la UART, leyendo la colision sprite<->sprite
 * ($D821-$D824 y $D826-$D827), que los sprites 32-47 se comportan como deben:
 *   1. Tras el SETUP ($D816) estan ocultos y la copia de la sombra solo lleva
 *      los 160 bytes de siempre mientras no se escriba en $D9A0-$D9EF (asi un
 *      programa de 32 sprites no los ve).
 *   2. Al escribir en $D9A0-$D9EF la copia lleva los 240 bytes.
 *   3. Por el puerto ($D800-$D802) se llega a las direcciones 160-239.
 *   4. Los 48 en pantalla a la vez, con dos parejas que se tocan.
 * Despues quedan 48 bolas rebotando hasta pulsar 'q'.
 * Con el core de 32 sprites las pruebas 2-4 fallan (los sprites 32-47 no
 * existen): sirve tambien para saber que core hay cargado.
 */
#include <stdint.h>
#include "video.h"
#include "romapi.h"

#define P_BOLA 1
#define oam VC_OAM_SHADOW

static const uint8_t bola_p0[8] = {0x3C,0x7E,0xFF,0xFF,0xFF,0xFF,0x7E,0x3C};
static const uint8_t bola_p1[8] = {0x3C,0x42,0x81,0x81,0x81,0x81,0x42,0x3C};

static uint16_t bx[VC_NUM_SPRITES];
static int8_t   vx[VC_NUM_SPRITES], vy[VC_NUM_SPRITES];
static uint8_t  fallos;

static const char hexd[] = "0123456789ABCDEF";

static void hex(uint8_t v) {
    rom_uart_putc(hexd[v >> 4]);
    rom_uart_putc(hexd[v & 15]);
}

static void frames(uint8_t n) {
    while (n--) {
        vc_wait_vblank();
        vc_wait_vblank_end();
    }
}

static void poner(uint8_t i, uint16_t x, uint8_t y) {
    oam[i].x_lo  = (uint8_t)x;
    oam[i].y     = y;
    oam[i].tile  = P_BOLA;
    oam[i].flags = (uint8_t)(VC_SPR_PAL(i & 7) | ((x & 0x100) ? VC_SPR_XBIT8 : 0));
    oam[i].coll  = VC_COLL_CENTER;
}

static void ocultar(uint8_t desde, uint8_t hasta) {
    for (; desde < hasta; ++desde) poner(desde, 0, VC_SPR_DISABLED);
}

/* lee las 6 mascaras de colision y las compara con las esperadas
 * (orden: $D821-$D824, $D826, $D827) */
static void comprobar(const char *txt, uint8_t c0, uint8_t c1, uint8_t c2,
                      uint8_t c3, uint8_t c4, uint8_t c5) {
    uint8_t v[6], e[6], i, ok = 1;
    e[0] = c0; e[1] = c1; e[2] = c2; e[3] = c3; e[4] = c4; e[5] = c5;
    frames(3);                  /* copia en el VBLANK, frame dibujado, mascara */
    for (i = 0; i < 4; ++i) v[i] = VID_SPR_COLL[i];
    v[4] = VID_SPR_COLL2[0];
    v[5] = VID_SPR_COLL2[1];
    rom_uart_puts(txt);
    rom_uart_puts("\r\n    colision ");
    for (i = 0; i < 6; ++i) {
        hex(v[i]);
        rom_uart_putc(i == 3 ? '|' : ' ');
        if (v[i] != e[i]) ok = 0;
    }
    if (ok) {
        rom_uart_puts(" OK\r\n");
    } else {
        ++fallos;
        rom_uart_puts(" FALLO, se esperaba ");
        for (i = 0; i < 6; ++i) { hex(e[i]); rom_uart_putc(i == 3 ? '|' : ' '); }
        rom_uart_puts("\r\n");
    }
}

static uint8_t check_quit(void) {
    while (rom_uart_rx_ready()) {
        char c = rom_uart_getc();
        if (c == 'q' || c == 'Q') return 1;
    }
    return 0;
}

static void pruebas(void) {
    vc_sprite_t s;
    uint8_t i;

    /* 1. la sombra de 32-47 tiene sprites visibles en (100,100), pero el
     *    SETUP borra la marca: la copia no debe llevarlos */
    for (i = 32; i < VC_NUM_SPRITES; ++i) poner(i, 100, 100);
    vc_clear_vram();            /* SETUP + vc_clear_oam */
    vc_wait_setup();
    vc_load_spr_pattern(P_BOLA, bola_p0, bola_p1);
    vc_put_str(1, 1, "48 SPRITES (FASE 26)");
    vc_put_str(1, 2, "'q' sale");
    for (i = 0; i < 32; ++i) poner(i, 0, VC_SPR_DISABLED);
    poner(0, 100, 100);
    vc_oam_commit();
    comprobar("1. tras el SETUP, sombra 32-47 sin escribir: ocultos",
              0x00, 0x00, 0x00, 0x00, 0x00, 0x00);

    /* 2. una escritura en $D9A0-$D9EF: la copia lleva los 48. Los 17 sprites
     *    estan en el mismo punto: se marcan los dos de menor indice */
    oam[32].y = 100;
    vc_oam_commit();
    comprobar("2. escrita la sombra 32-47: la copia lleva 240 bytes",
              0x01, 0x00, 0x00, 0x00, 0x01, 0x00);

    /* 3. por el puerto: sprite 41 sobre el sprite 1 */
    ocultar(0, VC_NUM_SPRITES);
    poner(1, 200, 100);
    vc_oam_commit();
    frames(2);                  /* que la copia ya este hecha */
    s.x_lo = 200; s.y = 100; s.tile = P_BOLA; s.flags = VC_SPR_PAL(3);
    s.coll = VC_COLL_CENTER;
    vc_sprite_set(41, &s);
    comprobar("3. sprite 41 por el puerto (direcciones 160-239)",
              0x02, 0x00, 0x00, 0x00, 0x00, 0x02);

    /* 4. los 48 en una rejilla de 12 x 4; el 32 encima del 0 y el 47
     *    encima del 46 */
    for (i = 0; i < VC_NUM_SPRITES; ++i)
        poner(i, (uint16_t)(30 + (i % 12) * 22), (uint8_t)(60 + (i / 12) * 30));
    poner(32, 33, 62);
    poner(47, 30 + 10 * 22 + 4, 60 + 3 * 30 + 2);
    vc_oam_commit();
    comprobar("4. los 48 en pantalla; 0-32 y 46-47 se tocan",
              0x01, 0x00, 0x00, 0x00, 0x01, 0xC0);
    if (vc_spr_hit(32) && vc_spr_hit(47) && vc_spr_hit(46) && !vc_spr_hit(45) &&
        !vc_spr_hit(40) && !vc_spr_hit(33)) {
        rom_uart_puts("    vc_spr_hit(32..47) OK\r\n");
    } else {
        ++fallos;
        rom_uart_puts("    vc_spr_hit(32..47) FALLO\r\n");
    }

    if (fallos) { hex(fallos); rom_uart_puts(" pruebas fallan\r\n"); }
    else rom_uart_puts("Todas las pruebas pasan.\r\n");
}

static void rebotar(void) {
    uint8_t k, y;
    uint16_t x;
    for (k = 0; k < VC_NUM_SPRITES; ++k) {
        x = (uint16_t)(bx[k] + vx[k]);
        if (x < 4 || x > 308) vx[k] = (int8_t)-vx[k];
        else bx[k] = x;
        y = (uint8_t)(oam[k].y + vy[k]);
        if (y < 32 || y > 224) vy[k] = (int8_t)-vy[k];
        else oam[k].y = y;
        poner(k, bx[k], oam[k].y);
    }
    vc_oam_commit();
}

int main(void) {
    uint8_t i;
    rom_uart_puts("\r\nPrueba de los 48 sprites (Fase 26)\r\n");
    vc_wait_ready();
    vc_fade(0);
    pruebas();
    frames(120);

    rom_uart_puts("48 bolas rebotando. 'q' sale.\r\n");
    for (i = 0; i < VC_NUM_SPRITES; ++i) {
        bx[i] = (uint16_t)(10 + (i * 37) % 290);
        poner(i, bx[i], (uint8_t)(40 + (i * 53) % 180));
        vx[i] = (int8_t)(((i & 1) ? 1 : -1) * (1 + (i % 3)));
        vy[i] = (int8_t)(((i & 2) ? 1 : -1) * (1 + (i % 2)));
    }
    vc_oam_commit();
    while (!check_quit()) {
        vc_wait_vblank();
        rebotar();
        vc_wait_vblank_end();
    }
    vc_clear_vram();
    vc_wait_setup();
    rom_uart_puts("Saliendo al monitor...\r\n");
    return 0;
}
