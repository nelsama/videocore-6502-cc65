/* music.c - Motor de musica SID de AURORA
 *
 * Voz 1: bajo (pulso 25 %) por el filtro paso-bajo resonante; el corte sube y
 *        baja con un seno lento.
 * Voz 2: arpegio del acorde (pulso con PWM) o, en las partes B, la melodia
 *        (diente de sierra con vibrato).
 * Voz 3: bateria sintetizada (bombo, caja, charles: secuencias de forma de onda
 *        y frecuencia) y, entre golpes, el arpegio cuando la voz 2 canta.
 * 6 frames por fila, 16 filas por compas (150 BPM a 60 Hz). Los 6 LEDs del
 * puerto 2 hacen de vumetro con ENV_MAX ($D41F).
 */
#include <stdint.h>
#include "data.h"
#include "music.h"

#define SID(r)   (*(volatile uint8_t *)(0xD400 + (r)))
#define LEDS     (*(volatile uint8_t *)0xC001)
#define LEDS_DIR (*(volatile uint8_t *)0xC003)

uint8_t music_vol = 15;

static uint8_t tick, row, bar;
static uint8_t ch, bassp, drump, melb;
static uint8_t frame;
static uint8_t dkind, dstep;          /* bateria en curso (0 = ninguna) */
static uint8_t v3arp;                 /* voz 3 arpegiando                */
static uint8_t lnote, lage;           /* melodia                          */
static uint16_t pw2 = 0x0400;
static int8_t  pwd = 24;
static uint8_t fphase;

/* bateria: pares (control, frecuencia alta), terminada en control con gate 0 */
static const uint8_t drum_kick[]  = { 0x81, 0x28, 0x11, 0x12, 0x11, 0x0B, 0x11, 0x08, 0x11, 0x06, 0x10, 0x00 };
static const uint8_t drum_snare[] = { 0x81, 0x30, 0x41, 0x12, 0x81, 0x2A, 0x81, 0x24, 0x81, 0x1E, 0x80, 0x00 };
static const uint8_t drum_hat[]   = { 0x81, 0xF0, 0x81, 0xC8, 0x80, 0x00 };
static const uint8_t * const drums[] = { 0, drum_kick, drum_snare, drum_hat };

static const uint8_t led_bar[8] = { 0x00, 0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x3F };

static void freq(uint8_t v, uint16_t f) {
    SID(v) = (uint8_t)f;
    SID(v + 1) = (uint8_t)(f >> 8);
}

static uint8_t arp_note(void) {
    uint8_t i = frame & 3;
    if (i == 3) return chord_notes[ch * 3] + 12;
    return chord_notes[ch * 3 + i];
}

void music_init(void) {
    uint8_t i;
    for (i = 0; i < 0x19; i++) SID(i) = 0;
    /* voz 1: bajo */
    SID(0x02) = 0x00; SID(0x03) = 0x04;   /* pulso 25 % */
    SID(0x05) = 0x0A; SID(0x06) = 0x00;   /* A0 D10 S0 R0 */
    /* voz 2: arpegio / melodia */
    SID(0x0C) = 0x00; SID(0x0D) = 0xA6;   /* A0 D0 S10 R6 */
    /* voz 3: bateria / arpegio */
    SID(0x10) = 0x00; SID(0x11) = 0x08;
    SID(0x13) = 0x00; SID(0x14) = 0xA0;   /* A0 D0 S10 R0 */
    /* filtro: paso-bajo, resonancia 11, solo la voz 1 */
    SID(0x17) = 0xB1;
    SID(0x18) = 0x10 | 15;
    LEDS_DIR = 0x00;
    tick = row = bar = 0;
    frame = 0;
    dkind = 0;
    music_vol = 15;
}

void music_stop(void) {
    uint8_t i;
    for (i = 0; i < 0x19; i++) SID(i) = 0;
    LEDS = 0;
}

static void new_row(void) {
    uint8_t v;
    const uint8_t *s;
    if (row == 0) {
        s = &song[bar * 4];
        ch = s[0]; bassp = s[1]; drump = s[2]; melb = s[3];
        if (melb == 255) {                 /* voz 2 arpegia */
            SID(0x0C) = 0x00; SID(0x0D) = 0xA6;
            SID(0x0B) = 0x41;
        }
    }
    /* bajo */
    if (bassp != 255) {
        v = bass_pat[bassp * 16 + row];
        if (v != 255) {
            freq(0x00, sid_freq[chord_root[ch] + v]);
            SID(0x04) = 0x40;
            SID(0x04) = 0x41;
        }
    }
    /* bateria */
    v = drum_pat[drump * 16 + row];
    if (v) {
        dkind = v;
        dstep = 0;
        SID(0x12) = 0x00;                  /* reinicia el gate */
    }
    /* melodia */
    if (melb != 255) {
        v = mel_pat[melb * 16 + row];
        if (v >= 2) {
            lnote = v; lage = 0;
            SID(0x0C) = 0x26; SID(0x0D) = 0xA8;
            freq(0x07, sid_freq[lnote]);
            SID(0x0B) = 0x20;
            SID(0x0B) = 0x21;
        } else if (v == 1) {
            SID(0x0B) = 0x20;
        }
    }
}

void music_tick(void) {
    const uint8_t *d;
    uint16_t f;
    int8_t s;

    if (tick == 0) new_row();

    /* voz 2 */
    if (melb == 255) {
        freq(0x07, sid_freq[arp_note()]);
        pw2 += pwd;
        if (pw2 > 0x0E00 || pw2 < 0x0200) pwd = (int8_t)-pwd;
        SID(0x09) = (uint8_t)pw2; SID(0x0A) = (uint8_t)(pw2 >> 8);
    } else if (lage < 255) {
        ++lage;
        if (lage > 10) {                   /* vibrato */
            f = sid_freq[lnote];
            s = sin256[(uint8_t)(frame << 4)];
            f += (int16_t)s * (int16_t)(f >> 9) / 64;
            freq(0x07, f);
        }
    }

    /* voz 3: bateria y, entre golpes, arpegio si la voz 2 canta */
    if (dkind) {
        d = drums[dkind] + dstep * 2;
        SID(0x12) = d[0];
        SID(0x0F) = d[1];
        SID(0x0E) = 0;
        if ((d[0] & 1) == 0) dkind = 0;
        else ++dstep;
        v3arp = 0;
    } else if (melb != 255) {
        freq(0x0E, sid_freq[arp_note()] >> 1);
        if (!v3arp) { SID(0x12) = 0x41; v3arp = 1; }
    }

    /* filtro: el corte del bajo respira */
    ++fphase;
    SID(0x16) = (uint8_t)(0x38 + (sin256[fphase] >> 2));
    SID(0x18) = 0x10 | music_vol;

    /* vumetro en los LEDs */
    LEDS = led_bar[SID(0x1F) >> 5];

    ++frame;
    if (++tick == 6) {
        tick = 0;
        if (++row == 16) {
            row = 0;
            if (++bar == SONG_BARS) bar = SONG_LOOP;
        }
    }
}
