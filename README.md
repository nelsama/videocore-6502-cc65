# Biblioteca del Core de Vídeo (`vc`)

Librería para **C** (cc65) escrita en **ensamblador** para programar juegos
sobre el Core de Vídeo de un computador 6502 (Sipeed Tang Nano 9K / Gowin GW1NR-9).

Cubre todas las capacidades del core: **tiles + tilemap, sprites (OAM), scroll,
split de raster (bandas/HUD), modo texto, colisión sprite↔tile y sprite↔sprite,
paletas programables** (incluido el color de fondo global), **setup de VRAM por
hardware**, **fundido a negro o a blanco**, **IRQ de vídeo** y el
**multiplicador/divisor** del core (`mathhw.h`) y los **4 MB de PSRAM por bancos** (`psram.h`).

> **Referencia de hardware:** el comportamiento del core (registros, semántica,
paletas, límites) se documenta en el *Manual de Programación del Core de Vídeo*,
(v3.5, hardware `6502_board_v3`), incluido en este repositorio como
[`docs/07-MANUAL-PROGRAMACION.md`](docs/07-MANUAL-PROGRAMACION.md). La librería
lo refleja y encapsula; no se necesita conocer el VHDL.

## Estructura

```
.
├── src/
│   ├── video.h         # API pública: registros, constantes y prototipos
│   ├── mathhw.h        # Multiplicador/divisor por hardware (hw_mul16, hw_div16...)
│   ├── psram.h         # 4 MB de PSRAM: ventana $E000 y puerto (ps_seek, ps_read...)
│   ├── vc.inc          # Registros y constantes comunes (asm)
│   ├── vc_zp.inc       # Zero Page: temporales del runtime de cc65
│   └── *.s             # Un módulo en ensamblador por función o grupo
├── config/
│   └── programa.cfg    # Configuración del linker
├── docs/
│   ├── CONCEPTOS-JUEGO.md           # Conceptos de juegos de 8 bits (intro)
│   ├── GUIA-JUEGOS-SIN-SCROLL.md    # Guía para hacer un juego sin scroll
│   ├── VIDEO-LIB.md                 # Referencia de la API de la biblioteca
│   ├── 07-MANUAL-PROGRAMACION.md    # Manual del core de vídeo (hardware)
│   └── CHANGELOG.md                 # Historial de cambios y correcciones
├── examples/
│   ├── demo/           # Demo que ejercita toda la biblioteca
│   │   ├── include/romapi.h    # ROM API del monitor (UART, SD, timer)
│   │   ├── main.c
│   │   └── startup.s   # Runtime de arranque (C sobre el monitor)
│   ├── collision/      # Ejemplo de detección de colisiones
│   │   ├── include/romapi.h
│   │   ├── main.c
│   │   └── startup.s
│   ├── animation/      # Demo de animación de sprite (camina + flip)
│   │   ├── include/romapi.h
│   │   ├── main.c
│   │   ├── startup.s
│   │   ├── piskel2c.py         # convierte .piskel a arrays C
│   │   └── *.piskel
│   ├── palette/        # Demo de paletas programables (colores en vivo)
│   │   ├── include/romapi.h
│   │   ├── main.c
│   │   ├── startup.s
│   │   └── makefile
│   ├── novedades/      # Prueba de flips de tile, PRIO de celda y 8+8 paletas
│   │   ├── include/romapi.h
│   │   ├── main.c
│   │   ├── startup.s
│   │   └── makefile
│   ├── bancos/         # Prueba de 512 tiles (2 bancos) y 256 patrones de sprite
│   │   ├── include/romapi.h
│   │   ├── main.c
│   │   ├── startup.s
│   │   └── makefile
│   ├── raster/         # Prueba de tabla por línea, OAM sombra y 16 sprites/línea
│   │   ├── include/romapi.h
│   │   ├── main.c
│   │   ├── startup.s
│   │   └── makefile
│   ├── irqmath/        # Prueba de IRQ de vídeo, colisión sprite↔sprite y mul/div
│   │   ├── include/romapi.h
│   │   ├── main.c
│   │   ├── hook.s
│   │   ├── startup.s
│   │   └── makefile
│   ├── fade/           # Prueba del fundido a negro y a blanco
│   │   ├── include/romapi.h
│   │   ├── main.c
│   │   ├── startup.s
│   │   └── makefile
│   ├── psram/          # Prueba de los bancos de PSRAM (4 MB)
│   │   ├── include/romapi.h
│   │   ├── main.c
│   │   ├── startup.s
│   │   └── makefile
│   └── aurora/         # Demo completa: todo el hardware de vídeo, IRQ, mul/div y SID
│       ├── main.c, music.c, fx_*.c
│       ├── stars.s, cube.s, mux.s
│       ├── data.c       # generado por tools/gen.py
│       └── makefile
├── tests/              # Tests unitarios de la biblioteca (sim65)
│   ├── run.sh
│   ├── collide_test.s
│   ├── sprite_test.s
│   ├── sprite16_test.s
│   ├── pat_base_test.s
│   ├── spr_load_test.s
│   ├── pal_test.s
│   ├── humano_test.s
│   ├── disable_test.s
│   └── fontcolor_test.s
├── makefile            # Compila la biblioteca (output/vc.lib)
└── README.md
```

> **Nota:** `romapi.h` **no** es parte de la biblioteca de vídeo. Es el header de
> la **ROM API del monitor** (jump table en `$BF00`: UART, SD, timer, SPI, I2C).
> La demo lo usa para leer el teclado por UART y saludar; la biblioteca de vídeo
> (todo lo `vc_*`) **no depende** de él.

## Compilación de la biblioteca

```bash
make          # genera output/vc.lib
make test     # ejecuta los tests (sim65)
make clean
```

Ajusta `CC65_HOME` si tu cc65 no está en `D:/cc65`:

```bash
make CC65_HOME=C:/ruta/a/cc65
```

## Uso en un programa nuevo

```c
#include <stdint.h>
#include "video.h"
#include "romapi.h"      /* ROM API del monitor (opcional) */

int main(void) {
    vc_wait_ready();          /* 1. esperar inicialización de VRAM */
    vc_wait_vblank();
    vc_clear_vram();          /* 2. limpiar VRAM (setup por hardware) */

    while (1) {
        vc_wait_vblank();     /* 3. actualizar SOLO en VBLANK */
        /* ... mover sprites, scroll, HUD ... */
        vc_wait_vblank_end();
    }
    return 0;                 /* al retornar, el monitor recupera el control */
}
```

Enlaza con `output/vc.lib` y `config/programa.cfg`.

## Ejemplos

Hay siete ejemplos en `examples/`, cada uno con su propio makefile:

- **`examples/demo/`** — demo que usa la biblioteca completa: carga de tileset,
  mundo con scroll, sprite animado, objeto 16×16 (con `SCALE2X`), HUD con split
  de raster, texto en color y colisiones.
- **`examples/collision/`** — ejemplo centrado en la detección de colisiones
  (`vc_box_overlap`, `vc_box_contains`, `vc_solid_hit`).
- **`examples/animation/`** — animación de sprite: un humanito de 8×8 (3 frames)
  que camina, hace flip en las paredes y sigue animado. Incluye `piskel2c.py`
  para convertir archivos `.piskel` a arrays C.
- **`examples/palette/`** — paletas programables: cambia los colores en vivo
  reescribiendo las entradas de paleta (`vc_pal_set_*`, `vc_pal_load_*`).
- **`examples/novedades/`** — pantalla de prueba de las funciones nuevas del core:
  flips de tile (`VC_ATTR_FLIP_X/Y`), prioridad de celda (`VC_ATTR_PRIO`) y las
  paletas 4-7 de fondo y de sprite. Cada zona dice qué debe verse; ver su README.
- **`examples/bancos/`** — pantalla de prueba de los 512 tiles (banco 1,
  `VC_ATTR_BANK1`, `vc_load_bg_pattern_bank`) y de los patrones de sprite 128-255.
- **`examples/raster/`** — tabla de scroll por línea (onda y parallax de 4 franjas,
  `vc_line_scroll_*`), OAM sombra (16 bolas movidas en `VC_OAM_SHADOW`, sin copia en RAM) y una fila
  de 16 sprites en la misma línea.
- **`examples/irqmath/`** — prueba por la UART de la IRQ de vídeo (`vc_irq_install`,
  `vc_wait_frame`, `vc_irq_line`), la colisión sprite↔sprite (`vc_spr_hit`) y el
  multiplicador/divisor (`mathhw.h`), con la comparación de velocidad frente a cc65.
- **`examples/aurora/`** — **demo al estilo de la escena del C64** (unos 110 s, a 60
  frames por segundo, con música SID): estrellas en parallax con la tabla X por línea,
  barras de color con la tabla Y, plasma, 96 sprites multiplexados con la IRQ de línea,
  cubo 3D con el multiplicador/divisor y la colisión por hardware, y fundidos. Ver su
  README.
- **`examples/fade/`** — fundido por hardware (`vc_fade`, `vc_fade_out`): la imagen se
  funde a negro y a blanco en bucle mientras 16 bolas siguen moviéndose.
- **`examples/lsrun/`** — franjas en la tabla de scroll por línea (Fase 28,
  `vc_line_scroll_run`): pruebas por la UART, la medida de tiempo frente a escribir
  línea a línea y una demo de 5 franjas de parallax con agua.
- **`examples/vramport/`** — el puerto de VRAM con lectura y auto-incremento (Fase 27):
  escribe y relee tilemap, atributos, columnas con paso 64 y patrones con los planos
  alternados, y lo informa por la UART.
- **`examples/sprites48/`** — los 48 sprites del core de la Fase 26: comprueba por la
  UART que los sprites 32-47 no molestan a un programa de 32 (SETUP, copia de la
  sombra, puerto y colisión en `$D826`-`$D827`) y después mueve 48 bolas.
- **`examples/psram/`** — bancos de PSRAM (`psram.h`): comprueba los 4 MB (firma en los
  1016 bancos libres, 256 KB de datos con su velocidad) y reproduce a 60 fps una película
  de 128 fotogramas (150 KB) guardada en la PSRAM.

## Documentación

Toda la documentación está en [`docs/`](docs/). Por dónde empezar depende de lo que
busques:

| Documento | Para qué | Empieza aquí si… |
|---|---|---|
| [`CONCEPTOS-JUEGO.md`](docs/CONCEPTOS-JUEGO.md) | Qué es un tile, un sprite, la OAM, el tilemap, el scroll, las bandas, el VBLANK, las paletas; y cómo encajan | **nunca has hecho un juego de 8 bits** (conceptos, sin código) |
| [`GUIA-JUEGOS-SIN-SCROLL.md`](docs/GUIA-JUEGOS-SIN-SCROLL.md) | Guía **autocontenida** para construir un juego de pantalla fija: arranque, patrón de diseño, colisiones, arquetipos y snippets | **vas a programar** un juego sin scroll (vale también para una IA) |
| [`VIDEO-LIB.md`](docs/VIDEO-LIB.md) | **Referencia de la API** `vc_*`: sincronización, VRAM, sprites, colisión, scroll, texto, paletas, setup | necesitas la **firma exacta** de una función o constante |
| [`07-MANUAL-PROGRAMACION.md`](docs/07-MANUAL-PROGRAMACION.md) | **Manual del core** (hardware): registros, direcciones, límites, mapa de memoria del vídeo | necesitas saber **cómo funciona el hardware** |
| [`CHANGELOG.md`](docs/CHANGELOG.md) | Historial de cambios y correcciones de la biblioteca | quieres saber **qué cambió** y desde cuándo |
| [`BUG-solid-hit-ignora-scroll.md`](docs/BUG-solid-hit-ignora-scroll.md) | Informe de un **fallo del core ya corregido** (`vc_solid_hit()` ignoraba el scroll, core `cc645d3`) | quieres saber **por qué** la colisión sprite↔tile con cámara se comportaba raro antes de v2.9 |

> **Ruta sugerida:** `CONCEPTOS-JUEGO` → `GUIA-JUEGOS-SIN-SCROLL` (o directo si ya
> conoces los conceptos) → `VIDEO-LIB` como consulta → `07-MANUAL-PROGRAMACION`
> cuando necesites el detalle del hardware.

Los ejemplos ejecutables de `examples/` (ver arriba) son el complemento práctico de
la documentación.

## Tests

La biblioteca tiene tests unitarios que se ejecutan con `sim65`
(sin hardware):

```sh
make test      # o: sh tests/run.sh
```

Ver [`tests/README.md`](tests/README.md).

## Requisitos

- **CC65** (probado con 2.19)
- **Monitor 6502** con ROM API en `$BF00` (jump table)
- **SD Card** para transferir el programa (o XMODEM)

## Licencia

Este proyecto está licenciado bajo la **GNU General Public License v3.0**.
