/* fx_end.c - Escena 6: creditos
 *
 * Cada linea de texto tiene su propia paleta y aparece subiendo el brillo de
 * su color, una tras otra. El titulo recorre el arco iris. Abajo, el scroller
 * de saludos. Al final la musica baja de volumen y la imagen se funde a negro.
 */
#include "common.h"
#include "music.h"

typedef struct { uint8_t row; uint8_t pal; uint16_t rgb; const char *s; } linea_t;

static const linea_t lineas[] = {
    {  4, 0, 0xFFF, "A U R O R A" },
    {  7, 1, 0xFFF, "UNA DEMO PARA LA TANG NANO 9K" },
    {  9, 2, 0x9DF, "CPU 6502 A 3,375 MHZ" },
    { 10, 4, 0x9DF, "VIDEO: TILES, SPRITES, IRQ, FUNDIDO" },
    { 11, 5, 0x9DF, "SONIDO: SID 6581 POR EL HDMI" },
    { 13, 6, 0xFD6, "TODO CABE EN LOS 30 KB DE RAM" },
    { 17, 7, 0xFFF, "GRACIAS POR MIRAR!" },
};
#define N_LIN (sizeof(lineas) / sizeof(lineas[0]))
#define T_LIN 50          /* frames entre lineas  */
#define T_SUBE 30         /* frames de cada subida */

static const char texto[] =
    "                     SALUDOS A QUIENES TODAVIA PROGRAMAN EN ENSAMBLADOR, "
    "A LOS QUE SUELDAN SUS PROPIAS PLACAS Y A LA ESCENA DEMO DEL C64, "
    "QUE ENSENO QUE CON POCO SE PUEDE HACER MUCHO ...     ";

static uint16_t escala(uint16_t rgb, uint8_t n) {          /* n = 0..15 */
    uint8_t r = (uint8_t)((rgb >> 8) & 15), g = (uint8_t)((rgb >> 4) & 15), b = (uint8_t)(rgb & 15);
    r = (uint8_t)(r * n / 15); g = (uint8_t)(g * n / 15); b = (uint8_t)(b * n / 15);
    return (uint16_t)((r << 8) | (g << 4) | b);
}

void end_init(void) {
    uint8_t i;
    map_clear();
    for (i = 0; i < N_LIN; ++i) {
        text_center(lineas[i].row, lineas[i].s, lineas[i].pal);
        pal(BGE(lineas[i].pal, 3), 0x000);
    }
    map_upload();
    pal(15, 0x000);
    for (i = 0; i < 8; ++i) {
        pal(SPE(i, 1), rainbow[i * 2]);
        pal(SPE(i, 2), rainbow_d[i * 2]);
        pal(SPE(i, 3), 0xFFF);
    }
    scroller_start(texto, 10);
}

void end_frame(void) {
    uint8_t i, n;
    uint16_t t0;

    for (i = 0; i < N_LIN; ++i) {
        t0 = 30 + i * T_LIN;
        if (st < t0) break;
        n = (st - t0 >= T_SUBE) ? 15 : (uint8_t)((st - t0) / 2);
        if (i == 0 && n == 15) pal(BGE(0, 3), rainbow[(st >> 2) & 15]);
        else pal(BGE(lineas[i].pal, 3), escala(lineas[i].rgb, n));
    }
    /* la musica se apaga en los ultimos 2,5 s */
    if (st > 960 - 150) {
        n = (uint8_t)((st - (960 - 150)) / 10);
        music_vol = (uint8_t)(n > 15 ? 0 : 15 - n);
    }
    scroller_step(0, 212, 2);
    vc_oam_commit();
}
