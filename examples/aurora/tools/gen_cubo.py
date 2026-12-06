#!/usr/bin/env python3
"""
gen_cubo.py - Fotogramas del cubo con texturas de AURORA (escena 5).

  python tools/gen_cubo.py <font_c64.h> [salida.dat] [preview.ppm]

Dibuja por ray casting un cubo con texturas e iluminacion que gira sobre el eje
vertical, inclinado hacia la camara para que se vea la tapa. Las cuatro caras
laterales son iguales y la tapa tiene simetria de 90 grados, asi que basta un
cuarto de vuelta en bucle para que parezca un giro continuo.

Cada fotograma se reduce a tiles de 8x8 en 2 bits por pixel (color 0 =
transparente): cada tile elige una de 6 paletas de 3 colores, optimizadas
entre todas (k-means por tiles). Los tiles repetidos se comparten.

Formato de CUBO.DAT (little endian):
  0  'CUB1'
  4  fotogramas, ancho (celdas), alto (celdas), paletas
  8  tiles (16 bits)                  10-15 reservado
  16 paletas: n x 3 colores RGB444 (16 bits)
     patrones: tiles x 16 bytes (plano 0 [8], plano 1 [8])
     mapas: fotogramas x alto x ancho x 2 bytes (tile, atributo)
  Tile k: k < 128 -> tile 128+k del banco 0; si no, tile k-128 del banco 1.
  El atributo ya lleva la paleta, el bit BANK1 y PRIO (tapa a los sprites).
"""
import math
import re
import struct
import sys

N_FRAMES = 8           # un cuarto de vuelta (11,25 grados por paso)
CELLS = 8              # 8x8 celdas = 64x64 pixeles
PX = CELLS * 8
PAL_IDS = [0, 1, 2, 4, 5, 6]   # paletas de fondo (la 3 no: su color 3 es BG_COLOR)
MAX_TILES = 384
TILT = math.radians(-28)       # negativo: la camara mira desde arriba
LIGHT = (-0.45, 0.55, 0.70)

# ------------------------------------------------------------------ fuente
src = open(sys.argv[1], encoding='utf-8').read()
FONT = [int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]{2})', src.split('{', 1)[1])]


def glyph_px(ch, x, y):
    if not (0 <= x < 8 and 0 <= y < 8):
        return 0
    return (FONT[(ord(ch) - 0x20) * 8 + y] >> (7 - x)) & 1


# ------------------------------------------------------------------ texturas (u, v en 0..1)
def tex_side(u, v):
    tu, tv = int(u * 32), int(v * 32)
    tu, tv = min(tu, 31), min(tv, 31)
    if tu < 2 or tu > 29 or tv < 2 or tv > 29:              # marco
        return (0.55, 0.95, 1.0)
    if tu == 2 or tu == 29 or tv == 2 or tv == 29:
        return (0.10, 0.30, 0.55)
    # "65" arriba y "02" abajo, 8x8 cada letra, centrado
    gx, gy = tu - 8, tv - 7
    if 0 <= gx < 16 and 0 <= gy < 18:
        ch = ('65' if gy < 9 else '02')[gx // 8]
        if glyph_px(ch, gx % 8, gy % 9 if gy < 9 else gy - 9):
            t = (gy % 9) / 8.0
            return (1.0, 0.85 - 0.45 * t, 0.15 + 0.10 * t)
    # pistas de circuito
    if (tu + tv) % 6 == 0 or (tu - tv) % 6 == 0:
        return (0.12, 0.45, 0.50)
    return (0.05, 0.12, 0.30)


def tex_top(u, v):
    du, dv = abs(u - 0.5), abs(v - 0.5)
    r = max(du, dv)                                          # anillos cuadrados
    if r > 0.46:
        return (0.55, 0.95, 1.0)
    k = int(r * 14)
    anillos = [(1.0, 0.35, 0.85), (0.55, 0.15, 0.75), (0.25, 0.10, 0.55),
               (0.95, 0.55, 0.20), (0.60, 0.25, 0.10), (0.35, 0.12, 0.30), (0.15, 0.05, 0.25)]
    c = anillos[k % len(anillos)]
    if abs(du - dv) < 0.035:                                 # diagonales
        return tuple(min(1.0, x + 0.35) for x in c)
    return c


# ------------------------------------------------------------------ ray casting
def norm(v):
    l = math.sqrt(sum(x * x for x in v))
    return tuple(x / l for x in v)


L = norm(LIGHT)


def render(theta):
    """Devuelve PX x PX pixeles: None (fondo) o (r, g, b)."""
    ct, sti = math.cos(theta), math.sin(theta)
    cx, sx = math.cos(TILT), math.sin(TILT)
    # mundo -> cubo: rotacion inversa (primero inclinacion en X, luego giro en Y)
    def to_cube(p):
        x, y, z = p
        y, z = y * cx + z * sx, -y * sx + z * cx            # deshace la inclinacion
        x, z = x * ct - z * sti, x * sti + z * ct           # deshace el giro
        return (x, y, z)
    cam = (0.0, 0.0, -8.0)
    escala = 1.0 / 18.0                                      # mundo por pixel (en z = 0)
    img = []
    for py in range(PX):
        fila = []
        for px in range(PX):
            acc = [0.0, 0.0, 0.0]
            n = 0
            for sy in (0.25, 0.75):
                for sx_ in (0.25, 0.75):
                    wx = (px + sx_ - PX / 2) * escala
                    wy = (PX / 2 - (py + sy)) * escala
                    d = norm((wx, wy, 8.0))
                    o = to_cube(cam)
                    dd = to_cube(d)
                    hit = None
                    tmin, tmax = -1e9, 1e9
                    eje = -1
                    for a in range(3):
                        if abs(dd[a]) < 1e-9:
                            if abs(o[a]) > 1:
                                tmin = 1e9
                            continue
                        t1, t2 = (-1 - o[a]) / dd[a], (1 - o[a]) / dd[a]
                        if t1 > t2:
                            t1, t2 = t2, t1
                        if t1 > tmin:
                            tmin, eje = t1, a
                        tmax = min(tmax, t2)
                    if tmin < tmax and tmin > 0 and eje >= 0:
                        p = tuple(o[k] + dd[k] * tmin for k in range(3))
                        sign = 1 if p[eje] > 0 else -1
                        nl = [0, 0, 0]
                        nl[eje] = sign
                        # normal en el mundo (giro y luego inclinacion)
                        nx, ny, nz = nl
                        nx, nz = nx * ct + nz * sti, -nx * sti + nz * ct
                        ny, nz = ny * cx - nz * sx, ny * sx + nz * cx
                        # luz desde delante, arriba y a la izquierda (la camara mira a +z)
                        luz = 0.30 + 0.70 * max(0.0, nx * L[0] + ny * L[1] - nz * L[2])
                        if eje == 1:
                            u, v = (p[0] + 1) / 2, (p[2] + 1) / 2
                            c = tex_top(u, v)
                        else:
                            if eje == 0:
                                u = (1 + p[2] * sign) / 2
                            else:
                                u = (1 - p[0] * sign) / 2
                            v = (1 - p[1]) / 2
                            c = tex_side(u, v)
                        hit = tuple(min(1.0, ch * luz) for ch in c)
                    if hit:
                        for k in range(3):
                            acc[k] += hit[k]
                        n += 1
            fila.append(tuple(x / n for x in acc) if n >= 2 else None)
        img.append(fila)
    return img


# ------------------------------------------------------------------ cuantizacion
def q4(c):
    return tuple(max(0, min(15, int(round(x * 15)))) for x in c)


def dist(a, b):
    return (a[0] - b[0]) ** 2 * 3 + (a[1] - b[1]) ** 2 * 4 + (a[2] - b[2]) ** 2 * 2


def kmeans(puntos, k, iters=8):
    pts = list(puntos)
    if not pts:
        return [(0, 0, 0)] * k
    # inicio: los mas separados
    cent = [pts[0]]
    while len(cent) < k:
        cent.append(max(pts, key=lambda p: min(dist(p, c) for c in cent)))
    for _ in range(iters):
        grupos = [[] for _ in range(k)]
        for p in pts:
            grupos[min(range(k), key=lambda i: dist(p, cent[i]))].append(p)
        for i in range(k):
            if grupos[i]:
                n = len(grupos[i])
                cent[i] = tuple(sum(p[j] for p in grupos[i]) / n for j in range(3))
    return cent


def tile_err(px, pal):
    return sum(min(dist(p, c) for c in pal) for p in px if p is not None)


def main():
    salida = sys.argv[2] if len(sys.argv) > 2 else 'CUBO.DAT'
    prev = sys.argv[3] if len(sys.argv) > 3 else None
    frames = []
    for f in range(N_FRAMES):
        frames.append(render(math.radians(90.0 * f / N_FRAMES)))
        print('fotograma', f, file=sys.stderr)
    # tiles con pixeles (RGB en 0..15)
    tiles = []                               # (frame, cy, cx, [64 pixeles])
    for f, img in enumerate(frames):
        for cy in range(CELLS):
            for cx in range(CELLS):
                px = []
                for y in range(8):
                    for x in range(8):
                        c = img[cy * 8 + y][cx * 8 + x]
                        px.append(None if c is None else tuple(v * 15 for v in c))
                tiles.append((f, cy, cx, px))
    llenos = [t for t in tiles if any(p is not None for p in t[3])]
    # paletas: agrupar tiles por color medio y k-means de 3 colores por grupo
    medias = []
    for t in llenos:
        v = [p for p in t[3] if p is not None]
        medias.append(tuple(sum(p[j] for p in v) / len(v) for j in range(3)))
    grupos_c = kmeans(medias, len(PAL_IDS), 6)
    asign = [min(range(len(PAL_IDS)), key=lambda i: dist(m, grupos_c[i])) for m in medias]
    pals = [None] * len(PAL_IDS)
    for it in range(4):
        for i in range(len(PAL_IDS)):
            pix = [p for t, a in zip(llenos, asign) if a == i for p in t[3] if p is not None]
            pals[i] = kmeans(pix[::2] if len(pix) > 4000 else pix, 3, 6)
            pals[i] = [tuple(round(x) for x in c) for c in pals[i]]
        asign = [min(range(len(PAL_IDS)), key=lambda i: tile_err(t[3], pals[i])) for t in llenos]
        err = sum(tile_err(t[3], pals[a]) for t, a in zip(llenos, asign))
        print('iteracion', it, 'error', int(err), file=sys.stderr)
    # patrones
    patrones = {}
    lista = []
    mapas = [[(0, 0)] * (CELLS * CELLS) for _ in range(N_FRAMES)]
    imgq = [[[None] * PX for _ in range(PX)] for _ in range(N_FRAMES)]
    for t, a in zip(llenos, asign):
        f, cy, cx, px = t
        pal = pals[a]
        p0, p1 = [0] * 8, [0] * 8
        for i, p in enumerate(px):
            y, x = divmod(i, 8)
            if p is None:
                continue
            k = min(range(3), key=lambda j: dist(p, pal[j])) + 1
            if k & 1:
                p0[y] |= 0x80 >> x
            if k & 2:
                p1[y] |= 0x80 >> x
            imgq[f][cy * 8 + y][cx * 8 + x] = pal[k - 1]
        clave = bytes(p0 + p1)
        if clave not in patrones:
            patrones[clave] = len(lista)
            lista.append(clave)
        k = patrones[clave]
        if k < 128:
            tile, attr = 128 + k, PAL_IDS[a]
        else:
            tile, attr = k - 128, PAL_IDS[a] | 0x08
        mapas[f][cy * CELLS + cx] = (tile, attr | 0x80)
    print('tiles unicos:', len(lista), 'de', MAX_TILES, file=sys.stderr)
    assert len(lista) <= MAX_TILES, 'demasiados tiles'
    out = bytearray(b'CUB1')
    out += bytes([N_FRAMES, CELLS, CELLS, len(PAL_IDS)])
    out += struct.pack('<H', len(lista)) + bytes(6)
    for pal in pals:
        for c in pal:
            r, g, b = (max(0, min(15, int(v))) for v in c)
            out += struct.pack('<H', (r << 8) | (g << 4) | b)
    for clave in lista:
        out += clave
    for m in mapas:
        for tile, attr in m:
            out += bytes([tile, attr])
    open(salida, 'wb').write(out)
    print('%s: %d bytes' % (salida, len(out)), file=sys.stderr)
    if prev:                                   # tira de fotogramas cuantizados
        w = PX * N_FRAMES
        with open(prev, 'wb') as fp:
            fp.write(b'P6\n%d %d\n255\n' % (w, PX))
            for y in range(PX):
                for f in range(N_FRAMES):
                    for x in range(PX):
                        c = imgq[f][y][x]
                        fp.write(bytes([0, 0, 24]) if c is None else bytes(int(v) * 17 for v in c))


main()
