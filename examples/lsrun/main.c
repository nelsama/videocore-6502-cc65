/* examples/lsrun - Franjas en la tabla de scroll por linea (core Fase 28)
 *
 * LS_COUNT ($D828): cada escritura de LS_HI copia el valor en LS_COUNT lineas
 * seguidas. vc_line_scroll_run() escribe una franja entera con una escritura.
 *
 * 1. Pruebas por la UART. La tabla no se lee, pero el barrido de colision usa
 *    el scroll de la linea 239: el sprite 0 solo toca la celda solida si la
 *    tabla X vale 36 en esa linea. Asi se comprueban la franja, el tope en la
 *    linea 255 y la cola de 4 peticiones (rafaga.s, a 8 ciclos).
 * 2. Medida: la tabla entera escrita linea a linea frente a 5 franjas + 40
 *    lineas de agua.
 * 3. Demo: 5 franjas de parallax y agua que ondula, hasta pulsar 'q'.
 */
#include <stdint.h>
#include "video.h"
#include "romapi.h"

void rafaga(void);

static uint8_t fallos;
static uint16_t tabla[240];

static void dec(uint16_t v) {
    char b[6];
    uint8_t i = 5;
    b[5] = 0;
    do { b[--i] = (char)('0' + v % 10); v /= 10; } while (v && i);
    rom_uart_puts(&b[i]);
}

static void frames(uint8_t n) {
    while (n--) { vc_wait_vblank_end(); vc_wait_vblank(); }
}

static void ok(uint8_t cond, const char *txt) {
    rom_uart_puts(cond ? "  OK    " : "  FALLO ");
    rom_uart_puts(txt);
    rom_uart_puts("\r\n");
    if (!cond) ++fallos;
}

static uint8_t toca(void) {          /* SOLID_HIT del frame siguiente */
    frames(2);
    return vc_solid_hit() != 0;
}

static const uint8_t lleno[8] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
static const uint8_t rayas0[8] = {0xF0,0xF0,0x0F,0x0F,0xF0,0xF0,0x0F,0x0F};
static const uint8_t rayas1[8] = {0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00};

/* franjas: primera linea, cuantas, velocidad (px por frame x 1/4) */
static const uint8_t f_lin[5] = { 0, 40, 80, 120, 160 };
static const uint8_t f_n[5]   = { 40, 40, 40, 40, 40 };
static const uint8_t f_vel[5] = { 1, 2, 4, 6, 8 };

int main(void) {
    vc_sprite_t s;
    uint16_t t0, t1, t2, x;
    uint8_t i, k, fr;

    fallos = 0;
    rom_uart_puts("\r\nFranjas en la tabla de scroll por linea (Fase 28)\r\n");
    vc_wait_ready();
    vc_clear_vram();
    vc_wait_setup();

    /* --- 1. pruebas con SOLID_HIT --- */
    vc_load_bg_pattern(1, lleno, lleno);
    vc_put_cell(10, 5, 1);
    vc_set_cell_attr(10, 5, 0, VC_ATTR_SOLID);
    s.x_lo = 40; s.y = 40; s.tile = 0; s.flags = 0; s.coll = VC_COLL_CENTER;
    vc_sprite_set(0, &s);                      /* punto (44,44): celda 5 + scroll/8 */
    vc_line_scroll_enable(VC_LS_X);

    vc_line_scroll_run(VC_LS_X, 0, 240, 36);
    ok(toca(), "run: 240 lineas = 36 (la 239 toca la celda solida)");
    vc_line_scroll_run(VC_LS_X, 0, 240, 0);
    ok(!toca(), "run: 240 lineas = 0 (ya no toca)");
    vc_line_scroll_set(VC_LS_X, 239, 36);
    ok(toca(), "set: una linea, LS_COUNT volvio a 1");
    vc_line_scroll_run(VC_LS_X, 100, 0, 0);
    ok(!toca(), "run: 0 = 256 lineas desde la 100 (hasta la 255)");
    VID_LS_LO = 36; VID_LS_HI = 0;             /* LS_LINE quedo en 255 */
    ok(!toca(), "LS_LINE quedo saturada en 255 (la 239 no cambia)");
    vc_line_scroll_enable(VC_LS_X | VC_LS_Y);
    rafaga();
    ok(toca(), "cola: 2 franjas de 256 + 4 escrituras a 8 ciclos");

    /* --- 2. medida --- */
    for (i = 0; i < 240; ++i) tabla[i] = i;
    t0 = (uint16_t)rom_get_micros();
    vc_line_scroll_load(VC_LS_X, 0, 240, tabla);           /* linea a linea */
    t1 = (uint16_t)rom_get_micros();
    for (k = 0; k < 5; ++k) vc_line_scroll_run(VC_LS_X, f_lin[k], f_n[k], k);
    vc_line_scroll_load(VC_LS_X, 200, 40, tabla);          /* agua */
    t2 = (uint16_t)rom_get_micros();
    rom_uart_puts("  tabla X entera, linea a linea: ");
    dec((uint16_t)(t1 - t0));
    rom_uart_puts(" us\r\n  5 franjas + 40 lineas de agua: ");
    dec((uint16_t)(t2 - t1));
    rom_uart_puts(" us\r\n");

    if (fallos) { dec(fallos); rom_uart_puts(" pruebas fallan\r\n"); }
    else rom_uart_puts("Todas las pruebas pasan.\r\n");

    /* --- 3. demo --- */
    rom_uart_puts("Demo: 5 franjas de parallax y agua. 'q' sale.\r\n");
    vc_sprite_disable(0);
    vc_load_bg_pattern(2, rayas0, rayas1);
    vc_fill_tilemap(2);
    for (k = 0; k < 30; ++k)
        for (i = 0; i < 64; i += 8)
            vc_set_cell_attr(i, k, (uint8_t)(k / 5), 0);
    vc_line_scroll_enable(VC_LS_X);
    vc_line_scroll_fill(VC_LS_Y, 0);
    fr = 0;
    for (;;) {
        if (rom_uart_rx_ready() && (rom_uart_getc() | 0x20) == 'q') break;
        vc_wait_vblank();
        for (k = 0; k < 5; ++k)
            vc_line_scroll_run(VC_LS_X, f_lin[k], f_n[k],
                               (uint16_t)((uint16_t)fr * f_vel[k] / 4) & 511);
        for (i = 0; i < 40; ++i) {                  /* agua: onda */
            x = (uint16_t)(fr * 3 + ((i * 9) & 63));
            tabla[i] = (uint16_t)(((x & 32) ? (x & 31) : 31 - (x & 31)) / 4);
        }
        vc_line_scroll_load(VC_LS_X, 200, 40, tabla);
        vc_wait_vblank_end();
        ++fr;
    }
    vc_line_scroll_enable(0);
    vc_clear_vram();
    vc_wait_setup();
    return 0;
}
