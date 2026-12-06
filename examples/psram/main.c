/* examples/psram - Prueba de los bancos de PSRAM (Fase 25)
 *
 *   0) los registros $C060-$C065 responden
 *   1) direcciones: una firma en cada uno de los 1016 bancos libres de 4 KB
 *      (escrita por el puerto y leida por la ventana, y al reves)
 *   2) datos: 256 KB escritos y releidos por el puerto, con su velocidad
 *   3) los bancos 0-7 son la RAM normal
 *   3b) con el monitor v3.7.0: rom_ps_load copia PSRAM.BIN (este programa)
 *      de la SD a la PSRAM, entero y un trozo, y coincide con la RAM
 *   4) "pelicula": 128 fotogramas de un plasma de texto (150 KB, cinco veces
 *      la RAM del CPU) generados en la PSRAM y reproducidos a 60 fps
 *
 * Resultados por la UART y en pantalla. 'q' sale.
 * Necesita el core con bancos (Fase 25).
 */
#include <stdint.h>
#include <string.h>
#include "video.h"
#include "psram.h"
#include "romapi.h"

#define N_FOT    128
#define FOT_BYTES 1200u                 /* 40 x 30                          */
#define PELI     0x100000UL             /* donde va la pelicula             */
#define DATOS    0x200000UL             /* zona de la prueba de datos       */

static uint8_t buf[512], tmp[256], fila[40];
static uint8_t linea = 3;
static uint8_t fallos;

static const uint8_t sen[64] = {
    32,35,38,41,44,46,49,51,54,56,58,59,61,62,62,63,63,63,62,62,61,59,58,56,
    54,51,49,46,44,41,38,35,32,28,25,22,19,17,14,12,9,7,5,4,2,1,1,0,0,0,1,1,
    2,4,5,7,9,12,14,17,19,22,25,28 };
static const char rampa[16] = " .,:-=+*oxO#%&@$";

static void puts2(const char *s) {          /* UART y pantalla */
    rom_uart_puts(s);
}
static void dec(uint16_t v) {
    char s[6]; uint8_t i = 5; s[5] = 0;
    do { s[--i] = (char)('0' + v % 10); v /= 10; } while (v && i);
    rom_uart_puts(&s[i]);
}
static void resultado(const char *txt, uint16_t err) {
    vc_put_str(1, linea, txt);
    vc_put_str_pal(30, linea, err ? "FALLO" : "OK", err ? 1 : 2);
    ++linea;
    rom_uart_puts(err ? "  FALLO\r\n" : "  OK\r\n");
    if (err) ++fallos;
}
static uint8_t quiere_salir(void) {
    while (rom_uart_rx_ready()) {
        char c = rom_uart_getc();
        if (c == 'q' || c == 'Q') return 1;
    }
    return 0;
}

static void pantalla(void) {
    vc_wait_ready();
    vc_wait_vblank();
    vc_clear_vram();
    vc_wait_setup();
    vc_set_raster(0xFF, 0xFF);
    vc_set_scroll_x(0);
    vc_set_scroll_y(0);
    vc_pal_set_bg(0, 3, 0xFFF);
    vc_pal_set_bg(1, 3, 0xF44);
    vc_pal_set_bg(2, 3, 0x4F4);
    vc_put_str(1, 1, "BANCOS DE PSRAM: 4 MB (FASE 25)");
}

int main(void) {
    static uint16_t b, err, i, k;
    static uint8_t f, t, x, y, c0, c1, c2, c3, v;
    static uint32_t d;

    pantalla();
    vc_irq_install();
    rom_uart_puts("\r\nPrueba de los bancos de PSRAM (Fase 25)\r\n");

    /* 0. registros */
    PS_PTR_L = 0x1234; PS_PTR_H = 0xFF;
    PS_WIN = 0x3FF;
    puts2("0) registros");
    err = (PS_PTR_L != 0x1234 || PS_PTR_H != 0x3F || PS_WIN != 0x3FF);
    resultado("REGISTROS $C060-$C065", err);
    if (err) rom_uart_puts("   El core no tiene bancos (Fase 25)? Lo demas no vale.\r\n");

    /* 1. direcciones: firma en cada banco libre */
    puts2("1) firma en los bancos 8-1023");
    for (b = 8; b < PS_BANKS; ++b) {
        ps_seek((uint32_t)b << 12);
        PS_DATA = (uint8_t)b;
        PS_DATA = (uint8_t)(b >> 8) ^ 0x5A;
        ps_window(b);
        PS_WIN_BASE[0xFFF] = (uint8_t)b ^ 0xC3;
    }
    err = 0;
    for (b = 8; b < PS_BANKS; ++b) {
        ps_window(b);
        if (PS_WIN_BASE[0] != (uint8_t)b || PS_WIN_BASE[1] != ((uint8_t)(b >> 8) ^ 0x5A)) ++err;
        ps_seek(((uint32_t)b << 12) + 0xFFF);
        if (PS_DATA != ((uint8_t)b ^ 0xC3)) ++err;
    }
    rom_uart_puts(", errores: "); dec(err);
    resultado("DIRECCIONES (1016 BANCOS)", err);

    /* 2. datos: 256 KB, cada bloque de 256 B con otro giro del patron */
    for (i = 0; i < 256; ++i) buf[i] = buf[i + 256] = (uint8_t)(i * 37 + (i >> 3) * 11);
    puts2("2) 256 KB por el puerto");
    ps_seek(DATOS);
    vc_wait_frame(); f = vc_frames;
    for (k = 0; k < 1024; ++k) ps_write(buf + (uint8_t)(k * 7 + (k >> 8) * 3), 256);
    c0 = vc_frames - f;
    ps_seek(DATOS);
    err = 0;
    vc_wait_frame(); f = vc_frames;
    for (k = 0; k < 1024; ++k) {
        ps_read(tmp, 256);
        if (memcmp(tmp, buf + (uint8_t)(k * 7 + (k >> 8) * 3), 256)) ++err;
    }
    c1 = vc_frames - f;
    rom_uart_puts(", bloques mal: "); dec(err);
    rom_uart_puts("\r\n   escribir: "); dec(c0); rom_uart_puts(" frames ("); dec((uint16_t)(256u * 60u / c0));
    rom_uart_puts(" KB/s), leer y comparar: "); dec(c1); rom_uart_puts(" frames");
    resultado("DATOS (256 KB)", err);

    /* 3. bancos 0-7 = RAM normal */
    puts2("3) la RAM normal por el puerto y la ventana");
    ps_seek((uint16_t)buf);
    err = 0;
    for (i = 0; i < 256; ++i) if (PS_DATA != buf[i]) ++err;
    d = (uint16_t)buf;
    ps_window((uint16_t)(d >> 12));
    if (PS_WIN_BASE[(uint16_t)buf & 0xFFF] != buf[0]) ++err;
    ps_window(8);
    resultado("BANCOS 0-7 = RAM NORMAL", err);

    /* 3b. ROM API ps_load (monitor v3.7.0): este mismo PSRAM.BIN, de la SD a
     *     la PSRAM, y comparado con lo que hay en $0800 (el codigo no cambia) */
    if (!rom_has_ps_load()) {
        rom_uart_puts("3b) el monitor no tiene ps_load (v3.7.0): se salta\r\n");
    } else {
        static ps_load_t pl;
        puts2("3b) rom_ps_load de PSRAM.BIN");
        pl.name = "PSRAM.BIN"; pl.offset = 0; pl.len = 0; pl.dest = 0x080000UL;
        err = rom_ps_load(&pl);
        if (!err) {
            ps_seek(0x080000UL);
            for (i = 0; i < 2048; ++i) if (PS_DATA != ((uint8_t *)0x0800)[i]) { ++err; break; }
            pl.offset = 1000; pl.len = 100; pl.dest = 0x090000UL;   /* un trozo */
            if (rom_ps_load(&pl) != MFS_OK || pl.len != 100) ++err;
            ps_seek(0x090000UL);
            for (i = 0; i < 100; ++i) if (PS_DATA != ((uint8_t *)0x0800)[1000 + i]) { ++err; break; }
        }
        rom_uart_puts(", tamano "); dec((uint16_t)pl.size);
        resultado("ROM API PS_LOAD (SD -> PSRAM)", err);
    }

    /* 4. pelicula */
    rom_uart_puts("4) generando 128 fotogramas (150 KB) en la PSRAM...\r\n");
    vc_put_str(1, linea + 1, "GENERANDO PELICULA EN LA PSRAM:");
    ps_seek(PELI);
    for (f = 0; f < N_FOT; ++f) {
        t = f >> 1;                         /* 64 pasos: el bucle cierra    */
        for (y = 0; y < 30; ++y) {
            c2 = sen[(uint8_t)(y * 3 + t * 2) & 63];
            c3 = (uint8_t)(y * 2 - t);
            for (x = 0; x < 40; ++x) {
                c0 = sen[(uint8_t)(x * 2 + t) & 63];
                c1 = sen[(uint8_t)(x + c3 + (c2 >> 2)) & 63];
                v = (uint8_t)((c0 + c1 + c2 + sen[(uint8_t)(x + y + t * 3) & 63]) >> 4);
                fila[x] = rampa[v];
            }
            ps_write(fila, 40);
        }
        vc_put_char(33 + (f >> 5), linea + 1, '#');
    }
    rom_uart_puts("   reproduciendo desde la PSRAM ('q' sale)\r\n");

    /* pantalla de la pelicula: colores por franjas */
    vc_wait_vblank();
    for (y = 0; y < 30; ++y)
        for (x = 0; x < 40; ++x)
            vc_put_attr(x, y, (uint8_t)((y >> 2) % 3 == 0 ? 0 : (y >> 2) % 3 == 1 ? 4 : 5));
    vc_pal_set_bg(4, 3, 0x6CF);
    vc_pal_set_bg(5, 3, 0xF9C);
    vc_pal_set_bg(0, 3, 0xFE6);
    vc_set_bgcolor(0x003);

    f = 0; k = 0; err = 0;
    vc_wait_frame();
    for (;;) {
        if (vc_wait_frame() > 1) ++err;     /* el fotograma anterior no cupo */
        ps_seek(PELI + (uint32_t)f * FOT_BYTES);
        for (y = 0; y < 30; ++y) ps_to_vram((uint16_t)y << 6, 40);
        if (++f == N_FOT) f = 0;
        if (++k == 600) {
            k = 0;
            rom_uart_puts("   10 s de pelicula: frames perdidos "); dec(err);
            rom_uart_puts(", fallos de las pruebas "); dec(fallos); rom_uart_puts("\r\n");
            err = 0;
        }
        if (quiere_salir()) break;
    }
    vc_irq_remove();
    __asm__("jmp ($FFFC)");
    return 0;
}
