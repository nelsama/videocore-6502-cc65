/* examples/vramport - Prueba del puerto de VRAM con lectura (core Fase 27)
 *
 * Usa los registros directamente para probar el hardware:
 *   $D802          leer: dato de la direccion actual (nuevo); escribir: igual
 *   $D82E VID_STEP paso del auto-incremento (1 al arrancar; 64 = una fila)
 *   $D82F          leer o escribir y despues avanzar; en los patrones alterna
 *                  plano 0 / plano 1 y avanza tras el plano 1
 * Cada prueba escribe y relee, y lo dice por la UART.
 */
#include <stdint.h>
#include "video.h"
#include "romapi.h"

#define LO   (*(volatile uint8_t *)0xD800)
#define HI   (*(volatile uint8_t *)0xD801)
#define DAT  (*(volatile uint8_t *)0xD802)
#define STEP (*(volatile uint8_t *)0xD82E)
#define INC  (*(volatile uint8_t *)0xD82F)

void rapido(uint8_t *r);

static uint8_t fallos;
static uint8_t buf[64];

static void hex(uint8_t v) {
    static const char d[] = "0123456789ABCDEF";
    rom_uart_putc(d[v >> 4]);
    rom_uart_putc(d[v & 15]);
}

static void ok(uint8_t cond, const char *txt) {
    rom_uart_puts(cond ? "  OK    " : "  FALLO ");
    rom_uart_puts(txt);
    rom_uart_puts("\r\n");
    if (!cond) ++fallos;
}

static void dir(uint8_t area, uint16_t a) {
    LO = (uint8_t)a;
    HI = (uint8_t)(area | (a >> 8));
}

int main(void) {
    uint8_t i, e;
    uint16_t a;

    fallos = 0;
    rom_uart_puts("\r\nPuerto de VRAM con lectura (Fase 27)\r\n");
    vc_wait_ready();
    vc_clear_vram();
    vc_wait_setup();
    STEP = 1;

    /* 1. bloque de 64 bytes del tilemap con $D82F */
    dir(0x00, 0x400);
    for (i = 0; i < 64; ++i) INC = (uint8_t)(i ^ 0x5A);
    dir(0x00, 0x400);
    for (i = 0; i < 64; ++i) buf[i] = INC;
    e = 0;
    for (i = 0; i < 64; ++i) if (buf[i] != (uint8_t)(i ^ 0x5A)) ++e;
    ok(e == 0, "tilemap: 64 bytes con $D82F, escritos y releidos");

    /* 2. $D802: escribir y releer la misma direccion; la direccion no cambia */
    dir(0x00, 0x500);
    DAT = 0x33;
    ok(DAT == 0x33, "$D802: lee lo que se acaba de escribir");
    DAT = 0x44;
    ok(DAT == 0x44, "$D802: no avanza (sobrescribe la misma celda)");

    /* 3. columna con paso 64 */
    STEP = 64;
    dir(0x00, 0x405);
    for (i = 0; i < 30; ++i) INC = (uint8_t)(0x80 + i);
    STEP = 1;
    e = 0;
    for (i = 0; i < 30; ++i) {
        dir(0x00, 0x405 + (uint16_t)i * 64);
        if (DAT != (uint8_t)(0x80 + i)) ++e;
    }
    ok(e == 0, "columna: 30 celdas con paso 64");

    /* 4. atributos */
    dir(0x40, 0x7F0);
    for (i = 0; i < 16; ++i) INC = (uint8_t)(i * 7);
    dir(0x40, 0x7F0);
    e = 0;
    for (i = 0; i < 16; ++i) if (INC != (uint8_t)(i * 7)) ++e;
    ok(e == 0, "atributos: 16 bytes al final del mapa");

    /* 5. patron de fondo 300 (banco 1): planos alternados con $D82F */
    a = (300 - 256) * 8;
    dir(0x90, a);
    for (i = 0; i < 8; ++i) { INC = (uint8_t)(0x10 + i); INC = (uint8_t)(0xE0 + i); }
    dir(0x90, a);
    e = 0;
    for (i = 0; i < 8; ++i) {
        if (INC != (uint8_t)(0x10 + i)) ++e;
        if (INC != (uint8_t)(0xE0 + i)) ++e;
    }
    ok(e == 0, "patron de fondo 300: 8 filas, plano 0/1 alternados");
    dir(0xB0, a + 3);                         /* plano 1 por $D802 */
    e = DAT;
    dir(0x90, a + 3);                         /* plano 0 */
    ok(e == 0xE3 && DAT == 0x13, "patron de fondo: $D802 lee el plano de pat_hi");

    /* 6. patron de sprite 200 */
    a = 200 * 8;
    dir(0xC8, a);
    for (i = 0; i < 8; ++i) { INC = (uint8_t)(0x3C ^ i); INC = (uint8_t)(0xC3 ^ i); }
    dir(0xC8, a);
    e = 0;
    for (i = 0; i < 8; ++i) {
        if (INC != (uint8_t)(0x3C ^ i)) ++e;
        if (INC != (uint8_t)(0xC3 ^ i)) ++e;
    }
    ok(e == 0, "patron de sprite 200: 8 filas, plano 0/1 alternados");

    /* 7. la forma de siempre (plano 0, cambiar $D801, plano 1) sigue igual */
    a = (301 - 256) * 8;
    for (i = 0; i < 8; ++i) {
        dir(0x90, a + i); DAT = (uint8_t)(0x55 + i);
        HI = (uint8_t)(0xB0 | ((a + i) >> 8)); DAT = (uint8_t)(0xAA - i);
    }
    dir(0x90, a);
    e = 0;
    for (i = 0; i < 8; ++i) {
        if (INC != (uint8_t)(0x55 + i)) ++e;
        if (INC != (uint8_t)(0xAA - i)) ++e;
    }
    ok(e == 0, "patron con el metodo viejo ($D802 + cambio de plano)");

    /* 8. lecturas lo mas seguidas posible */
    dir(0x00, 0);
    for (i = 0; i < 4; ++i) INC = (uint8_t)(0xC0 + i);
    rapido(buf);
    ok(buf[0] == 0xC0 && buf[1] == 0xC1 && buf[2] == 0xC2 && buf[3] == 0xC3,
       "lecturas seguidas: $D802 tras fijar dir y 3 x $D82F a 4 ciclos");
    if (buf[0] != 0xC0 || buf[3] != 0xC3) {
        rom_uart_puts("    leido: ");
        for (i = 0; i < 4; ++i) { hex(buf[i]); rom_uart_putc(' '); }
        rom_uart_puts("\r\n");
    }

    /* 9. la direccion da la vuelta en 2047 */
    dir(0x00, 0x7FF);
    INC = 0x77;                                /* celda 2047, pasa a 0 */
    INC = 0x88;                                /* celda 0 */
    dir(0x00, 0);
    ok(DAT == 0x88, "la direccion da la vuelta de 2047 a 0");

    if (fallos) { hex(fallos); rom_uart_puts(" pruebas fallan\r\n"); }
    else rom_uart_puts("Todas las pruebas pasan.\r\n");
    vc_clear_vram();
    vc_wait_setup();
    return 0;
}
