/* music.h - Motor de musica SID de AURORA */
#ifndef MUSIC_H
#define MUSIC_H
#include <stdint.h>

extern uint8_t music_vol;        /* volumen 0-15 (para el fundido final) */
void music_init(void);
void music_tick(void);           /* una vez por frame                    */
void music_stop(void);

#endif
