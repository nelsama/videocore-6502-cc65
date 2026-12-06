# Prueba de los bancos de PSRAM (4 MB)

Programa de prueba de la Fase 25 del core: la ventana de 4 KB en `$E000-$EFFF` y el
puerto de `$C063-$C067` (`psram.h`). Escribe los resultados por la UART y en pantalla, y
termina con una "película" que solo cabe en la PSRAM.

## Compilar y ejecutar

```sh
make            # genera output/psram.bin
```

Cárgalo en `$0800` (`XRECV 0800`, o desde la SD con `LOAD`) y ejecútalo con `R 0800`.
Pulsa `q` por la UART para volver al monitor. Necesita el core con bancos (Fase 25) y el
monitor v3.6.0 o posterior (la prueba 3b, `rom_ps_load`, necesita el v3.7.0).

## Qué debe salir

```
Prueba de los bancos de PSRAM (Fase 25)
0) registros  OK
1) firma en los bancos 8-1023, errores: 0  OK
2) 256 KB por el puerto, bloques mal: 0
   escribir: 74 frames (207 KB/s), leer y comparar: 184 frames  OK
3) la RAM normal por el puerto y la ventana  OK
3b) rom_ps_load de PSRAM.BIN, tamano 5746  OK
4) generando 128 fotogramas (150 KB) en la PSRAM...
   reproduciendo desde la PSRAM ('q' sale)
   10 s de pelicula: frames perdidos 0, fallos de las pruebas 0
```

(Los frames de la prueba 2 son los del emulador; en la placa deben ser parecidos.)

| Prueba | Qué comprueba |
|---|---|
| 0 | Los registros del banco y del puntero se leen como se escribieron (con 10 y 22 bits) |
| 1 | Una firma distinta en cada uno de los 1016 bancos libres de 4 KB, escrita por el puerto y leída por la ventana, y otra escrita por la ventana y leída por el puerto. Si una línea de dirección fallara, dos bancos se pisarían |
| 2 | 256 KB escritos con `ps_write` y releídos con `ps_read`, con un patrón distinto por bloque, y la velocidad en KB/s |
| 3 | Los bancos 0-7 son la RAM normal: el puerto y la ventana ven lo mismo que el CPU |
| 3b | Con el monitor v3.7.0: `rom_ps_load` copia de la SD a la PSRAM este mismo `PSRAM.BIN`, entero y un trozo (100 bytes desde el 1000), y coincide con lo que hay en la RAM. Con un monitor anterior se salta |
| 4 | 128 fotogramas de un plasma de texto (40 × 30, 150 KB: cinco veces la RAM del CPU) generados en la PSRAM y copiados a la pantalla con `ps_to_vram` cada frame. Cada 10 s dice cuántos frames se perdieron (debe ser 0) |

La generación de la película tarda unos segundos (la barra de `#` avanza). Después se
reproduce en bucle a 60 fps.
