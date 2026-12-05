/* examples/irqmath - Prueba de las funciones de la Fase 23 del core:
 *   1) hw_mul16/hw_div16/... (mathhw.h) contra la aritmetica de cc65
 *   2) vc_spr_hit: colision sprite<->sprite por hardware
 *   3) vc_irq_install + vc_wait_frame + vc_irq_line (IRQ de VBLANK y de linea)
 *   4) vc_wait_frame con un bucle mas largo que un frame
 *   5) velocidad: 500 multiplicaciones y divisiones, cc65 contra hardware
 * Resultados por la UART. Necesita el monitor v3.6.0 o posterior. */
#include <stdint.h>
#include "video.h"
#include "mathhw.h"
#include "romapi.h"

extern void hook_linea(void);
extern volatile uint16_t n_lin;

static void dec16(uint16_t v) {
    char s[6]; uint8_t i = 5; s[5] = 0;
    do { s[--i] = (char)('0' + hw_mod16(v, 10)); v = hw_div16(v, 10); } while (v && i);
    rom_uart_puts(&s[i]);
}
static uint16_t semilla = 4321;
static uint16_t rnd(void) {
    semilla ^= semilla << 7; semilla ^= semilla >> 9; semilla ^= semilla << 8;
    return semilla;
}
static void vid(uint16_t dir, uint8_t area, uint8_t d) {
    VID_ADDR_LO = (uint8_t)dir; VID_ADDR_HI = area | (uint8_t)(dir >> 8); VID_DATA = d;
}
static void spr(uint8_t s, uint8_t x, uint8_t y) {
    uint8_t b = s * 5;
    vid(b, 0xC0, x); vid(b + 1, 0xC0, y); vid(b + 2, 0xC0, 3); vid(b + 3, 0xC0, 0);
}
static volatile uint16_t sumidero;

int main(void) {
    uint16_t i, a, b, err, t0;
    int16_t sa, sb;
    uint8_t f, n, maxn;

    rom_uart_puts("\r\nPrueba Fase 23 (libreria)\r\n");

    /* 0. La unidad existe? Sin ella $C050-$C05F leen 0 y dec16 (que divide
     *    con hw_div16/hw_mod16) imprimiria 0 en todos los numeros. */
    MU_CTRL = 0; MU_A = 300; MU_B = 7;
    if (MU_PLO != 2100 || MU_Q != 42 || MU_R != 6) {
        rom_uart_puts("0) FALLO: el multiplicador/divisor ($C050) no responde.\r\n"
                      "   Bitstream sin src/math_unit.vhd? Los numeros de abajo no valen.\r\n");
    }

    /* 1. hw_* contra cc65 */
    err = 0;
    for (i = 0; i < 2000; i++) {
        a = rnd(); b = rnd();
        if (i & 4) b &= 0xFF;
        if (hw_mul16(a, b) != (uint32_t)a * b) err++;
        if (b && (hw_div16(a, b) != a / b || hw_mod16(a, b) != a % b)) err++;
        sa = (int16_t)a; sb = (int16_t)b;
        if (hw_muls16(sa, sb) != (int32_t)sa * sb) err++;
        if (sb && !(sa == -32768 && sb == -1) &&
            (hw_divs16(sa, sb) != sa / sb || hw_mods16(sa, sb) != sa % sb)) err++;
    }
    rom_uart_puts("1) hw_mul/div 2000x6, errores: "); dec16(err); rom_uart_puts("\r\n");

    /* 2. colision */
    for (f = 0; f < 8; f++) { vid(24 + f, 0xC8, 0xFF); vid(24 + f, 0xE8, 0x00); }
    for (f = 0; f < 32; f++) vid(f * 5 + 1, 0xC0, 248);
    spr(0, 50, 60); spr(1, 54, 60); spr(2, 100, 60);
    spr(5, 200, 100); spr(9, 204, 104);
    vc_wait_vblank_end(); vc_wait_vblank(); vc_wait_vblank_end(); vc_wait_vblank();
    rom_uart_puts("2) vc_spr_hit 0..9: ");
    for (f = 0; f < 10; f++) rom_uart_puts(vc_spr_hit(f) ? "1" : "0");
    rom_uart_puts((vc_spr_hit(0) && vc_spr_hit(1) && !vc_spr_hit(2) && vc_spr_hit(5) &&
                   vc_spr_hit(9) && !vc_spr_hit(8) && (vc_status() & VC_STATUS_SPR_HIT)) ?
                  "  OK (1100010001)\r\n" : "  FALLO (esperado 1100010001)\r\n");

    /* 3. IRQ: 120 frames con vc_wait_frame + IRQ de linea */
    vc_irq_install();
    vc_irq_line(100, hook_linea);
    n_lin = 0;
    t0 = 0;
    vc_wait_frame();
    for (i = 0; i < 120; i++) t0 += vc_wait_frame();
    vc_irq_line(0, 0);
    rom_uart_puts("3) vc_wait_frame x120: frames="); dec16(t0);
    rom_uart_puts(" lineas="); dec16(n_lin);
    rom_uart_puts((t0 == 120 && n_lin >= 119 && n_lin <= 121) ? "  OK\r\n" : "  FALLO\r\n");

    /* 4. bucle lento (~25 ms): vc_wait_frame devuelve 2 */
    maxn = 0;
    vc_wait_frame();
    for (i = 0; i < 20; i++) {
        for (a = 0; a < 800; a++) sumidero = a;      /* ~25 ms */
        n = vc_wait_frame();
        if (n > maxn) maxn = n;
    }
    rom_uart_puts("4) bucle de ~25 ms: vc_wait_frame da hasta "); dec16(maxn);
    rom_uart_puts(maxn == 2 ? "  OK\r\n" : "  (esperado 2)\r\n");

    /* 5. velocidad: 500 productos y divisiones, software vs hardware */
    vc_wait_frame(); t0 = vc_frames;
    for (i = 0; i < 500; i++) { a = rnd(); b = rnd() | 1; sumidero = (uint16_t)((uint32_t)a * b >> 8); sumidero = a / b; }
    f = (uint8_t)(vc_frames - t0);
    vc_wait_frame(); t0 = vc_frames;
    for (i = 0; i < 500; i++) { a = rnd(); b = rnd() | 1; sumidero = (uint16_t)(hw_mul16(a, b) >> 8); sumidero = hw_div16(a, b); }
    n = (uint8_t)(vc_frames - t0);
    rom_uart_puts("5) 500 mul+div: cc65 "); dec16(f);
    rom_uart_puts(" frames, hardware "); dec16(n); rom_uart_puts(" frames\r\n");

    vc_irq_remove();
    rom_uart_puts("FIN (q = salir)\r\n");
    for (;;) {
        if (rom_uart_rx_ready() && rom_uart_getc() == 'q') __asm__("jmp ($FFFC)");
    }
}
