#!/usr/bin/env python3
"""
gen.py - Genera data.c / data.h de la demo AURORA.

  python tools/gen.py <font_c64.h>

<font_c64.h>: la fuente 8x8 del C64 (96 caracteres desde $20), por ejemplo
EmuladorFpga6502/src/video/font_c64.h. Solo se usa para las letras de los
sprites y el logo; data.c se guarda en el repositorio ya generado.

Genera:
  - sin256: seno de 256 pasos, -127..127
  - font_spr: 64 letras ($20-$5F) como patrones de sprite de 2 planos, con
    degradado vertical (arriba color 3, centro 1, abajo 2)
  - logo: mapa de bits de "6502" (32x8 celdas)
  - bars_rgb: 24 colores RGB444 de las barras (3 barras x 8 tonos)
  - plasma_rgb: 48 colores RGB444 (degradado ciclico)
  - rainbow: 16 colores RGB444 (arco iris ciclico)
  - la cancion (acordes, bajo, bateria, melodia) y la tabla de frecuencias SID
"""
import math
import re
import sys

out_c = []
out_h = []


def arr(tipo, nombre, valores, por_linea=16, fmt='{}'):
    out_h.append('extern const %s %s[%d];' % (tipo, nombre, len(valores)))
    out_c.append('const %s %s[%d] = {' % (tipo, nombre, len(valores)))
    for i in range(0, len(valores), por_linea):
        out_c.append('    ' + ', '.join(fmt.format(v) for v in valores[i:i + por_linea]) + ',')
    out_c.append('};')
    out_c.append('')


def rgb(r, g, b):
    """r, g, b en 0..1 -> RGB444"""
    q = lambda x: max(0, min(15, int(round(x * 15))))
    return (q(r) << 8) | (q(g) << 4) | q(b)


def hsv(h, s, v):
    h = h % 1.0
    i = int(h * 6)
    f = h * 6 - i
    p, q, t = v * (1 - s), v * (1 - f * s), v * (1 - (1 - f) * s)
    return [(v, t, p), (q, v, p), (p, v, t), (p, q, v), (t, p, v), (v, p, q)][i % 6]


# ---------------------------------------------------------------- fuente
src = open(sys.argv[1], encoding='utf-8').read()
font = [int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]{2})', src.split('{', 1)[1])]
assert len(font) >= 96 * 8, len(font)


def glifo(ch):
    i = ord(ch) - 0x20
    return font[i * 8:i * 8 + 8]


# ---------------------------------------------------------------- seno
sin256 = [int(round(127 * math.sin(2 * math.pi * i / 256))) for i in range(256)]
arr('signed char', 'sin256', sin256)

# ---------------------------------------------------------------- letras-sprite
# fila 0-2 color 3, 3-4 color 1, 5-7 color 2
col_fila = [3, 3, 3, 1, 1, 2, 2, 2]
p0, p1 = [], []
for c in range(0x20, 0x60):
    g = glifo(chr(c))
    for y in range(8):
        k = col_fila[y]
        p0.append(g[y] if k in (1, 3) else 0)
        p1.append(g[y] if k in (2, 3) else 0)
arr('unsigned char', 'font_p0', p0, fmt='0x{:02X}')
arr('unsigned char', 'font_p1', p1, fmt='0x{:02X}')

# ---------------------------------------------------------------- logo "6502"
# 4 letras de 8x8 pixeles; cada pixel es una celda. Fila r = 32 bits.
logo = []
for y in range(8):
    fila = 0
    for ch in '6502':
        fila = (fila << 8) | glifo(ch)[y]
    logo.extend([(fila >> 24) & 0xFF, (fila >> 16) & 0xFF, (fila >> 8) & 0xFF, fila & 0xFF])
arr('unsigned char', 'logo_bits', logo, fmt='0x{:02X}')

# ---------------------------------------------------------------- colores
bars = []
for base in [(1.0, 0.25, 0.05), (0.15, 1.0, 0.45), (0.35, 0.45, 1.0)]:
    for s in range(8):          # 0 oscuro .. 7 brillante (con brillo blanco al final)
        k = (s + 1) / 8.0
        w = max(0.0, (s - 5) / 3.0)    # los dos ultimos tonos tiran a blanco
        bars.append(rgb(*(min(1, c * k + w * 0.6) for c in base)))
arr('unsigned int', 'bars_rgb', bars, fmt='0x{:03X}')

plasma = []
for i in range(48):
    h = i / 48.0
    r, g, b = hsv(0.62 + 0.45 * math.sin(2 * math.pi * h), 0.85, 0.35 + 0.65 * (0.5 + 0.5 * math.sin(2 * math.pi * h * 2)))
    plasma.append(rgb(r, g, b))
arr('unsigned int', 'plasma_rgb', plasma, fmt='0x{:03X}')

rainbow = [rgb(*hsv(i / 16.0, 0.9, 1.0)) for i in range(16)]
arr('unsigned int', 'rainbow', rainbow, fmt='0x{:03X}')
rainbow_d = [rgb(*hsv(i / 16.0, 1.0, 0.5)) for i in range(16)]
arr('unsigned int', 'rainbow_d', rainbow_d, fmt='0x{:03X}')

# ---------------------------------------------------------------- SID
CLK = 27e6 / 28            # reloj del SID de la placa (27 MHz / 28)
freqs = []
for n in range(128):
    f = 440.0 * 2 ** ((n - 69) / 12.0)
    v = int(round(f * 16777216 / CLK))
    freqs.append(min(v, 0xFFFF))
arr('unsigned int', 'sid_freq', freqs, fmt='0x{:04X}')

NOTAS = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def nota(s):
    m = re.fullmatch(r'([A-G])(#?)(\d)', s)
    return 12 * (int(m.group(3)) + 1) + NOTAS[m.group(1)] + (1 if m.group(2) else 0)


# acordes: raiz (para el bajo, octava 2) y 3 notas (octava 4)
ACORDES = {
    'Am': ('A2', ['A4', 'C5', 'E5']),
    'F':  ('F2', ['F4', 'A4', 'C5']),
    'C':  ('C3', ['G4', 'C5', 'E5']),
    'G':  ('G2', ['G4', 'B4', 'D5']),
    'E':  ('E2', ['G#4', 'B4', 'E5']),
}
orden = list(ACORDES)
ch_root, ch_n = [], []
for k in orden:
    r, ns = ACORDES[k]
    ch_root.append(nota(r))
    ch_n.extend(nota(x) for x in ns)
arr('unsigned char', 'chord_root', ch_root)
arr('unsigned char', 'chord_notes', ch_n)

# bajo (16 filas por compas): desplazamiento sobre la raiz, 255 = nada
_ = 255
BASS = [
    [0, _, 12, _, 0, _, 12, _, 0, _, 12, _, 7, _, 12, _],       # 0: octavas
    [0, _, 0, 12, _, 0, 12, _, 0, _, 0, 12, _, 7, 10, 12],      # 1: con sincopa
]
arr('unsigned char', 'bass_pat', sum(BASS, []))

# bateria: 0 nada, 1 bombo, 2 caja, 3 charles
DRUM = [
    [3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 3, 0],           # 0: intro, solo charles
    [1, 0, 3, 0, 2, 0, 1, 3, 1, 0, 3, 0, 2, 0, 3, 3],           # 1: ritmo
    [1, 0, 3, 1, 2, 0, 3, 1, 1, 3, 1, 0, 2, 3, 2, 2],           # 2: relleno
]
arr('unsigned char', 'drum_pat', sum(DRUM, []))

# melodia: 8 corcheas por compas ('-' sostiene, '.' silencio) -> 16 filas
# fila: 0 = nada nuevo, 1 = silencio, >= 2 = nota MIDI
MEL = [
    'C5 - A4 - C5 D5 C5 A4',
    'B4 - G4 - B4 C5 D5 -',
    'E5 - - - D5 C5 B4 C5',
    'A4 - - - . . E4 G4',
    'A4 - C5 - F5 - E5 D5',
    'D5 - B4 - G4 - B4 D5',
    'E5 - G5 - E5 D5 C5 B4',
    'G#4 - B4 - E5 - D5 B4',
]
mel = []
for barra in MEL:
    for tok in barra.split():
        if tok == '-':
            mel += [0, 0]
        elif tok == '.':
            mel += [1, 0]
        else:
            mel += [nota(tok), 0]
arr('unsigned char', 'mel_pat', mel)

# cancion: compases (acorde, bajo, bateria, melodia, arpegio en voz 2)
#   bajo 255 = sin bajo; melodia 255 = sin melodia (voz 2 arpegia)
A = ['Am', 'F', 'C', 'G']
B = ['F', 'G', 'Am', 'Am', 'F', 'G', 'C', 'E']
song = []
for c in A:                                   # intro: arpegio y charles
    song.append((c, 255, 0, 255))
for vuelta in range(2):                       # A
    for i, c in enumerate(A + A):
        song.append((c, 0, 2 if i == 7 else 1, 255))
for i, c in enumerate(B):                     # B con melodia
    song.append((c, 1, 2 if i == 7 else 1, i))
for i, c in enumerate(A + A):                 # A2
    song.append((c, 1, 2 if i == 7 else 1, 255))
for i, c in enumerate(B):                     # B
    song.append((c, 1, 2 if i == 7 else 1, i))
SONG_LOOP = 4
flat = []
for c, b, d, m in song:
    flat += [orden.index(c), b, d, m]
arr('unsigned char', 'song', flat)
out_h.append('#define SONG_BARS %d' % len(song))
out_h.append('#define SONG_LOOP %d' % SONG_LOOP)

# ---------------------------------------------------------------- salida
hdr = '/* data.h - generado por tools/gen.py. No editar a mano. */\n#ifndef DATA_H\n#define DATA_H\n\n'
open('data.h', 'w', encoding='utf-8').write(hdr + '\n'.join(out_h) + '\n\n#endif\n')
open('data.c', 'w', encoding='utf-8').write('/* data.c - generado por tools/gen.py. No editar a mano. */\n#include "data.h"\n\n'
                                             + '\n'.join(out_c))
print('data.c / data.h: %d tablas, cancion de %d compases' % (len(out_h) - 2, len(song)))
