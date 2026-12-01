# Prueba de 512 tiles y 256 patrones de sprite

Pantalla de prueba para comprobar en la placa el **banco 1 de tiles** (tiles 256-511)
y los **patrones de sprite 128-255**. Todo se comprueba a ojo.

## Compilar y ejecutar

```sh
make            # genera output/bancos.bin
```

Cárgalo en `$0800` con el monitor (en la SD, con un nombre 8.3, por ejemplo
`BANCOS.BIN`) y ejecútalo con `R`. Pulsa `q` por la UART para volver al monitor.

## Qué debes ver

| Zona | Qué hay | Correcto si… |
|---|---|---|
| **TILE $90** | Dos celdas con el **mismo** índice de tile: `B0` (banco 0) y `B1` (banco 1, `VC_ATTR_BANK1`) | `B0` son rayas en aspa y `B1` cuadros concéntricos: **distintos** |
| **SPRITE 5 / 133** | Dos sprites, con el patrón 5 y el 133 (= 5 + 128) | Un **rombo** y un **aspa**: distintos |
| **BANCO 1 COMPLETO** | Rejilla de 16×16 con los 256 tiles del banco 1, cada uno con un dibujo sacado de su número | 256 dibujos distintos, **ninguno vacío** |
| **Texto** | Los letreros | Se leen bien: la fuente vive en el banco 0 |

En un core **anterior** se vería: las dos celdas de `TILE $90` iguales, los dos
sprites iguales (rombo) y, en la rejilla, los tiles del banco 0 (letras y huecos).

## API que usa

```c
vc_load_bg_pattern_bank(1, tile, plano0, plano1);     /* tile 256 + 'tile' */
vc_put_cell(col, fila, VC_TILE_LO(t));                /* t = 0..511 */
vc_set_cell_attr(col, fila, paleta, VC_TILE_BANK(t)); /* VC_ATTR_BANK1 si t >= 256 */
vc_load_spr_pattern(133, plano0, plano1);             /* patrones de sprite 0..255 */
```
