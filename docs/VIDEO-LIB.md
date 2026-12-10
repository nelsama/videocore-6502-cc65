# Biblioteca del Core de Vídeo (`vc`)

Librería para **C** (cc65) escrita en **ensamblador** para programar juegos
sobre el Core de Vídeo del computador 6502 (Sipeed Tang Nano 9K / Gowin GW1NR-9).
Implementa todas las capacidades del core: tiles + tilemap, sprites (OAM), scroll,
split de raster, modo texto, colisión sprite↔tile y sprite↔sprite, paletas
programables, fundido, IRQ de vídeo y el multiplicador/divisor del core.

> **Referencia de hardware:** el comportamiento del core (registros, semántica,
> paletas, límites) se documenta en el *Manual de Programación del Core de Vídeo*
> (v3.4, hardware `6502_board_v3`), incluido en este repositorio como
> [`07-MANUAL-PROGRAMACION.md`](07-MANUAL-PROGRAMACION.md). Esta librería lo refleja
> y encapsula su API; no se necesita conocer el VHDL del core.

## Archivos

| Archivo | Rol |
|---------|-----|
| `src/video.h` | API pública: registros, constantes y prototipos |
| `src/mathhw.h` | Multiplicador/divisor por hardware (`hw_mul16`, `hw_div16`...) |
| `src/vc.inc`, `src/vc_zp.inc` | Registros, constantes y Zero Page comunes (asm) |
| `src/*.s` | Un módulo en ensamblador por función o grupo que comparte código |
| `output/vc.lib` | Biblioteca estática reutilizable |

## Compilación

```bash
make          # compila la BIBLIOTECA -> output/vc.lib
make test     # ejecuta los tests (sim65)
make clean
```

Los **ejemplos** tienen su propio makefile (cada uno en su carpeta); enlazan
contra `../../output/vc.lib`. Por ejemplo:

```bash
cd examples/demo && make     # -> examples/demo/output/demo.bin
```

Ajusta `CC65_HOME` si tu cc65 no está en `D:/cc65`:

```bash
make CC65_HOME=C:/ruta/a/cc65
```

## Áreas de la VRAM (modelo mental)

El core **no tiene framebuffer**: la imagen se genera al vuelo a partir de **4 áreas
lógicas** de memoria de vídeo, que se seleccionan con `$D801`. La librería las
gestiona por ti (`vc_*`); solo necesitas conocerlas para **calcular presupuestos**
(cuántos patrones te caben, cuánta VRAM usas):

| Área | Tamaño | Qué guarda | Funciones típicas |
|------|--------|-----------|-------------------|
| **Tilemap** | 2048 celda(s) | qué tile va en cada celda del mundo 64×32 | `vc_put_cell` |
| **Atributos** | 2048 celda(s) | paleta (0-7), banco de tiles, flips, prioridad y sólido por celda | `vc_set_cell_attr` |
| **Patrones de fondo** | 512 patrones (2 bancos de 256) | los dibujos de los tiles (8×8, 2bpp) | `vc_load_bg_pattern`, `vc_load_bg_pattern_bank` |
| **OAM** | 240 B (48 sprites) | X / Y / TILE / FLAGS / COLL de cada sprite | `vc_sprite_set` |
| **Patrones de sprite** | 256 patrones | los dibujos de los sprites (8×8, 2bpp) | `vc_load_spr_pattern` |

> ⚠️ **Los patrones de sprite 0-2 NO arrancan vacíos.** Al encender, el core graba
> en ellos tres formas de demo (**cara, rombo y X**). No están reservados: **los 256
> patrones (0-255) son utilizables**, pero **sobrescribe 0-2** antes de mostrar
> sprites. Un setup de VRAM los deja **a cero** (`vc_clear_vram()` te sirve).
>
> Lo mismo pasa con los **tiles de fondo 0-7** (traen texturas de demo).

> **Banco de patrones vs OAM:** el **banco de patrones** son los *dibujos*
disponibles; la **OAM** (48 sprites) son los sprites *colocados* en pantalla. Cada
entrada de la OAM tiene un campo `TILE` que dice cuál de los dibujos usa. Varios
sprites pueden compartir el mismo patrón. (Ver el aviso de límite real en
"Sprites (OAM)" más abajo.)
>
> Detalle completo de direcciones y del encoding de `$D801` en el **manual del core,
> §2.4**. Como usuario de la biblioteca normalmente **no tocas `$D800`/`$D801` a
> mano**: la librería encapsula el puerto indirecto y la dirección alta.

## Uso en un programa nuevo

```c
#include <stdint.h>
#include "video.h"
#include "romapi.h"      /* ROM API del monitor (opcional) */

int main(void) {
    vc_wait_ready();          /* 1. esperar inicialización de VRAM */
    vc_wait_vblank();

    vc_clear_vram();          /* 2. limpiar VRAM (setup por hardware) */
    vc_put_str(2, 2, "HOLA MUNDO");

    while (1) {
        vc_wait_vblank();     /* 3. actualizar SOLO en VBLANK */
        /* ... mover sprites, scroll, HUD ... */
        vc_wait_vblank_end();
    }
    return 0;                 /* al retornar, el monitor recupera el control */
}
```

Enlaza con `output/vc.lib` y usa `config/programa.cfg` como configuración del
linker. Para construir el binario a mano:

```bash
cl65 -t none -O --cpu 6502 -I src -I include -o build/prog.o -c src/prog.c
ld65 -C config/programa.cfg -o output/prog.bin build/prog.o output/vc.lib \
     D:/cc65/lib/none.lib
```

---

## API por bloques

### Sincronización

| Función | Descripción |
|---------|-------------|
| `vc_wait_ready()` | Espera `VIDEO_READY=1` (obligatorio al arrancar) |
| `vc_wait_vblank()` | Espera a **entrar** en VBLANK |
| `vc_wait_vblank_end()` | Espera a **salir** de VBLANK |
| `vc_status()` | Lee `$D803` (bits `VC_STATUS_*`) |
| `vc_wait_setup()` | Espera a que termine el setup de VRAM (`$D817` bit0 `BUSY=0`) |

### Limpieza de VRAM (recomendado al arrancar)

Tras `VIDEO_READY`, la VRAM ya viene inicializada por el hardware (**tilemap a
`$20` = espacios, atributos a 0, fuente cargada**). Aun así, si vas a construir
tu propio mundo, limpia para partir de un estado conocido:

```c
vc_clear_vram();   /* setup por hardware: limpia VRAM + recarga la fuente */
```

`vc_clear_vram()` usa el **setup de VRAM por hardware** del core (`$D816`/`$D817`),
la misma máquina que inicializa la VRAM al arrancar. Limpia tilemap y atributos,
borra los patrones de fondo 0-7 y de sprite 0-2, **vuelve a expandir la fuente de texto**
y deshabilita los 48 sprites. Todo en **~120-275 µs** (en vez del bucle celda a
celda, que tardaría ~ms). Es la forma recomendada de **cambiar de escena**.

> ⚠️ **`vc_clear_vram()` borra solo los patrones de fondo 0-7 y de sprite 0-2.**
> Los de fondo 8-31 y 128-255 y los de sprite 3-127 **se conservan** (si quieres
> vaciarlos, `vc_clear_bg_patterns()`/`vc_clear_spr_patterns()`). El
> setup **recarga la fuente** `$20-$7F` automáticamente, así que el texto sigue
> disponible tras limpiar. **Pero si habías dibujado tus propios tiles en
> `$20-$7F`, se pierden** (ese rango siempre vuelve a ser la fuente).
>
> Mientras el setup corre (`BUSY=1`), las **escrituras del CPU a VRAM/OAM se
> ignoran**; `vc_clear_vram()` **espera a que termine** antes de retornar, así que
> puedes dibujar tu mundo justo después.

Funciones individuales (no usan el setup; control fino):

| Función | Descripción |
|---------|-------------|
| `vc_clear_vram()` | Setup HW: limpia tilemap+attrs+patrones bg 0-7/spr 0-2, recarga fuente, OAM off |
| `vc_fill_tilemap(tile)` | Rellena las 2048 celdas del tilemap con `tile` |
| `vc_clear_attr()` | Atributos a 0 (paleta 0, sin flags) |
| `vc_clear_bg_patterns()` | Los 512 patrones de fondo (los dos bancos) a 0 ⚠️ borra la fuente (recuperable con `vc_clear_vram()`) |
| `vc_clear_spr_patterns()` | Los 256 patrones de sprite a 0 |
| `vc_clear_oam()` | Deshabilita los 48 sprites |

> Llama `vc_clear_vram()` **después** de `vc_wait_ready()` y carga tus tiles
> **después** de limpiar.

> **Regla de oro:** mueve sprites, escribe OAM/VRAM y scroll **durante el
> VBLANK**, o verás sprites "partidos" a mitad de frame. Dispara el setup de
> VRAM en VBLANK para evitar el rasgado de ~1 frame mientras limpia.

#### Por qué VBLANK (y qué NO pasa si te lo saltas)

Es el malentendido más común, así que conviene ser exacto (manual del core §1.1):

- **La VRAM no se corrompe.** Las escrituras del CPU y las lecturas del barrido van
  por puertos distintos de la misma memoria de doble puerto. Un valor escrito
  **nunca** se mezcla con otro ni queda a medias.
- **Lo que sí ocurre es *tearing*** (desgarro): la parte ya dibujada muestra el
  valor viejo y la que falta por dibujar el nuevo → un corte horizontal visible.
- **La OAM tampoco es "más segura".** También se lee al vuelo, así que escribir un
  sprite a mitad de frame lo deja **partido**.

| Qué escribes | ¿Hace falta VBLANK? |
|---|---|
| Tilemap / patrones que cambian de golpe (cambio de pantalla) | SÍ, o se ve el corte |
| Scroll, paletas, bandas | SÍ (se leen al inicio de frame) |
| OAM (posición de sprites) | SÍ |
| Rellenar la pantalla **antes** de mostrarla | No importa, nadie la ve aún |

**Única excepción real:** mientras `init_done='0'` (arranque y durante un `SETUP`),
las escrituras del CPU **se ignoran**. Por eso `vc_clear_vram()` espera a
`VIDEO_READY` antes de devolver.

> ⚠️ **El emulador no reproduce el tearing.** Renderiza por frame completo, así que
> una escritura fuera de VBLANK se ve siempre "correcta" al depurar. No concluyas
> que tu código está bien por eso: el sprite partido o el corte horizontal solo
> aparecen en el hardware real.

### Escritura a VRAM (puerto indirecto)

```c
vc_write(area_dir_hi, addr, data);   /* genérico */
```

Macro sin llamada (más rápida, úsala en bucles calientes):

```c
VC_WRITE(area, addr, data);
```

Áreas disponibles (`VC_AREA_*`): `TILEMAP`, `ATTR`, `PAT_BG0`, `PAT_BG1`,
`OAM`, `PAT_SPR0`, `PAT_SPR1`. La dirección alta (bits 2:0) se combina
automáticamente con el área.

### Fondo (tiles y tilemap)

| Función | Descripción |
|---------|-------------|
| `vc_put_cell(col,row,tile)` | Escribe el índice de tile en una celda |
| `vc_put_attr(col,row,attr)` | Escribe el atributo de una celda |
| `vc_set_cell_attr(col,row,paleta,flags)` | Atributo = paleta (0-7) + `VC_ATTR_*` |
| `vc_free_cell(col,row)` | Deja la celda vacía (tile 0, attr 0) |
| `vc_load_bg_pattern(tile,p0,p1)` | Carga un patrón 8×8 (2 planos) en el banco 0 |
| `vc_load_bg_pattern_bank(banco,tile,p0,p1)` | Igual, en el banco 0 o 1 (`tile` = 0-255 dentro del banco) |
| `vc_load_tiles(base,count,p0,p1)` | Carga `count` patrones consecutivos (banco 0) |
| `vc_load_tiles_bank(banco,base,count,p0,p1)` | Igual, en el banco elegido (sin cruzar de banco) |
| `vc_copy_tilemap(src)` | Copia 2048 bytes de RAM al tilemap |
| `vc_copy_attr(src)` | Copia 2048 bytes de RAM a los atributos |
| `vc_blit_screen(src)` | Copia 40×30 celdas (1200 B) al área visible |

Paletas de fondo (presets por defecto): `VC_BGPAL_0` (azul/cian/blanco),
`VC_BGPAL_1` (marrón/gris/blanco), `VC_BGPAL_2` (verdes), `VC_BGPAL_3` (gris/marrón/verde),
y `VC_BGPAL_4`..`VC_BGPAL_7` (al arrancar, copia de la 0-3).
Son índices de paleta reprogramables; ver *Colores: cómo se codifican*.

#### Flips y prioridad de celda (atributo)

Además de la paleta y `VC_ATTR_SOLID`, el atributo admite:

| Constante | Bit | Efecto |
|---|---|---|
| `VC_ATTR_FLIP_X` | 5 | El tile se dibuja volteado en horizontal |
| `VC_ATTR_FLIP_Y` | 6 | El tile se dibuja volteado en vertical |
| `VC_ATTR_PRIO` | 7 | Los píxeles opacos de la celda **tapan a los sprites**, aunque el sprite tenga `VC_SPR_PRIO = 0` |

```c
/* Un mismo dibujo de esquina sirve para las cuatro esquinas de un marco */
vc_put_cell(0,  1, T_ESQUINA); vc_set_cell_attr(0,  1, VC_BGPAL_1, 0);
vc_put_cell(39, 1, T_ESQUINA); vc_set_cell_attr(39, 1, VC_BGPAL_1, VC_ATTR_FLIP_X);
vc_put_cell(0, 28, T_ESQUINA); vc_set_cell_attr(0, 28, VC_BGPAL_1, VC_ATTR_FLIP_Y);
vc_put_cell(39,28, T_ESQUINA); vc_set_cell_attr(39,28, VC_BGPAL_1, VC_ATTR_FLIP_X | VC_ATTR_FLIP_Y);

/* Una columna en primer plano: el personaje pasa POR DETRAS */
vc_set_cell_attr(col, fila, VC_BGPAL_1, VC_ATTR_PRIO);
```

- La prioridad de celda solo gana donde el píxel del tile **no es color 0**: por los
  huecos transparentes se sigue viendo el sprite.
- Con `VC_SPR_PRIO` (en el sprite) el sprite va detrás de **todo** el fondo; con
  `VC_ATTR_PRIO` (en la celda) solo detrás de **esas** celdas. Se pueden combinar.
- Los flips no cambian la colisión: `VC_ATTR_SOLID` es por celda.
- Necesitan el core con 8+8 paletas y atributo completo; en un core anterior estos
  bits se ignoran.

#### 512 tiles: el banco de tiles (atributo bit 3)

Hay **512 patrones de fondo** en dos bancos de 256. El tilemap guarda un byte por
celda (los 8 bits bajos del tile) y el atributo aporta el noveno: `VC_ATTR_BANK1`.

| Banco | Tiles | Cómo se carga | En la celda |
|---|---|---|---|
| 0 | 0-255 (`$20`-`$7F` = fuente) | `vc_load_bg_pattern(t, …)` o `vc_load_bg_pattern_bank(0, t, …)` | atributo sin `VC_ATTR_BANK1` |
| 1 | 256-511 (**todo libre**) | `vc_load_bg_pattern_bank(1, t - 256, …)` | atributo con `VC_ATTR_BANK1` |

```c
/* Un tile de 0 a 511 en una celda */
uint16_t t = 300;
vc_load_bg_pattern_bank(1, (uint8_t)(t - 256), plano0, plano1);
vc_put_cell(col, fila, VC_TILE_LO(t));
vc_set_cell_attr(col, fila, VC_BGPAL_1, VC_TILE_BANK(t));   /* = VC_ATTR_BANK1 */
```

- El **banco 1 entero es para gráficos**: la fuente vive en el banco 0 y el setup
  (`vc_clear_vram`) no toca el banco 1.
- `VC_ATTR_BANK1` se combina con el resto de flags: `VC_ATTR_BANK1 | VC_ATTR_FLIP_X`…
- `vc_set_cell_attr` recorta la paleta a 0-7: un número de paleta mayor ya no puede
  activar `VC_ATTR_BANK1` por accidente.
- Necesita el core con 512 tiles; en uno anterior el bit se ignora y la celda muestra
  el tile del banco 0.

### Colores: cómo se codifican

El core **no usa RGB directo**: el color se resuelve en **dos capas** (modelo indexado,
como NES). Tú eliges un **índice** y una **paleta**; el RGB lo pone el hardware.

**1. El patrón guarda índices 0-3** (2 bits por píxel, repartidos en `plano0`/`plano1`):

```
color del pixel = (bit_plano1 << 1) | bit_plano0     ->  0..3
```

En los arrays de patrón, cada byte es una fila de 8 píxeles. El índice 0 del **fondo**
y de **sprite** es **transparente**.

**2. La paleta traduce índice -> RGB.** Hay **8 paletas de fondo y 8 de sprite**, en
**bancos separados**:

- **Fondo:** paletas 0-7 (constantes `VC_BGPAL_0`..`VC_BGPAL_7`), bits 2:0 del atributo.
- **Sprite:** paletas 0-7 (constantes `VC_SPPAL_0`..`VC_SPPAL_7`), bits 1:0 y bit 3 de FLAGS.

> ⚠️ **En FLAGS la paleta de sprite no es contigua**: el bit 2 es `VC_SPR_XBIT8`, así
> que el tercer bit de paleta va en el bit 3. Por eso `VC_SPPAL_4..7` valen
> `$08`-`$0B` (ya codificadas para FLAGS). Para un número calculado usa
> `VC_SPR_PAL(n)`. `vc_pal_set_spr`, `vc_pal_load_spr` y `VC_PAL_SPR` aceptan las
> dos formas (0-7 o `$08`-`$0B`). **No** hagas `flags = 5`: activaría `XBIT8`.

> ⚠️ **Los bancos son independientes.** Reprogramar una paleta de fondo **no** afecta
a las de sprite (ni al revés), aunque compartan el mismo número de paleta. Fondo y
sprite usan **entradas de paleta distintas** en el hardware (manual §4.2 y §4.4).

Las paletas 4-7 (fondo y sprite) **arrancan como copia de las 0-3**. Necesitan el core
con 8+8 paletas: en uno anterior se ven como las 0-3.

Los **nombres de las constantes son neutros** (`VC_BGPAL_*`, `VC_SPPAL_*`) porque las
paletas son **reprogramables**: su color no es fijo. Al arrancar valen estos **presets
por defecto** (manual del core §4):

| Paleta de SPRITE | color0 | color1 | color2 | color3 |
|------------------|--------|--------|--------|--------|
| 0 `VC_SPPAL_0` | — | piel `#FF8800` | marrón `#884400` | negro `#000000` |
| 1 `VC_SPPAL_1` | — | azul `#0000FF` | cian `#00FFFF` | blanco `#FFFFFF` |
| 2 `VC_SPPAL_2` | — | magenta `#FF00FF` | rojo `#FF0000` | blanco `#FFFFFF` |
| 3 `VC_SPPAL_3` | — | verde `#00FF00` | naranja `#FF8800` | blanco `#FFFFFF` |

| Paleta de FONDO | color0 | color1 | color2 | color3 (tinta de texto) |
|-----------------|--------|--------|--------|--------|
| 0 `VC_BGPAL_0` | — | azul | cian | blanco |
| 1 `VC_BGPAL_1` | — | marrón | gris | blanco |
| 2 `VC_BGPAL_2` | — | verde | verde oscuro | verde |
| 3 `VC_BGPAL_3` | — | gris | marrón | verde |

> Los colores de la tabla son **presets**: puedes reescribir cualquier entrada
> (ver *Paletas programables* más abajo) y entonces el nombre `VC_BGPAL_n`/`VC_SPPAL_n`
> seguirá identificando la **paleta n**, pero su color será el que hayas puesto.

**Cómo se usa:**

```c
/* FONDO: el patrón usa indices 0-3; la celda elige la paleta */
vc_load_bg_pattern(tile, plano0, plano1);            /* dibujo (indices 0-3) */
vc_set_cell_attr(col, row, VC_BGPAL_1, 0);           /* paleta 1 (preset: marrón/gris/blanco) */

/* SPRITE: el patron usa indices 0-3; FLAGS elige la paleta */
vc_load_spr_pattern(0, plano0, plano1);              /* dibujo (indices 0-3) */
s.flags = VC_SPPAL_0;                                /* paleta 0 (preset: piel/marrón/negro) */
```

> En resumen: **no escribes RGB en el patrón**. Compones el color con
> `indice (0-3)` + `paleta`. Para cambiar los colores de un dibujo sin redibujarlo,
> cambia la paleta (atributo de la celda o `FLAGS` del sprite) o **reprograma** la
> paleta, no el patrón.

### Paletas programables ($D813-$D815)

Las tablas de arriba son solo los **valores por defecto**. El hardware permite
**reescribir cualquier entrada de paleta** (12 bits **RGB444**), útil para fundidos,
parpadeos, paletas por nivel o tu propia paleta.

- **64 entradas** (el puntero `PAL_PTR` es de 6 bits):

  | Entradas | Banco | Paletas |
  |---|---|---|
  | 0-15 | fondo | 0-3 |
  | 16-31 | sprite | 0-3 |
  | 32-47 | fondo | 4-7 |
  | 48-63 | sprite | 4-7 |

  `VC_PAL_BG(pal,color)` y `VC_PAL_SPR(pal,color)` calculan la entrada; las funciones
  `vc_pal_set_*`/`vc_pal_load_*` lo hacen solas.
- Formato **RGB444** (un nibble por canal): `$F80` = `#FF8800`.
- El puntero **auto-incrementa** al escribir, así que cargar 4 colores seguidos es
  encadenar escrituras.

```c
/* Fijar UN color: paleta 1 de fondo, color 2, a naranja RGB444 = $F80 */
vc_pal_set_bg(1, 2, VC_RGB444(0xF, 0x8, 0x0));

/* Fijar un color de sprite: paleta 1, color 2 (amarillo) */
vc_pal_set_spr(1, 2, VC_RGB888(0x00FF00));   /* desde RGB888 */

/* Cargar los 4 colores de una paleta de fondo de golpe (array RGB444[4]) */
static const uint16_t mi_pal[4] = {
    VC_RGB444(0,0,0), VC_RGB444(0,0,0xA), VC_RGB444(0,0xC,0xF), VC_RGB444(0xF,0xF,0xF)
};
vc_pal_load_bg(0, mi_pal);

/* O al nivel mas bajo, moviendo el puntero a mano */
vc_pal_ptr(VC_PAL_SPR(2, 3));           /* entrada de sprite: paleta 2, color 3 */
vc_pal_set(VC_PAL_SPR(2, 3), 0x0F0);    /* escribe el color y auto-avanza */
```

Macros de color: `VC_RGB444(r,g,b)` (componentes 0-15), `VC_RGB888(0xRRGGBB)`,
`VC_PAL_BG(pal,color)`, `VC_PAL_SPR(pal,color)`.

> ⚠️ **El auto-incremento de `PAL_PTR` satura en 63**: tras escribir la entrada 63
> el puntero se queda ahí (no vuelve a 0). Para empezar de nuevo, recarga con
> `vc_pal_ptr(entrada)`. Ojo al encadenar: después de la entrada 15 viene la 16
> (sprite 0), no la 32 (fondo 4).

#### Color de fondo global (`BG_COLOR`)

`BG_COLOR` es lo que se ve en el **margen** y en el **fondo vacío** (tile con color 0
sin sprite detrás). No tiene registro propio: es la **entrada 15** del banco de fondo
(`VC_PAL_BGCOLOR`). Usa el helper dedicado:

```c
vc_set_bgcolor(VC_RGB888(0x000000)); /* fondo negro */
vc_set_bgcolor(VC_BG_COLOR_DEFAULT); /* volver al azul cielo por defecto ($48C) */
```

> ⚠️ La entrada 15 se comparte con el **color 3 de la paleta 3** del fondo: cambiar
> `BG_COLOR` también cambia los tiles que usen "paleta 3, color 3".
>
> Los **sprites NO se ven afectados**: usan un banco de paleta aparte (entradas
> 16-31, manual §4.2), así que su color 3 (entradas 19/23/27/31) es independiente
> de `BG_COLOR`.

> ⚠️ **Escribe las paletas en VBLANK** si cambias muchos colores a la vez: el motor
> aplica el color al vuelo, y hacerlo a mitad de frame puede mostrar una franja con
> el color viejo y otra con el nuevo.

#### Qué afecta reescribir una entrada de paleta

Una entrada de paleta **no pertenece a una sola cosa**: es el color que usan **todas
las celdas y sprites** que la referencien. Cambiarla cambia todo lo que caiga sobre
ella, de golpe y sin aviso.

**Paleta de FONDO** (entradas 0-15 = `paleta*4 + color`):

| Entrada | La usan |
|---|---|
| color 0 (0, 4, 8, 12) | **nada**: el color 0 del fondo es siempre transparente |
| color 1, 2, 3 | **tiles gráficos** **y** el **texto**, si su celda usa esa paleta |

- El **texto** usa una sola entrada: la que diga `$D818` (3 por defecto). Con
  `$D818 = 3`, el color del texto de cada celda es la entrada `paleta*4 + 3`.
- Los **tiles gráficos** usan cualquiera de los 4 colores de su paleta.

**Paleta de SPRITE** (entradas 16-31 y 48-63):

| Entrada | La usan |
|---|---|
| color 0 (16, 20, 24, 28) | **nada**: el color 0 del sprite es transparente |
| color 1, 2, 3 | **solo los sprites** |

**Ejemplo:** si un muro se dibuja con "paleta 1, color 1" (entrada 5) y cambias la
entrada 5 a verde para tener texto verde, **el muro también se vuelve verde**.

**Cómo evitarlo:**

1. Reserva **una paleta entera para el texto** y no la uses para gráficos (con 4
   paletas de fondo, dedica la 2 al texto y 0, 1 y 3 a gráficos).
2. Cambia las paletas **al cargar la pantalla**, no a mitad de partida.
3. Si tocas una entrada que usan gráficos, **redibuja** o acepta el cambio de color.

### Sprites (OAM)

```c
vc_sprite_t s = { x_lo, y, tile, flags, coll };
vc_sprite_set(spr, &s);                          /* escribir los 5 campos  */
vc_sprite_move(spr, x, y, VC_SPPAL_2);           /* mover con X de 9 bits  */
vc_sprite_disable(spr);                          /* ocultar                */
vc_sprite16_set(first, x, y, tile0, flags);      /* objeto 16x16 (4 sprites)*/
```

Flags: `VC_SPR_FLIP_Y`, `VC_SPR_FLIP_X`, `VC_SPR_PRIO`, `VC_SPR_SCALE2X`,
`VC_SPR_XBIT8`, paletas `VC_SPPAL_*`.

Puntos de colisión: `VC_COLL_TOPLEFT`, `VC_COLL_CENTER`, `VC_COLL_FEET`,
`VC_COLL_HEAD`, `VC_COLL_LEFT`, `VC_COLL_RIGHT`, o `VC_COLL_POINT(dx,dy)`.

> ⚠️ **`Y ≥ 248` solo desactiva el *dibujado*, NO la colisión.** El barrido del
> hardware recorre los sprites 0-31 sin filtrar por `Y` (los 32-47 solo cuentan con
> `Y < 240`), así que un sprite “aparcado”
> puede seguir activando `vc_solid_hit()`. Por eso `vc_sprite_disable()` y
> `vc_clear_oam()` **también ponen `X = 0`, `Y = 248`, `FLAGS = 0` y el `COLL_POINT`
> a `0`**. Dejando `X = 0` el punto cae en la **fila 31, columna 0**, fuera de
> pantalla; si se dejara la `X` donde murió el sprite, con `scroll_y ≠ 0` caería en
> la fila 0, que sí suele ser sólida.
>
> Sigue siendo tu responsabilidad **no marcar la fila 31 como sólida**: el hardware
> no la excluye.
>
> Si aparcas sprites a mano (escribiendo `Y` con `vc_oam_put`), limpia tú el campo
> `VC_OAM_COLL` y la `X`.
>
> ⚠️ **Sin recorte a pantalla (manual §10.3):** la celda de colisión se calcula sin
> comprobar que esté en los 320×240 visibles. Un sprite pegado al borde derecho
> (`X ≈ 316`, `dx = 7`) puede “colisionar” con la celda 40 (fuera de pantalla pero
> válida en el mapa). Y en vertical, `Y = 255` con `dx=7,dy=7` **envuelve** a la
> fila 0 (`255 + 7 → 6`). No confíes en `vc_solid_hit()` si el sprite va a salir.

> **CORREGIDO (v2.9) — el scroll se aplica igual que en el dibujado.** El barrido
> calcula la celda con `(X+dx+scroll_x)` y `(Y+dy+scroll_y)`, así que el flag se
> dispara justo con la celda que se ve debajo del sprite.
>
> ⚠️ **Única limitación: split de raster.** En el hardware el scroll es **una sola
> señal**: si usas bandas con scroll distinto (manual §11), la colisión usa el
> scroll de la **última banda dibujada** y solo acierta en esa. Sin split, es exacta.
> Medido en emulador: sin split la celda coincide el 100% de las veces; con split
> se observó un desfase de **19 columnas** (152 px) en la demo.
>
> Historia del fallo y su corrección en
> [`BUG-solid-hit-ignora-scroll.md`](BUG-solid-hit-ignora-scroll.md).

> ⚠️ **La X de un sprite se reparte en DOS campos del OAM.** Ocupa **9 bits
> (0-511)** porque la pantalla mide 320 px:
>
> | Parte | Dónde | Rango |
> |---|---|---|
> | Bits 7:0 | `X` (`+0`) | 0-255 |
> | Bit 8 | `FLAGS` (`+3`), **bit 2** (`VC_SPR_XBIT8`) | 0 o 1 |
>
> La Y **no** se parte: es un byte completo (0-255), de sobra para 240 px.
>
> En la API es **una sola coordenada** (`uint16_t`) y la librería la gestiona sola:
> `vc_sprite_move()` y `vc_sprite16_set()` calculan el bit 8 y lo llevan al
> `FLAGS` (esta última también cuando el cuadrante derecho de un 16×16 cruza de
> 255 a 256).
>
> **`vc_oam_put(spr, VC_OAM_X, v)` escribe SOLO 8 bits.** Si mueves a mano y
> cruzas 255→256, la X vuelve a 0 y el sprite salta a la mitad izquierda. Hay que
> escribir también el `FLAGS`. Usa `vc_sprite_move()` salvo que tengas un motivo
> para no hacerlo:
>
> ```c
> /* MAL: al pasar de x=255 a x=256, el sprite reaparece en x=0 */
> vc_oam_put(spr, VC_OAM_X, (uint8_t)x);
>
> /* BIEN: una sola llamada, gestiona el bit 8 */
> vc_sprite_move(spr, x, y, VC_SPPAL_2);
> ```
>
> `vc_sprite_set()` **no** calcula el bit 8 (`x_lo` es de 8 bits): si el sprite
> empieza en `x >= 256`, ponlo tú en `flags` con `VC_SPR_XBIT8`.

> `vc_load_spr_pattern(patron, ...)` maneja automáticamente la **dirección alta**
> (`dir_alta`, bits 2:0 de `$D801`) al escribir el patrón: `patron*8+fila` puede
> llegar a 2047 y la función reparte la dirección entre `$D800` y `$D801` por ti.
> Puedes escribir **cualquier patrón 0..255**. Ojo: **0-2 no arrancan vacíos** (el
> core graba ahí arte de demo al encender: cara, rombo y X), así que si los usas,
> **sobrescríbelos** con tu arte como cualquier otro. El setup de VRAM los deja a cero.

> **`VC_SPR_SCALE2X` duplica píxeles, no compone 4 patrones.** Un sprite 8×8 con ese
> flag ocupa **16×16** en pantalla leyendo **un único patrón** (cada fila y columna
> se repite). No lee `patron+1/+2/+3`. Para un 16×16 real (4 dibujos distintos) usa
> **4 sprites** de 8×8 (lo que hace `vc_sprite16_set`). El sprite 2× sigue ocupando
> **1 slot** de los 16 por línea.

> ⚠️ **`vc_sprite16_set()` fija `COLL = centro` (`$24`) en los 4 cuadrantes.**
> El centro **no es un punto neutro**: cae 4 px dentro del sprite y, si el objeto
> 16×16 cruza una fila sólida, dispara `vc_solid_hit()`. Como el flag es global,
> el rebote aparecería en **otro** sprite. Si ese objeto no debe colisionar,
> aparca su `COLL` después de cada llamada:
>
> ```c
> for (i = 0; i < 4; i++)
>     vc_oam_put((uint8_t)(first + i), VC_OAM_COLL, VC_COLL_POINT(0, 0));
> ```
>
> Y aun así su punto debe caer fuera de toda zona sólida: aparcar el `COLL` **no**
> desactiva la colisión por sí solo.

### Animación

Animar un sprite = **cambiar su campo `TILE`** entre varios patrones. Carga los
frames como patrones consecutivos y alterna el índice:

```c
/* frames en los patrones 8,9,10 */
vc_load_spr_pattern(8, f0_p0, f0_p1);
vc_load_spr_pattern(9, f1_p0, f1_p1);
vc_load_spr_pattern(10, f2_p0, f2_p1);

/* en el bucle, cada N frames: */
frame = (frame + 1) % 3;
vc_oam_put(spr, VC_OAM_TILE, 8 + frame);   /* TILE = patron del frame */
```

**Flip horizontal** (mirar a la izquierda) con `VC_SPR_FLIP_X` en los flags:

```c
uint8_t f = VC_SPPAL_2;
if (vx < 0) f |= VC_SPR_FLIP_X;
vc_sprite_move(spr, x, y, f);
```

> `vc_sprite_move()` preserva los flags que le pases (paleta, flips, escala,
> prioridad) y solo gestiona el bit 8 de X. El `FLIP_X` (bit 6) no se ve afectado.

Ver el ejemplo completo en [`examples/animation/`](../examples/animation/), que
incluye `piskel2c.py` para convertir archivos **Piskel** a los arrays C de
planos.

### Colisión

**Colisión sprite↔tile (hardware):**

```c
if (vc_solid_hit()) { /* algún sprite tocó un tile sólido este frame */ }
```

- `vc_solid_hit()` devuelve **`0` o `1`** (no la máscara `$20`) y es **global**:
  no dice cuál sprite chocó. Si tienes varios objetos, deduce cuál comparando su
  borde en RAM con la pared y rebota solo ese. Para un único objeto colisionador,
  el flag basta.
- Llega con **1 frame de latencia**: refleja el VBLANK anterior. Si tu sprite se
  mueve rápido (2 px/frame o más), clasifica el choque con la posición del frame
  anterior, no con la actual.

**Colisión sprite↔sprite (hardware):**

El core anota qué sprites tocaron a otro, píxel a píxel (un píxel opaco de cada uno en el
mismo punto), y lo publica al empezar el VBLANK:

```c
vc_wait_vblank();
if (vc_status() & VC_STATUS_SPR_HIT) {      /* algún choque en el frame anterior */
    if (vc_spr_hit(JUGADOR)) { /* el jugador tocó otro sprite */ }
}
```

- `vc_spr_hit(n)` devuelve distinto de 0 si el sprite `n` (0-47) tocó a otro. La
  máscara completa está en `VID_SPR_COLL[0..3]` (sprites 0-31, bit `n & 7` del byte
  `n >> 3`) y `VID_SPR_COLL2[0..1]` (sprites 32-47; `$D825` en medio es `FADE`).
- Refleja el **frame anterior** y no se borra al leer.
- Dice *quién* chocó, no *con quién*: para emparejarlos, compara cajas sólo entre los
  sprites marcados.
- Con tres sprites en el mismo píxel, sólo se marcan los dos de menor índice.
- Necesita el core con colisión sprite↔sprite (Fase 23); en uno anterior devuelve 0.

**Colisión sprite↔sprite (software, núcleo en asm):**

Para cajas que no coinciden con el dibujo, o para saber con quién chocó cada uno, la
biblioteca compara cajas AABB, con el núcleo en ensamblador (`src/box_*.s`, rápido):

```c
vc_box_t a, b;
vc_box_from_sprite(&a, ax, ay, 8);    /* caja 8x8 en (ax,ay)  */
vc_box_from_sprite(&b, bx, by, 16);   /* caja 16x16 en (bx,by)*/

if (vc_box_overlap(&a, &b)) {
    /* las dos cajas se solapan */
}

/* test puntual: ¿el centro de a cae dentro de b? */
if (vc_box_contains(&a, ax + 4, ay + 4)) { ... }
```

| Función | Descripción |
|---------|-------------|
| `vc_box_overlap(a, b)` | 1 si las cajas `a` y `b` se solapan (AABB) |
| `vc_box_contains(b, px, py)` | 1 si el punto `(px,py)` cae dentro de `b` |
| `vc_box_from_sprite(box, x, y, size)` | construye una caja cuadrada de `size` px (8/16/32) |

> **AABB:** dos cajas se consideran en colisión si sus rectángulos se solapan. El
> borde exacto **no** cuenta como colisión (cajas adyacentes no chocan).
>
> Se trabaja en píxeles lógicos (X 0-319, Y 0-239), sin signo (así se evitan los
> errores de la aritmética con signo).

> **Rendimiento:** comparar N objetos son N(N-1)/2 pares. Para muchos objetos,
> usa el test puntual (`vc_box_contains`) o agrupa por celdas.

Ejemplo completo en [`examples/collision/`](../examples/collision/).

### Scroll y bandas (split de raster)

```c
vc_set_scroll_x(200);        /* scroll banda media */
vc_set_scroll_y(0);
vc_set_raster(24, 216);      /* fin banda sup / fin banda media (0xFF = off) */
vc_set_band2_scroll(0, 0);   /* scroll de la banda superior (HUD fijo) */
vc_set_band3_scroll(0, 0);   /* scroll de la banda inferior */
```

### Tabla de scroll por línea

Un scroll X y/o Y **distinto en cada una de las 240 líneas**, que el hardware aplica solo
(sin gastar CPU durante la imagen): parallax de muchas franjas, ondas, carreteras.

| Función | Descripción |
|---|---|
| `vc_line_scroll_enable(ejes)` | Activa la tabla: `VC_LS_X`, `VC_LS_Y` o `VC_LS_X \| VC_LS_Y`; `0` = apagada |
| `vc_line_scroll_set(eje, linea, valor)` | Fija el scroll de una línea (`eje` = `VC_LS_X` o `VC_LS_Y`) |
| `vc_line_scroll_load(eje, primera, cuantas, valores)` | Carga `cuantas` líneas seguidas desde un array `uint16_t` |
| `vc_line_scroll_fill(eje, valor)` | Pone todas las líneas al mismo valor |

```c
static const uint8_t seno32[32] = { 8,10,11,12,14,15,15,16, /* ... */ };
static uint16_t onda[152 + 32];                       /* onda periódica */

vc_line_scroll_fill(VC_LS_X, 0);                      /* todo a 0 (cabecera quieta) */
vc_line_scroll_enable(VC_LS_X);                       /* solo el eje X */
for (;;) {
    vc_wait_vblank();
    vc_line_scroll_load(VC_LS_X, 24, 152, &onda[t & 31]);   /* onda animada */
    t++;
}
```

- Con la tabla de un eje activa, **ese eje ignora** `vc_set_scroll_*` y las bandas; el
  otro eje sigue como siempre (se pueden combinar).
- La tabla la conserva el hardware (no la borra `vc_clear_vram`); al salir de un juego,
  `vc_line_scroll_enable(0)`.
- `SOLID_HIT` usa en el VBLANK el scroll de la línea 239.
- Necesita el core con tabla por línea: en uno anterior no hace nada.

### Franjas en la tabla de scroll por línea (core Fase 28)

En un fondo de parallax casi todas las líneas repiten el valor de su franja. Con
`vc_line_scroll_run` cada franja es **una** escritura:

```c
vc_line_scroll_run(VC_LS_X, 0,   48, cielo_x);    /* líneas 0-47   */
vc_line_scroll_run(VC_LS_X, 48,  64, montes_x);   /* líneas 48-111 */
vc_line_scroll_run(VC_LS_X, 112, 88, suelo_x);    /* líneas 112-199 */
vc_line_scroll_load(VC_LS_X, 200, 40, agua);      /* el agua, línea a línea */
```

- `cuantas` = 0 significa 256. No pasa de la línea 255.
- Deja `LS_COUNT` en 1, que es lo que esperan `_set`, `_load` y `_fill`. Si escribes
  `VID_LS_COUNT` a mano, vuélvelo a 1 antes de usarlas.
- Con un core anterior solo se escribe la primera línea de la franja.
- Ejemplo: `examples/lsrun`.

### Leer la VRAM y escribir bloques (core Fase 27)

El puerto de la VRAM también se **lee**, y `$D82F` avanza solo después de cada acceso
(el paso se fija con `vc_vram_step`; 1 al arrancar, 64 = una celda hacia abajo):

```c
uint8_t t = vc_read(VC_AREA_TILEMAP, fila * 64 + col);   /* que tile hay en la celda */
if (vc_read(VC_AREA_ATTR, fila * 64 + col) & VC_ATTR_SOLID) { /* pared */ }

vc_write_n(VC_AREA_TILEMAP, fila * 64, linea, 40);       /* una fila entera */

vc_vram_step(64);                                        /* columna nueva del scroll */
vc_write_n(VC_AREA_TILEMAP, col, columna, 30);
vc_vram_step(1);
```

- Con la lectura, la VRAM puede ser el mapa del juego: no hace falta una copia en RAM
  para consultar qué hay en cada celda.
- En los patrones (`VC_AREA_PAT_BG`, `| VC_AREA_BANK1`, `VC_AREA_PAT_SPR`) los bloques
  van con los planos alternados: plano 0 y plano 1 de cada fila.
- Desde ensamblador: `LDA $D802` (sin avanzar) o `LDA/STA $D82F` (avanza). Con `$D82F`
  solo instrucciones absolutas: las indexadas y `INC`/`DEC` hacen lecturas fantasma.
- La OAM no se lee por el puerto (da 0): se lee `VC_OAM_SHADOW`.
- Las mismas funciones están en la ROM (monitor v3.10.0) y en `vcrom.lib`. Con un core
  anterior la lectura no responde. Ejemplo: `examples/vramport`.

### OAM sombra

La **OAM sombra** (`$D900`-`$D9EF`) es una copia de los 48 sprites (240 bytes, el mismo
formato que `vc_sprite_t`) que se **lee y se escribe** como memoria normal. `vc_oam_commit()`
(registro `$D81D`) pide al hardware que la pase entera a la OAM al **empezar el próximo
VBLANK**: el cambio es atómico (nunca se ven sprites a medio mover) y el CPU no se para.

**Opción A — usar la sombra como tabla de sprites** (recomendado: 0 bytes de RAM y
nada que copiar):

```c
VC_OAM_SHADOW[3].x_lo += 2;           /* se lee y se escribe como un array normal */
VC_OAM_SHADOW[3].y = y;
if (VC_OAM_SHADOW[3].y > 200) ...     /* las colisiones pueden leer de aquí */
vc_oam_commit();                      /* una vez por frame */
```

**Opción B — array propio en RAM** (código anterior, o si se quiere una copia):

```c
vc_sprite_t oam[VC_NUM_SPRITES];      /* la "OAM" del juego, en RAM */

/* durante el frame: modificar el array como cualquier variable */
oam[3].x_lo = x; oam[3].y = y; oam[3].flags = VC_SPPAL_2;

vc_oam_dma(oam);                      /* copia a la sombra + commit (~1 ms) */
```

- Se puede llamar en **cualquier momento del frame**, no hace falta esperar al VBLANK:
  el frame en curso no cambia y el siguiente sale con los 48 sprites nuevos.
- `vc_oam_dma(oam)` copia `VC_NUM_SPRITES` (48) sprites: declara el array con
  `VC_NUM_SPRITES`, no con 32.
- **Sprites 32-47** (core de 48 sprites): el reset y `vc_clear_vram()` los ocultan, y
  la copia solo los lleva desde que el programa escribe algo en `VC_OAM_SHADOW[32..47]`.
  Así un programa de 32 sprites no los ve nunca. Con el core de 32 sprites esas
  escrituras no hacen nada (solo se ven los 0-31). Ver el manual §6.6.
- La sombra arranca sin definir: rellénala entera (por ejemplo con `vc_oam_dma` o un
  bucle) antes del primer commit, con `y` ≥ 248 en los sprites sin usar.
- Al leer se obtiene la sombra (lo último escrito), no la OAM que se está dibujando.
- Varias llamadas antes del VBLANK equivalen a una. Si se llama durante el VBLANK, la
  copia espera al siguiente.
- Lo escrito por el puerto (`vc_sprite_move`, `vc_sprite_set`...) vale hasta la
  siguiente copia, que lo pisa: no mezcles los dos métodos en los mismos sprites.
- La X de 9 bits va como siempre: bit 8 en `flags` (`VC_SPR_XBIT8`).
- Necesita el core con OAM sombra: en uno anterior no hace nada.

### Fundido (`$D825`)

El core oscurece o aclara **toda la imagen** sin tocar las paletas, con 16 niveles.

```c
vc_fade_out(2);                  /* a negro: 15 pasos, 2 frames por paso (bloquea) */
cambiar_de_pantalla();
vc_fade_in(2);                   /* vuelve a la imagen normal */

vc_fade(VC_FADE_WHITE);          /* destello: a blanco ... */
vc_fade_out(1);
vc_fade_in(1);                   /* ... y vuelta */
```

| Función | Descripción |
|---------|-------------|
| `vc_fade(valor)` | Escribe el registro: nivel 0-15 (0 = normal, `VC_FADE_MAX` = negro o blanco), `\| VC_FADE_WHITE` para ir a blanco |
| `vc_fade_out(frames)` | Sube el nivel hasta 15, un paso cada `frames` VBLANK (0 = 1). Bloquea |
| `vc_fade_in(frames)` | Baja el nivel hasta 0 |
| `vc_fade_level` | Último valor escrito (con el bit de blanco) |

- El nivel nuevo se aplica al empezar el VBLANK siguiente.
- `vc_fade_out` y `vc_fade_in` esperan el VBLANK leyendo `STATUS`, sin IRQ. Para
  fundir **sin parar el juego**, llama a `vc_fade(n)` una vez por frame dentro del bucle
  (como hace `examples/fade`).
- El monitor v3.6.1 deja el fundido en 0 al volver de un programa.
- Necesita el core con fundido (Fase 24); en uno anterior no hace nada.

### IRQ de vídeo

Necesita el core con IRQ de vídeo y el **monitor v3.6.0** o posterior, que salta por un
vector en RAM (`$077E`).

```c
#include "video.h"

vc_irq_install();                 /* manejador + IRQ de VBLANK, y CLI */
for (;;) {
    uint8_t n = vc_wait_frame();  /* espera un VBLANK; devuelve los frames pasados */
    mover(n);                     /* velocidad constante aunque el bucle se retrase */
    dibujar();
}
```

| Función | Descripción |
|---------|-------------|
| `vc_irq_install()` | Guarda el vector anterior, instala el manejador, activa la IRQ de VBLANK y hace `CLI` |
| `vc_wait_frame()` | Espera al siguiente VBLANK y devuelve cuántos han pasado desde la llamada anterior (1 si el bucle cabe en un frame) |
| `vc_frames` | Contador de frames (`volatile uint8_t`), +1 en cada VBLANK |
| `vc_irq_line(linea, rutina)` | Llama a `rutina` al empezar la línea lógica `linea` (0-239); `rutina = 0` la apaga |
| `vc_irq_remove()` | Apaga las IRQ de vídeo y restaura el vector anterior |

- A diferencia de `vc_wait_vblank()`, `vc_wait_frame()` **no pierde un VBLANK** si el
  bucle tarda más de un frame: lo cuenta la IRQ.
- Las IRQ que no son de vídeo (UART, timer) se pasan al vector anterior.
- La rutina de `vc_irq_line()` se ejecuta **dentro de la IRQ**: tiene que estar en
  ensamblador y no usar el runtime de C (pila de cc65, `ptr1`, `tmp1`...). A, X e Y ya
  están guardados. El cambio que haga (paleta, scroll) se nota desde la mitad de esa
  línea: pide la línea anterior si tiene que afectar a la línea entera. Para un scroll
  distinto por línea es mejor la tabla por línea, que no gasta CPU.
- No hace falta llamar a `vc_irq_remove()` antes de volver al monitor: éste apaga las IRQ
  de vídeo y restaura su vector.

```asm
; rutina de línea: cambia el color de fondo a partir de la línea 120
.export _raya
_raya:  lda #15
        sta $D813        ; PAL_PTR = 15 (BG_COLOR)
        lda #$0F
        sta $D814        ; azul
        lda #$00
        sta $D815        ; escribe la entrada
        rts
```
```c
extern void raya(void);
vc_irq_line(119, raya);
```

### Multiplicador y divisor (`mathhw.h`)

El core trae una unidad de multiplicar y dividir en `$C050`-`$C05F`. Con `mathhw.h`:

```c
#include "mathhw.h"

uint32_t p = hw_mul16(300, 250);      /* 75000 */
int32_t  s = hw_muls16(-300, 250);    /* -75000 */
uint16_t q = hw_div16(1000, 7);       /* 142 */
uint16_t r = hw_mod16(1000, 7);       /* 6 */
int16_t  d = hw_divs16(-7, 2);        /* -3, como en C */
int16_t  m = hw_mods16(-7, 2);        /* -1 */
```

Cada llamada cuesta unos 60 ciclos; las rutinas de cc65 (`*`, `/` y `%` con
`unsigned`/`long`) cuestan cientos. Para lo más rápido, sin llamada, las macros:

```c
MU_CTRL = 0;  MU_A = x;  MU_B = 10;
cociente = MU_Q;  resto = MU_R;  producto = MU_P;   /* MU_PLO = 16 bits bajos */
```

- Dividir por 0 da cociente `0xFFFF` y resto = `a`.
- Una IRQ que use la unidad debe guardar y restaurar `MU_A`, `MU_B` y `MU_CTRL`.

### Texto

El modo texto es el motor de tiles con la fuente ASCII cargada: **tile = ASCII**.

| Función | Descripción |
|---------|-------------|
| `vc_text_init()` | Limpia la pantalla visible con espacios |
| `vc_put_char(col,row,c)` | Escribe un carácter |
| `vc_put_str(col,row,s)` | Escribe una cadena (termina en `\0`) |
| `vc_put_str_pal(col,row,s,paleta)` | Igual, fijando la paleta del texto |
| `vc_set_font_color(0-3)` | Color de trazo **global** de la fuente (ver abajo) |

Rango útil: `$20`-`$7F`.

**Color global del texto (`$D818`, core v2.9+)**

La fuente se expande a los patrones con **una sola entrada de paleta** para todo el
trazo. `vc_set_font_color()` elige cuál:

| Valor | Trazo |
|---|---|
| 0 | color 0 → **invisible** (el 0 del fondo es transparente) |
| 1 | color 1 de la paleta de la celda |
| 2 | color 2 |
| **3** | color 3 (**valor al arrancar**) |

⚠️ **Escribirlo no repinta.** Los patrones ya están expandidos en la BSRAM: hay que
re-expandir con el setup, y el setup **limpia el tilemap**. Es decir, cambiar el
color global implica **redibujar la pantalla**.

```c
vc_set_font_color(2);           /* solo escribe $D818 */
vc_clear_vram();                /* SETUP: re-expande la fuente + limpia VRAM */
/* ...volver a dibujar el mapa y los textos... */
```

Para texto de **varios colores a la vez** no se usa esto: se usa la **paleta de
cada celda**. Con el trazo en 3 ya hay hasta 4 colores simultáneos (uno por paleta
de fondo), y cambiarlos no requiere repintar.

**Color del texto:** la fuente pinta el **color 3** de la paleta de la celda, así
que el color de la tinta lo elige la **paleta** de cada celda, no el tilemap. Usa
`vc_put_str_pal(col,row,s,paleta)` para fijarla:

```c
vc_put_str_pal(2, 2, "TINTA 0", VC_TINTA(VC_BGPAL_0));  /* paleta 0 */
vc_put_str_pal(2, 3, "TINTA 3", VC_TINTA(VC_BGPAL_3));  /* paleta 3 */
```

El header trae constantes con nombre para no memorizar la tabla:

| Constante | Valor | Significado |
|-----------|-------|-------------|
| `VC_TINTA(pal)` | `pal` (0-3) | paleta de la celda para texto (la fuente pinta color 3) |
| `VC_BGPAL_0` | 0 | paleta de fondo 0 (preset: azul / cian / blanco) |
| `VC_BGPAL_1` | 1 | paleta de fondo 1 (preset: marrón / gris / blanco) |
| `VC_BGPAL_2` | 2 | paleta de fondo 2 (preset: verdes) |
| `VC_BGPAL_3` | 3 | paleta de fondo 3 (preset: gris / marrón / verde) |
| `VC_COLOR0`..`VC_COLOR3` | 0..3 | índice de color **dentro** de una paleta (para patrones de tile) |

> `VC_TINTA(pal)` es un alias de `pal`: la fuente pinta **siempre** el color 3, así
> que el color de la letra lo elige la **paleta** de la celda (p. ej.
> `VC_TINTA(VC_BGPAL_0)`). Si reprogramas esa paleta, el texto cambia de color.

> ⚠️ **Distinción clave:** el **color** de un píxel (0-3) lo determina el **patrón
del tile**; la **paleta** (0-3) la determina el **atributo de la celda**. El color
real que se ve es `paleta[color]`. `VC_COLOR*` es el índice dentro de la paleta;
`VC_BGPAL_*` es cuál de las 8 paletas se usa.
>
> El color 0 del fondo es **transparente**, así que el "hueco" de las letras se ve
> a través de él (fondo o `BG_COLOR`). La fuente usa **una sola entrada de paleta**
> para el trazo; por defecto la **3** (blanco en las paletas 0-1).
>
> `vc_set_font_color(0-3)` cambia esa entrada, pero es **global** y **exige
> repintar**: la fuente ya está expandida en la BSRAM, así que hay que disparar el
> setup (`$D816`), que además **limpia el tilemap**.
>
> Para texto de varios colores **sin repintar**, usa la **paleta de cada celda**:
> con el trazo en 3 ya tienes hasta 4 colores simultáneos, uno por paleta.
>
> Para cambiar la paleta de una celda, usa `vc_set_cell_attr(col,row,paleta,flags)`
> tras escribir el carácter con `vc_put_char`.
>
> ⚠️ **El atributo del fondo solo usa `VC_ATTR_SOLID` y la paleta (0-3).** Los
> flips y la prioridad **no están implementados en el hardware**: los bits 2, 3, 5,
> 6 y 7 del atributo se descartan al leer (manual del core §2.2). Para voltear o
> dar prioridad, usa **sprites** (sus flags sí funcionan) o patrones de tile
> distintos.

> ⚠️ **Filas seguras:** usa las filas **1..28**. La fila 0 se ve desplazada por el
> pipeline y la **fila 29 puede recortarse** por overscan del monitor. Ver la
> sección de overscan más abajo.

### Entrada por UART y salida al monitor

La ROM API del monitor da acceso no bloqueante a la UART. Patrón típico para
salir de un juego con una tecla:

```c
#include "romapi.h"

static uint8_t check_quit(void) {
    while (rom_uart_rx_ready()) {
        char c = rom_uart_getc();
        if (c == 'q' || c == 'Q') return 1;
    }
    return 0;
}

int main(void) {
    vc_wait_ready();
    vc_clear_vram();

    while (!check_quit()) {
        vc_wait_vblank();
        /* ... juego ... */
        vc_wait_vblank_end();
    }

    vc_wait_vblank();
    vc_clear_oam();            /* apagar sprites */
    return 0;                  /* startup.s vuelve al monitor ($8000) */
}
```

> Al retornar `main()`, `startup.s` hace `jmp $8000`, que es el monitor. Por eso
> conviene dejar el OAM/scroll en un estado limpio antes de salir.

---

## Detalles de implementación

### Organización del código

Toda la biblioteca está en ensamblador, con **un archivo `.s` por función** (o por
grupo que comparte código). cc65 descarta por archivo `.o`, así que cada programa
enlaza solo las funciones que llama.

| Archivo | Funciones |
|---------|-----------|
| `put_cell.s` | `vc_put_cell`, `vc_put_char`, `vc_put_attr` (y la interna `vc_cellwr`) |
| `put_str.s` | `vc_put_str`, `vc_put_str_pal` |
| `load_pattern.s` | `vc_load_bg_pattern`, `vc_load_spr_pattern` (y `vc_patwr`) |
| `copy_map.s` | `vc_copy_tilemap`, `vc_copy_attr` |
| `band_scroll.s` | `vc_set_band2_scroll`, `vc_set_band3_scroll` |
| `oam.s` | `vc_oam_put` (y `oam_write`, que usan las de sprite) |
| `pal_set_bank.s`, `pal_load_bank.s` | `vc_pal_set_bg/spr`, `vc_pal_load_bg/spr` |
| `fill.s`, `cell_next.s` | rutinas internas compartidas |
| `compat_ptr.s` | símbolo `ptr` para juegos con su propio `text.s` |
| el resto | una función por archivo, con su nombre abreviado (`vc_sprite_move` → `sprite_move.s`) |

Notas:

- **La biblioteca no reserva Zero Page**: usa `ptr1-ptr3` y `tmp1-tmp4` del runtime
  de cc65. Desde C es transparente. Si llamas a `vc_*` desde **ensamblador**, no
  guardes nada en ellos a través de la llamada (es el convenio normal de cc65).
- El puerto indirecto no auto-incrementa, pero `$D800`/`$D801` conservan su valor:
  solo se reescribe el que cambia.
- `oam_write` escribe A en `VC_SPRIDX*5 + VC_FIELD` e incrementa `VC_FIELD`.

### Tests de la biblioteca

La biblioteca tiene tests unitarios con `sim65` (sin hardware):

```sh
sh tests/run.sh
```

Los módulos se pueden ensamblar con `-D TEST_HOOKS` para **redirigir los registros
`$D800-$D818` a RAM** y poder verificar lo escrito. Ver [`tests/README.md`](../tests/README.md).

### Convención de llamada cc65 (importante si tocas los `.s`)

Este es el punto que más errores causa al escribir asm llamado desde C. cc65 (sin
`__fastcall__` explícito) **no** pasa todos los argumentos por el stack:

> **El ÚLTIMO parámetro llega en registros (A para 8 bits, A/X para 16 bits, lo en
> A y hi en X). Los parámetros ANTERIORES van por el stack software, de izquierda
> a derecha (el primero más abajo; se extrae con `popa`/`popax`).**

Y ojo: si la función tiene **un solo parámetro**, viaja en A/X y **no se pushea**.

| Firma C | cc65 coloca | Leer en asm |
|---------|-------------|-------------|
| `f(uint8_t a)` | A | `A` |
| `f(uint16_t a)` | A=lo, X=hi | `A`, `X` |
| `f(ptr p)` | A=lo, X=hi | `A`, `X` |
| `f(uint8_t a, uint8_t b)` | pusha(a); A=b | `popa`=a, `A`=b |
| `f(uint8_t a, uint16_t b)` | pusha(a); A/X=b | `popa`=a, `A/X`=b |
| `f(uint8_t a, uint8_t b, uint8_t c)` | pusha(a); pusha(b); A=c | `popa`=a, `popa`=b, `A`=c |
| `f(uint8_t a, ptr p, ptr q)` | pusha(a); pushax(p); A/X=q | `popa`=a, `popax`=p, `A/X`=q |
| `f(uint16_t x, uint16_t y)` | pushax(x); A/X=y | `popax`=x, `A/X`=y |

#### Historial de correcciones

La convención de arriba se ha ido corrigiendo con la práctica. Las correcciones
anteriores (paso de argumentos, dirección de patrón para tiles ≥ 32, y `vc_oam_put`
escribiendo el sprite en vez del dato) están documentadas en
[`docs/CHANGELOG.md`](CHANGELOG.md).

> **Regla para añadir funciones:** antes de escribir una rutina asm que se llame
> desde C, compila el `.c` a assembly y mira cómo pasa los argumentos:
>
> ```bash
> cc65 -t none -O --cpu 6502 -o /tmp/x.s src/mi_archivo.c
> # examina las secuencias pusha/pushax/ldax antes del jsr _mi_funcion
> ```
>
> No asumas "todo por stack". El último argumento casi nunca lo está.

### Mapa de memoria (config/programa.cfg)

| Rango | Uso |
|-------|-----|
| `$0002-$0027` | Zero Page del Monitor (NO USAR) |
| `$0028-$007F` | ZP del programa y del runtime CC65 (la biblioteca no usa ZP propia) |
| `$0200-$07FF` | Variables y pila del **monitor** v3.x (NO USAR) |
| `$0800-$7DFF` | Programa: código, datos y BSS (29,5 KB) |
| `$7E00-$7FFF` | Stack de CC65 del programa |
| `$D800-$D818` | Registros del Core de Vídeo |
| `$BF00-$BFED` | ROM API del monitor |

### Coste de tamaño

La biblioteca completa son **1218 B** de código (antes 2280) y **0 B** de Zero Page
propia (antes 38), pero un programa solo enlaza los módulos que usa.

| Ejemplo | Antes | Ahora |
|---|---|---|
| `demo` | 6031 B | 4351 B |
| `collision` | 5852 B | 4090 B |
| `animation` | 3970 B | 2032 B |
| `palette` | 3807 B | 2405 B |

Parte del ahorro viene del runtime: al no quedar código C en la biblioteca, el
linker deja fuera las rutinas auxiliares de cc65 que solo usaba ella.

El archivo `vc.lib` en disco es mayor porque incluye la tabla de símbolos, que no
va al binario final.

---

## Referencia rápida de constantes

```c
/* Áreas del puerto indirecto (para VC_WRITE) */
VC_AREA_TILEMAP  VC_AREA_ATTR  VC_AREA_PAT_BG0  VC_AREA_PAT_BG1
VC_AREA_OAM      VC_AREA_PAT_SPR0  VC_AREA_PAT_SPR1

/* Paletas de fondo / sprite (índices neutros; sus colores son presets) */
VC_BGPAL_0 .. VC_BGPAL_7                  /* 0-7 (atributo bits 2:0) */
VC_SPPAL_0 .. VC_SPPAL_7                  /* 4-7 = $08-$0B (FLAGS bit 3) */
VC_SPR_PAL(n)  VC_SPR_PAL_HI              /* paleta de sprite 0-7 -> FLAGS */
/* Atributo de celda */
VC_ATTR_SOLID  VC_ATTR_FLIP_X  VC_ATTR_FLIP_Y  VC_ATTR_PRIO  VC_ATTR_BANK1
VC_TILE_LO(t)  VC_TILE_BANK(t)            /* tile 0-511 -> celda + atributo */
/* Tabla de scroll por línea y OAM sombra */
VC_LS_X  VC_LS_Y  VC_LS_LINES (240)
vc_line_scroll_enable(ejes)  vc_line_scroll_set(eje,linea,valor)
vc_line_scroll_load(eje,primera,cuantas,valores)  vc_line_scroll_fill(eje,valor)
vc_oam_dma(oam)  vc_oam_commit()  VC_OAM_SHADOW[n]   VC_SPRITES_PER_LINE (16)
/* Paleta de texto: la fuente pinta color 3 -> VC_TINTA(paleta) */
VC_TINTA(VC_BGPAL_0)  VC_TINTA(VC_BGPAL_3)
/* Índice de color dentro de una paleta (para patrones de tile) */
VC_COLOR0  VC_COLOR1  VC_COLOR2  VC_COLOR3

/* Paletas programables ($D813-$D815) */
VC_RGB444(r,g,b)              /* componentes 0-15 -> RGB444 */
VC_RGB888(0xRRGGBB)           /* RGB888 -> RGB444 */
VC_PAL_BG(pal,color)  VC_PAL_SPR(pal,color)   /* entrada de paleta */
VC_PAL_BGCOLOR (15)   VC_BG_COLOR_DEFAULT (0x48C)
vc_pal_ptr(entrada)  vc_pal_set(entrada,rgb444)  vc_pal_load(entrada,arr,count)
vc_pal_set_bg/spr(pal,color,rgb444)  vc_pal_load_bg/spr(pal,arr4)
vc_set_bgcolor(rgb444)          /* color de fondo global (BG_COLOR) */

/* Setup de VRAM por hardware ($D816/$D817) */
vc_wait_setup()
VC_SETUP_BUSY (0x01)

/* Color global del trazo de la fuente ($D818, core v2.9+) */
vc_set_font_color(0-3)          /* exige setup + redibujar la pantalla */

/* Flags de sprite */
VC_SPR_FLIP_Y  VC_SPR_FLIP_X  VC_SPR_PRIO  VC_SPR_SCALE2X  VC_SPR_XBIT8

/* Flags de atributo de celda (VC_ATTR_*) */
VC_ATTR_SOLID            /* el resto de bits NO existe: ver nota del atributo */

/* Puntos de colisión */
VC_COLL_CENTER  VC_COLL_FEET  VC_COLL_HEAD  VC_COLL_LEFT  VC_COLL_RIGHT
VC_COLL_POINT(dx, dy)

/* Bits de vc_status() */
VC_STATUS_VBLANK  VC_STATUS_OVERFLOW  VC_STATUS_SOLID_HIT  VC_STATUS_VIDEO_READY

/* Geometría */
VC_SCREEN_COLS (40)  VC_SCREEN_ROWS (30)  VC_MAP_COLS (64)  VC_MAP_ROWS (32)
VC_NUM_SPRITES (48)  VC_TILE_BLANK (0)  VC_CHAR_SPACE (0x20)
/* Filas seguras para contenido: 1..28 (ver overscan) */

/* Macros útiles */
VC_CELL(col, row)          /* celda = row*64 + col. Se pliega con constantes */
vc_cell(col, row)          /* version FUNCION: 1 copia del producto, para variables */
VC_BG_PAT_ADDR(tile, fila) // dirección de patrón de fondo: tile*8 + fila
VC_SPR_PAT_ADDR(patron, fila) // dirección de patrón de sprite: patron*8 + fila
VC_OAM_ADDR(spr, field)    // byte del OAM: spr*5 + field
VC_WRITE(area, addr, data)
```

> **`VC_CELL` frente a `vc_cell()`.** La macro repite el producto en **cada** uso
> (~45 B con argumentos variables), pero se pliega a cero si son constantes. La
> función paga 24 B una vez y cada uso es un `jsr`. Regla:
>
> | Situación | Usar |
> |---|---|
> | Ambos argumentos constantes | `VC_CELL` (coste 0) |
> | Columna constante | `VC_CELL` (cc65 la reduce a `incaxN`) |
> | Bucle sobre una fila | `VC_CELL` una vez + incrementar |
> | Llamadas sueltas con variables | `vc_cell()` |
>
> La misma dirección sirve para tilemap y atributos (solo cambia el área).

---

## Ejemplo completo

La demo `examples/demo/main.c` es un ejemplo funcional que usa todo: carga de
tiles, mundo con scroll, sprite animado, objeto 16×16, HUD con split de raster,
texto y colisiones. Úsala como plantilla. El resto de ejemplos
(`collision/`, `animation/`, `palette/`) ilustran cada área por separado.

---

## Limitaciones a recordar

- **Overscan:** el monitor puede recortar los bordes. El core genera 30 filas
  (0-29), pero la fila 0 se ve desplazada por el pipeline y la **fila 29 puede
  quedar fuera** por overscan. **Usa las filas 1..28** para contenido crítico
  (HUD, marcadores); deja 0 y 29 como margen.
- Máx. **16 sprites por línea** (`VC_SPRITES_PER_LINE`). Del 17.º en adelante no se
  ven. Cuentan todos los que cruzan la línea en Y, aunque sean transparentes o estén
  fuera de pantalla en X.
- **`VC_STATUS_OVERFLOW`** se activa al **llegar** a 12 y se recalcula **en cada
  línea**: leído en VBLANK solo informa de la línea 239.
- **Hay transparencia entre sprites**: donde el de delante es color 0 se ve el de
  detrás. En cada píxel gana el sprite **opaco** de menor índice, y después se aplica
  **su** `VC_SPR_PRIO` frente al fondo.
- **48 sprites** en OAM (32 con el core anterior), **256 patrones** de sprite, **512** de
  fondo (dos bancos de 256). Siguen siendo **16 por línea** como mucho.
- La VRAM es **solo de escritura**: mantén tu propia copia del texto/mapa en RAM.
- Colisión sprite↔sprite: máscara de **hardware** (`vc_spr_hit`), sin decir con quién;
  para emparejar, **software** (`vc_box_overlap`/`vc_box_contains`).
- Colisión sprite↔tile: flag **global** (`vc_solid_hit`); el software decide quién.
- **`vc_clear_vram()` borra los patrones de fondo 0-7 y de sprite 0-2** (y recarga la fuente `$20-$7F`). Si el
  juego dibuja tiles propios en ese rango, los pierde; usa `$00-$1F` y `$80-$FF`
  para gráficos si necesitas texto.
- La fila 0 del tilemap se ve desplazada por el pipeline: resérvala para HUD y
  dibuja desde la fila 1.
