# Prueba de las novedades del core

Pantalla de prueba para comprobar en la placa las funciones nuevas del core de vídeo:
**flips de tile**, **prioridad de celda** y **8+8 paletas**. Todo se comprueba a ojo.

## Compilar y ejecutar

```sh
make            # genera output/novedades.bin
```

Cárgalo en `$0800` con el monitor y ejecútalo con `R`. Pulsa `q` por la UART para
volver al monitor.

## Qué debes ver

| Zona | Qué hay | Correcto si… |
|---|---|---|
| **FLIP DE TILE** | Cuatro parejas de una "F": a la izquierda el tile volteado por **hardware** (`N`, `X`, `Y`, `XY`), a la derecha una **referencia** volteada por software | Las dos de cada pareja son **idénticas** |
| **PALETAS DE FONDO 0-7** | Ocho bloques de franjas, uno por paleta, con su número debajo | Los bloques 0-3 tienen los colores de siempre; el 4 es **rojo**, el 5 **amarillo**, el 6 **violeta** y el 7 **naranja** |
| **PALETAS DE SPRITE 0-7** | Ocho rombos, uno por paleta | Los rombos 0-3 con los colores de siempre; el 4 **rojo**, el 5 **amarillo**, el 6 **aguamarina** y el 7 **rosa** |
| **PRIO DE CELDA** | Una cara amarilla va y viene entre dos columnas de ladrillo | Pasa **por delante** de la columna `NORMAL` y **por detrás** de la columna `PRIO` (solo se la ve por las juntas del ladrillo) |
| **Margen** | La paleta de fondo 7, color 3 (entrada 47) se pone en naranja | El margen de la pantalla sigue **azul**: solo la entrada 15 es `BG_COLOR` |

En un core **anterior** se vería: parejas distintas, bloques y rombos 4-7 iguales a
los 0-3, y la cara por delante de las dos columnas.

## API que usa

```c
vc_set_cell_attr(col, fila, paleta, VC_ATTR_FLIP_X | VC_ATTR_FLIP_Y);
vc_set_cell_attr(col, fila, paleta, VC_ATTR_PRIO);
vc_pal_load_bg(VC_BGPAL_5, colores4);       /* paletas de fondo 4-7 */
vc_pal_load_spr(VC_SPPAL_5, colores4);      /* paletas de sprite 4-7 */
s.flags = VC_SPPAL_6 | VC_SPR_SCALE2X;      /* VC_SPPAL_4..7 = $08-$0B */
```

## Probado en la placa

Con el core de 8+8 paletas y el monitor v3.3.0 se ve todo lo de la tabla de arriba.

Dos errores que tenía la primera versión de este ejemplo, por si te pasan en un
programa propio:

- **La cara no se veía.** `vc_sprite_move()` escribe X, Y y FLAGS, pero **no el
  TILE**. El sprite 8 se quedaba con el patrón 0, que el setup (`vc_clear_vram`)
  deja en blanco. Hay que asignar el patrón una vez con
  `vc_oam_put(8, VC_OAM_TILE, P_CARA)` (o usar `vc_sprite_set`, que escribe los 5
  campos).
- **Los letreros no se veían.** Estaban en la paleta de fondo 3, y la fuente pinta
  siempre con el color 3: la entrada 15, que es `BG_COLOR`. Texto azul sobre fondo
  azul. Para texto, usa una paleta cuyo color 3 no sea el del fondo (aquí, la 0).
