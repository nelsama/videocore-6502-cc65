# Franjas en la tabla de scroll por línea

Prueba del core de la Fase 28 (fpga-6502-16k): `LS_COUNT` (`$D828`) hace que cada
escritura de la tabla de scroll por línea copie el valor en N líneas seguidas, y
`vc_line_scroll_run()` escribe una franja entera de una vez.

```sh
make            # genera output/lsrun.bin
```

Cárgalo en `$0800` y ejecútalo con `R 0800`. `q` vuelve al monitor.

## Qué comprueba

La tabla no se puede leer, pero el barrido de colisión usa el scroll de la **línea
239**: el sprite 0, en (40,40), solo toca la celda sólida (10,5) si la tabla X vale 36
en esa línea. Así, `SOLID_HIT` dice qué valor quedó:

| Prueba | Esperado |
|---|---|
| `vc_line_scroll_run(X, 0, 240, 36)` | toca |
| `vc_line_scroll_run(X, 0, 240, 0)` | no toca |
| `vc_line_scroll_set(X, 239, 36)`: `LS_COUNT` volvió a 1 | toca |
| `vc_line_scroll_run(X, 100, 0, 0)`: 256 líneas desde la 100, hasta la 255 | no toca |
| Escribir sin fijar `LS_LINE`: quedó saturada en 255, la 239 no cambia | no toca |
| Cola (`rafaga.s`): 2 franjas de 256 (X e Y) y 4 escrituras más, a 8 ciclos | toca |

Después mide con `rom_get_micros()` lo que cuesta escribir la tabla X entera línea a
línea frente a 5 franjas y 40 líneas de agua. En la placa:

```
  tabla X entera, linea a linea: 2750 us
  5 franjas + 40 lineas de agua: 977 us
Todas las pruebas pasan.
```

## Demo

Cinco franjas que se desplazan a distinta velocidad (parallax) y 40 líneas de agua
que ondulan abajo, hasta pulsar `q`. Cada frame escribe 5 franjas con
`vc_line_scroll_run` y el agua con `vc_line_scroll_load`.
