#!/usr/bin/env python3
"""
gen_twister.py - Rebanadas del twister de AURORA (escena 6).

  python tools/gen_twister.py [salida.dat] [preview.ppm]

Un twister es una columna de seccion cuadrada que gira. Cada linea de la
pantalla es un corte horizontal de la columna, y lo unico que cambia de una
linea a otra es el angulo del corte. Por eso basta dibujar una vez cada corte
(una "rebanada" de 1 pixel de alto) en el mapa: la tabla de scroll Y por linea
elige que rebanada ve cada linea y la tabla X la mueve de lado.

Las caras opuestas son iguales (dos colores alternos), asi que media vuelta
(180 grados) en 128 rebanadas cubre todos los angulos: 128 lineas del mapa =
16 filas de tiles de 13 celdas (104 pixeles de ancho). Cada tile elige una de
7 paletas de 3 colores, optimizadas con k-means; los repetidos se comparten.

Formato de TWIST.DAT (little endian):
  0  'TWS1'
  4  rebanadas, ancho (celdas), filas de tiles, paletas
  8  tiles (16 bits)                  10-15 reservado
  16 paletas: n x 3 colores RGB444 (16 bits)
     paletas del agua: las mismas, oscuras y azuladas (n x 3 x 16 bits)
     patrones: tiles x 16 bytes (plano 0 [8], plano 1 [8])
     mapa: filas x ancho x 2 bytes (tile, atributo)
  Tile k: k < 128 -> tile 128+k del banco 0; si no, tile k-128 del banco 1.
"""
import math
import struct
import sys

N_SL = 128             # rebanadas en 180 grados
CELLS = 13             # ancho en celdas
PX = CELLS * 8         # 104 pixeles
ROWS = N_SL // 8       # 16 filas de tiles
HALF = 34.0            # medio lado del cuadrado (ancho maximo 2*34*sqrt2 = 96)
PAL_IDS = [0, 1, 2, 4, 5, 6, 7]   # la 3 no: su color 3 es BG_COLOR
MAX_TILES = 384
SS = 6                 # muestras por pixel


def norm(v):
    l = math.sqrt(sum(x * x for x in v))
    return tuple(x / l for x in v)


LUZ = norm((-0.40, 0.30, -0.80))         # izquierda, arriba, hacia la camara
BASE = [(1.00, 0.42, 0.08), (0.12, 0.38, 1.00)]   # caras pares naranjas, impares azules


def textura(cara, u):
    """Clase del pixel en u (0..1 a lo ancho de la cara): 0 = canto oscuro
    (transparente: se ve el fondo), 1 = color de la cara, 3 = franja clara."""
    if u < 0.05 or u > 0.95:
        return 0
    if cara == 0:
        return 3 if 0.44 < u < 0.56 else 1
    return 3 if 0.22 < u < 0.30 or 0.70 < u < 0.78 else 1


def caras(theta):
    """Esquinas de la seccion y el brillo de cada cara (0..1)."""
    r = HALF * math.sqrt(2)
    esq = []
    for k in range(4):
        a = theta + math.radians(45 + 90 * k)
        esq.append((r * math.cos(a), r * math.sin(a)))
    brillo = []
    for k in range(4):
        na = theta + math.radians(90 + 90 * k)
        nx, nz = math.cos(na), math.sin(na)
        brillo.append(0.12 + 0.88 * max(0.0, nx * LUZ[0] + nz * LUZ[2]))
    return esq, brillo


def rebanada(theta):
    """PX pixeles: clase 0 (vacio o canto), 1 (cara naranja), 2 (cara azul),
    3 (franja), por mayoria entre SS muestras."""
    esq, _ = caras(theta)
    fila = []
    for px in range(PX):
        votos = [0, 0, 0, 0]
        for s in range(SS):
            x = px + (s + 0.5) / SS - PX / 2
            mejor = None
            for k in range(4):
                (x0, z0), (x1, z1) = esq[k], esq[(k + 1) % 4]
                if x1 == x0:
                    continue
                t = (x - x0) / (x1 - x0)
                if not 0.0 <= t <= 1.0:
                    continue
                z = z0 + (z1 - z0) * t
                if mejor is None or z < mejor[0]:
                    mejor = (z, k, t)
            if mejor is None:
                votos[0] += 1
                continue
            _, k, t = mejor
            c = textura(k & 1, t)
            votos[2 if c == 1 and (k & 1) else c] += 1
        fila.append(max(range(4), key=lambda i: (votos[i], i)))
    return fila


def color(base, b):
    """Color de una cara con brillo b, con un toque de blanco si esta muy iluminada."""
    w = max(0.0, b - 0.75) * 1.6
    return tuple(min(1.0, c * b + w) for c in base)


def agua(c):
    r, g, b = c
    return (r * 8 // 16, g * 9 // 16 + 1, min(15, b * 10 // 16 + 3))


def rgb444(c):
    r, g, b = (max(0, min(15, int(round(v)))) for v in c)
    return (r << 8) | (g << 4) | b


def kmeans(pts, k, iters=20):
    cent = [pts[0]]
    while len(cent) < k:
        cent.append(max(pts, key=lambda p: min((p[0] - c[0]) ** 2 + (p[1] - c[1]) ** 2 for c in cent)))
    for _ in range(iters):
        g = [[] for _ in range(k)]
        for p in pts:
            g[min(range(k), key=lambda i: (p[0] - cent[i][0]) ** 2 + (p[1] - cent[i][1]) ** 2)].append(p)
        cent = [tuple(sum(q[j] for q in gi) / len(gi) for j in range(2)) if gi else cent[i]
                for i, gi in enumerate(g)]
    return cent


def main():
    salida = sys.argv[1] if len(sys.argv) > 1 else 'TWIST.DAT'
    prev = sys.argv[2] if len(sys.argv) > 2 else None
    img = [rebanada(math.pi * i / N_SL) for i in range(N_SL)]
    # brillo de la cara naranja y de la azul visibles en cada fila de tiles
    # (con el angulo del centro de la fila): las 8 rebanadas comparten paleta
    pares = []
    for ty in range(ROWS):
        th = math.pi * (ty * 8 + 3.5) / N_SL
        esq, br = caras(th)
        vis = [k for k in range(4) if math.sin(th + math.radians(90 + 90 * k)) < 0]
        ba = max(br[k] for k in vis if k % 2 == 0)
        bb = max(br[k] for k in vis if k % 2 == 1)
        pares.append((ba, bb))
    cent = kmeans(pares, len(PAL_IDS))
    fila_pal = [min(range(len(cent)), key=lambda i: (p[0] - cent[i][0]) ** 2 + (p[1] - cent[i][1]) ** 2)
                for p in pares]
    print('filas -> paleta', fila_pal, file=sys.stderr)
    pals = []
    for ba, bb in cent:
        w = 0.55 + 0.45 * max(ba, bb)
        pals.append([tuple(v * 15 for v in color(BASE[0], ba)),
                     tuple(v * 15 for v in color(BASE[1], bb)),
                     (15 * w, 15 * w, 13 * w)])
    patrones = {}
    lista = []
    mapa = [(0, 0)] * (ROWS * CELLS)
    for ty in range(ROWS):
        for cx in range(CELLS):
            p0, p1 = [0] * 8, [0] * 8
            for y in range(8):
                for x in range(8):
                    k = img[ty * 8 + y][cx * 8 + x]
                    if k & 1:
                        p0[y] |= 0x80 >> x
                    if k & 2:
                        p1[y] |= 0x80 >> x
            if not any(p0 + p1):
                continue
            clave = bytes(p0 + p1)
            if clave not in patrones:
                patrones[clave] = len(lista)
                lista.append(clave)
            k = patrones[clave]
            pid = PAL_IDS[fila_pal[ty]]
            mapa[ty * CELLS + cx] = (128 + k, pid) if k < 128 else (k - 128, pid | 0x08)
    print('tiles unicos:', len(lista), 'de', MAX_TILES, file=sys.stderr)
    assert len(lista) <= MAX_TILES, 'demasiados tiles'
    out = bytearray(b'TWS1')
    out += bytes([N_SL, CELLS, ROWS, len(PAL_IDS)])
    out += struct.pack('<H', len(lista)) + bytes(6)
    for pal in pals:
        for c in pal:
            out += struct.pack('<H', rgb444(c))
    for pal in pals:
        for c in pal:
            out += struct.pack('<H', rgb444(agua(tuple(int(round(v)) for v in c))))
    for clave in lista:
        out += clave
    for tile, attr in mapa:
        out += bytes([tile, attr])
    open(salida, 'wb').write(out)
    print('%s: %d bytes' % (salida, len(out)), file=sys.stderr)
    if prev:                                    # las 128 rebanadas, 2x de ancho y 4x de alto
        with open(prev, 'wb') as fp:
            fp.write(b'P6\n%d %d\n255\n' % (PX * 2, N_SL * 4))
            for y in range(N_SL):
                pal = pals[fila_pal[y // 8]]
                fila = b''.join(bytes([0, 0, 24]) * 2 if k == 0 else
                                bytes(int(round(v)) * 17 for v in pal[k - 1]) * 2 for k in img[y])
                fp.write(fila * 4)


main()
