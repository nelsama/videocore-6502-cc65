# AURORA — demo para el 6502 de la Tang Nano 9K

Una demo al estilo de la escena del C64 que usa todo lo que tiene el hardware: tiles,
sprites, paletas, tablas de scroll por línea, bandas de raster, IRQ de vídeo, colisión
por hardware, fundido, el multiplicador/divisor y el SID. Dura unos 110 segundos, con
música original de principio a fin, y todas las escenas van a 60 frames por segundo.

## Compilar y ejecutar

```sh
make            # genera output/aurora.bin (unos 20 KB)
```

Cárgala en `$0800` (`XRECV 0800`, o desde la SD) y ejecútala con `R 0800`. Por la UART
anuncia cada escena y, al terminarla, cuántos frames por segundo consiguió. `q` sale en
cualquier momento.

Necesita el core con fundido (fpga-6502-16k, Fase 24) y el monitor v3.6.0 o posterior
(la IRQ pasa por el vector en RAM `$077E`).

## Escenas

| # | Escena | Qué usa del hardware |
|---|---|---|
| 0 | Arranque al estilo C64: borde, `READY.`, `LOAD"AURORA",8,1` tecleado y el borde parpadeando mientras "carga" | Modo texto, paletas, destello a blanco con el fundido |
| 1 | Campo de unas 400 estrellas en parallax y logo "6502" en relieve, ondulando con los colores del arco iris | **Tabla de scroll X por línea**: cada una de las 240 líneas va a su velocidad (las estrellas son píxeles de tiles, no sprites). Ciclado de 7 paletas |
| 2 | Tres barras de color que se cruzan por delante y por detrás, el logo ondulando y un scroller de letras en onda | **Tabla de scroll Y por línea**: el mapa tiene una fila por tono y cada línea de pantalla elige cuál mostrar. Sprites al doble (2×). El fondo late con la batería (envolvente del SID) |
| 3 | Plasma líquido a pantalla completa | 23 colores que giran por las 8 paletas y las **dos tablas por línea a la vez** |
| 4 | **64 sprites** en dos enjambres (el core tiene 32) | **IRQ de línea**: en la línea 116 reescribe los 32 sprites con el enjambre de abajo; la **OAM sombra** restaura el de arriba en cada VBLANK. **Tres bandas de raster** con la rejilla en direcciones opuestas |
| 5 | Cubo 3D de 32 puntos girando sobre las estrellas | **Multiplicador/divisor**: 384 operaciones con signo por frame (rotación y perspectiva). **Colisión sprite↔sprite**: los puntos que se tocan brillan |
| 6 | Créditos que se encienden línea a línea y scroller de saludos | Una paleta por línea; la música baja de volumen y la imagen se funde a negro |

## Música

Tres voces del SID, 150 BPM, 44 compases (intro, A, B con melodía, A2, B y vuelta a A):

- **Voz 1:** bajo de pulso al 25 % por el **filtro paso-bajo resonante**, con el corte
  subiendo y bajando.
- **Voz 2:** arpegios de acordes al estilo C64 (pulso con PWM) y, en las partes B, la
  melodía en diente de sierra con vibrato.
- **Voz 3:** batería sintetizada (bombo, caja y charles con secuencias de forma de onda
  y frecuencia) y, entre golpes, el arpegio.

Los 6 LEDs de la placa hacen de vúmetro con `ENV_MAX` (`$D41F`).

## Archivos

| Archivo | Contenido |
|---|---|
| `main.c` | Secuenciador de escenas, fundidos de entrada y salida, ayudas comunes y scroller |
| `music.c` | Motor de música SID |
| `fx_*.c` | Las escenas |
| `stars.s` | Paso de las 240 líneas de estrellas, escrito directamente en la tabla X |
| `cube.s` | Rotación, perspectiva y colocación de los 32 puntos del cubo |
| `mux.s` | Rutina de la IRQ de línea que reescribe los 32 sprites |
| `data.c` | Tablas generadas por `tools/gen.py`: seno, colores, letras-sprite, logo y canción |

`make data` regenera `data.c` (necesita Python y la fuente del C64 de EmuladorFpga6502).

## Detalles técnicos

- El color 3 de la paleta de fondo 3 es `BG_COLOR`. Por eso las barras y el plasma usan
  23 ranuras de color y no 24, y el texto nunca usa la paleta 3.
- La música avanza una vez por cada VBLANK que cuenta la IRQ, así que no se atrasa
  aunque una escena tarde en prepararse.
- `mapbuf` y `attrbuf` (4 KB) solo hacen falta para preparar el mapa: después sirven de
  memoria de trabajo (la onda Y del plasma, las tablas del enjambre). El programa ocupa
  casi toda la RAM, de `$0800` a `$775C`.
- En el emulador, la escena 4 muestra solo el enjambre de arriba: dibuja cada frame de
  una vez y no ve la OAM cambiar a mitad de pantalla.
