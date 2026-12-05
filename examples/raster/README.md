# Prueba de tabla por línea, OAM sombra y 16 sprites por línea

Pantalla de prueba para comprobar en la placa las tres funciones nuevas del core de
vídeo. Todo se comprueba a ojo.

## Compilar y ejecutar

```sh
make            # genera output/raster.bin
```

Cárgalo en `$0800` con el monitor (en la SD, por ejemplo como `RASTER.BIN`) y ejecútalo
con `R`. Pulsa `q` por la UART para volver al monitor.

## Qué debes ver

| Zona | Qué hay | Correcto si… |
|---|---|---|
| **Cabecera** (líneas 0-23) | El título y `'q' sale` | Está **quieta**: la tabla vale 0 en esas líneas |
| **Centro** (líneas 24-175) | Franjas de colores | **Ondulan** y la onda avanza: cada línea tiene su propio scroll X (`vc_line_scroll_load`) |
| **Abajo** (líneas 176-239) | 4 franjas de 16 líneas | Se deslizan a **4 velocidades distintas** (parallax) |
| **Bolas que rebotan** | 16 sprites por la zona central | Se mueven: el programa las mueve en la OAM sombra (`VC_OAM_SHADOW`, sin copia en RAM) y llama a `vc_oam_commit()` |
| **Fila de bolas** (abajo) | 16 sprites con la misma Y | Se ven **las 16** |

En un core **anterior** se vería: el fondo quieto (sin onda ni parallax), las bolas que
rebotan no aparecerían (sin OAM sombra no llegan a la OAM) y de la fila de abajo solo se
verían 12.

## API que usa

```c
vc_line_scroll_fill(VC_LS_X, 0);                        /* todas las líneas a 0 */
vc_line_scroll_enable(VC_LS_X);                         /* activa la tabla X */
vc_line_scroll_load(VC_LS_X, 24, 152, &onda[t & 31]);   /* una franja de líneas */

VC_OAM_SHADOW[n].y = by[k];                             /* la sombra se lee y se escribe */
... mover las bolas en VC_OAM_SHADOW[] ...
vc_oam_commit();    /* la sombra pasa a la OAM en el VBLANK: se ve desde el próximo frame */
```
