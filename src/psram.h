/* ===========================================================================
 * psram.h - 4 MB de PSRAM por bancos ($C060-$C06F y $E000-$EFFF, Fase 25)
 * ===========================================================================
 * El CPU solo ve 30 KB de RAM ($0800-$7FFF), pero el chip de PSRAM tiene
 * 4 MB. Hay dos formas de llegar al resto:
 *
 *   VENTANA: $E000-$EFFF (4 KB) muestra el banco que se elija (0-1023). Está
 *     siempre activa y no le quita nada al programa: es una zona que antes
 *     estaba vacía. Se usa como memoria normal (punteros, memcpy...).
 *       ps_window(200);  PS_WIN_BASE[i] = x;   // banco 200 = $0C8000
 *   PUERTO: un puntero de 22 bits y un registro de datos que avanza solo.
 *       ps_seek(0x100000UL);  ps_write(buf, 512);   // RAM -> PSRAM
 *       ps_seek(0x100000UL);  ps_read(buf, 512);    // PSRAM -> RAM
 *
 * Dirección física = banco * 4096 + desplazamiento. Los bancos 0-7
 * ($000000-$007FFF) SON la RAM normal del CPU: usar del banco 8 ($008000) en
 * adelante (PS_FREE). Al encender la placa solo los primeros 32 KB están a
 * cero; el resto tiene basura. El reset (S1) vuelve al banco 8 y pone el
 * puntero a 0, pero no borra nada.
 *
 * Con el puerto, usar LDA/STA absolutos: una lectura fantasma del 6502
 * (STA PS_DATA,X, INC PS_DATA...) también cuenta como acceso. Una IRQ que
 * use el puerto o la ventana debe guardar y restaurar el puntero o el banco.
 * ========================================================================= */
#ifndef PSRAM_H
#define PSRAM_H

#include <stdint.h>

#define PS_BYTES     0x400000UL     /* 4 MB                                  */
#define PS_BANK_SIZE 4096u          /* bancos de la ventana                  */
#define PS_BANKS     1024u
#define PS_FREE      0x008000UL     /* primer byte libre (banco 8)           */
#define PS_WIN_BASE  ((uint8_t *)0xE000)

void     ps_seek(uint32_t dir);                   /* puntero del puerto     */
uint32_t ps_tell(void);
void     ps_write(const void *src, uint16_t n);   /* RAM -> PSRAM, avanza   */
void     ps_read(void *dst, uint16_t n);          /* PSRAM -> RAM, avanza   */
void     ps_fill(uint8_t v, uint16_t n);          /* rellena, avanza        */
/* PSRAM -> mapa o atributos de la VRAM, avanza. vdir = ($D801 << 8) | $D800:
 * 0x0000 + fila*64 + col (mapa) o 0x4000 + fila*64 + col (atributos).
 * No pasar del final del área (2 KB). ~22 ciclos por byte. */
void     ps_to_vram(uint16_t vdir, uint16_t n);
void     ps_window(uint16_t banco);               /* $E000-$EFFF = banco    */

/* Registros, para usarlos sin llamada */
#define PS_WIN   (*(volatile uint16_t *)0xC060)   /* banco (10 bits)       */
#define PS_PTR_L (*(volatile uint16_t *)0xC063)   /* puntero bits 15:0     */
#define PS_PTR_H (*(volatile uint8_t  *)0xC065)   /* puntero bits 21:16    */
#define PS_DATA  (*(volatile uint8_t  *)0xC066)   /* dato y puntero + 1    */
#define PS_PEEK  (*(volatile uint8_t  *)0xC067)   /* dato sin mover        */

#endif /* PSRAM_H */
