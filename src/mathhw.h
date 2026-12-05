/* ===========================================================================
 * mathhw.h - Multiplicador y divisor por hardware del core ($C050-$C05F)
 * ===========================================================================
 * Necesita el bitstream con la unidad (Fase 23). Un producto de 16x16 bits o
 * una división de 16 bits por software en cc65 cuesta cientos de ciclos; aquí
 * cuesta lo que la llamada (~60 ciclos) o casi nada con las macros.
 *
 * Funciones (src/mathhw.s):
 */
#ifndef MATHHW_H
#define MATHHW_H

#include <stdint.h>

uint32_t hw_mul16(uint16_t a, uint16_t b);   /* a * b, 32 bits sin signo      */
int32_t  hw_muls16(int16_t a, int16_t b);    /* a * b, 32 bits con signo      */
uint16_t hw_div16(uint16_t a, uint16_t b);   /* a / b  (b = 0 -> 0xFFFF)      */
uint16_t hw_mod16(uint16_t a, uint16_t b);   /* a % b  (b = 0 -> a)           */
int16_t  hw_divs16(int16_t a, int16_t b);    /* a / b con signo, como en C    */
int16_t  hw_mods16(int16_t a, int16_t b);    /* a % b con signo, como en C    */

/* Registros, para usarlos sin llamada (lo más rápido):
 *     MU_CTRL = 0; MU_A = x; MU_B = 10;  cociente = MU_Q; resto = MU_R;
 * Con MU_CTRL = 1, A y B son con signo (producto y división).
 * El resultado está listo en cuanto se escribe el último operando.
 * Una IRQ que use la unidad debe guardar y restaurar A, B y CTRL. */
#define MU_A     (*(volatile uint16_t *)0xC050)  /* operando A               */
#define MU_B     (*(volatile uint16_t *)0xC052)  /* operando B               */
#define MU_P     (*(volatile uint32_t *)0xC054)  /* producto A*B (32 bits)   */
#define MU_PLO   (*(volatile uint16_t *)0xC054)  /* 16 bits bajos del producto */
#define MU_Q     (*(volatile uint16_t *)0xC058)  /* cociente A/B             */
#define MU_R     (*(volatile uint16_t *)0xC05A)  /* resto A%B                */
#define MU_CTRL  (*(volatile uint8_t  *)0xC05C)  /* bit0 = con signo; R: bit6 B=0 */

#endif /* MATHHW_H */
