# Prueba del puerto de VRAM con lectura

Pantalla de prueba del core de la Fase 27 (fpga-6502-16k): la VRAM se **lee** por
`$D802` y `$D82F` **avanza solo** (paso en `$D82E`). Usa los registros directamente y
dice por la UART qué pasa.

```sh
make            # genera output/vramport.bin
```

Cárgalo en `$0800` y ejecútalo con `R 0800`.

| Prueba | Qué hace |
|---|---|
| Bloque | 64 bytes del tilemap escritos y releídos con `$D82F` |
| `$D802` | lee lo que se acaba de escribir y no avanza |
| Columna | 30 celdas con `VID_STEP = 64`, releídas una a una |
| Atributos | 16 bytes al final del mapa |
| Patrón de fondo 300 | banco 1, 8 filas con los planos alternados; `$D802` lee el plano de `pat_hi` |
| Patrón de sprite 200 | 8 filas con los planos alternados |
| Método viejo | plano 0 por `$D802`, cambio de `$D801`, plano 1: se relee bien |
| Lecturas seguidas | `$D802` justo después de fijar la dirección y tres `$D82F` a 4 ciclos (`rapido.s`): el peor caso de tiempo |
| Vuelta | de la dirección 2047 a la 0 |

Salida esperada: once `OK` y `Todas las pruebas pasan.` Con un core anterior fallan
todas (la lectura no responde).
