# AURORA — demo para el 6502 de la Tang Nano 9K

Una demo al estilo de la escena del C64 que usa todo lo que tiene el hardware: tiles,
sprites, paletas, tablas de scroll por línea, bandas de raster, IRQ de vídeo, colisión
por hardware, fundido, el multiplicador/divisor, el SID y los bancos de PSRAM. Dura unos
130 segundos, con
música original de principio a fin, y todas las escenas van a 60 frames por segundo.

## Compilar y ejecutar

```sh
make            # genera output/aurora.bin (unos 21 KB) y AURORA.OVL (la escena 6)
```

**El vídeo sale de la ROM.** La demo se enlaza contra el puente `vcrom.lib` del monitor
(`romvideo/output/vcrom.lib` de monitor_6502_TN-9k_16k, que el makefile busca en
`../../../../monitor_6502_TN-9k_16k`; se cambia con `make MONITOR=ruta`). Las funciones
`vc_*` saltan a la ROM API en vez de copiarse en el binario: `aurora.bin` pasa de
21.888 a 21.225 bytes y deja 663 bytes más de RAM libre, sin cambios de velocidad.
Antes de compilar hay que generar el puente (`cd romvideo && make` en el monitor).

Cárgala en `$0800` (`XRECV 0800`, o desde la SD) y ejecútala con `R 0800`.
Para el cubo con texturas de la escena 5, copia también **`CUBO.DAT`** a la SD, en la
misma carpeta que la demo (por ejemplo, `XRECV 0800` y `SAVE CUBO.DAT 0800 19B4`). Sin
ese archivo la escena se queda con el cubo de puntos. Para el twister de la escena 6,
copia **`AURORA.OVL`** igual (`SAVE AURORA.OVL 0800 1A84`): la demo lo pasa a la PSRAM
al arrancar y, sin él, se salta esa escena. Por la UART
anuncia cada escena y, al terminarla, cuántos frames por segundo consiguió. `q` sale en
cualquier momento.

Necesita el core con fundido (fpga-6502-16k, Fase 24) y el **monitor v3.9.0** o
posterior, que tiene todo el vídeo en la ROM API (con uno anterior la demo lo dice por
la UART y vuelve al monitor). La escena 6 necesita además el core con
bancos de PSRAM (Fase 25) y el monitor v3.7.0 (ROM API `ps_load`); si falta alguno, la
demo se la salta.

## Escenas

| # | Escena | Qué usa del hardware |
|---|---|---|
| 0 | Arranque al estilo C64: borde, `READY.`, `LOAD"AURORA",8,1` tecleado y el borde parpadeando mientras "carga" | Modo texto, paletas, destello a blanco con el fundido |
| 1 | Campo de unas 400 estrellas en parallax y logo "6502" en relieve, ondulando con los colores del arco iris | **Tabla de scroll X por línea**: cada una de las 240 líneas va a su velocidad (las estrellas son píxeles de tiles, no sprites). Ciclado de 7 paletas |
| 2 | Tres barras de color que se cruzan por delante y por detrás, el logo ondulando y un scroller de letras en onda | **Tabla de scroll Y por línea**: el mapa tiene una fila por tono y cada línea de pantalla elige cuál mostrar. Sprites al doble (2×). El fondo late con la batería (envolvente del SID) |
| 3 | Plasma líquido a pantalla completa | 23 colores que giran por las 8 paletas y las **dos tablas por línea a la vez** |
| 4 | **96 sprites** en dos enjambres de 48 (el core tiene 48; con el de 32 se ven 64) | **IRQ de línea**: en la línea 116 reescribe los 48 sprites con el enjambre de abajo (unas 16 líneas, antes de la 139, donde empieza); la **OAM sombra** restaura el de arriba en cada VBLANK. **Tres bandas de raster** con la rejilla en direcciones opuestas |
| 5 | Cubo 3D de 32 puntos girando sobre las estrellas; tras un destello blanco, un **cubo sólido con texturas y luz** que gira y rebota entre 48 estrellas 3D (los 48 sprites) | **Multiplicador/divisor**: 384 operaciones con signo por frame (rotación y perspectiva) y la perspectiva de las estrellas. **Colisión sprite↔sprite**: los puntos que se tocan brillan. El cubo sólido son 8 fotogramas precalculados (344 tiles en los bancos libres de la VRAM, leídos de `CUBO.DAT`), se mueve con el scroll de una banda y tapa a los sprites con la prioridad de celda |
| 6 | **Twister** sobre el agua: una columna de caras naranjas y azules que gira, se retuerce y ondula, y abajo su **reflejo** al revés con ondas. Su código y sus datos se ejecutan **desde la PSRAM** | **Tabla Y por línea**: el mapa tiene 128 rebanadas de la columna y cada línea elige cuál ver; la **tabla X** la mueve. El reflejo lee las mismas líneas al revés y la **IRQ de línea** cambia las 7 paletas y el fondo por tonos de agua en la orilla. Código en la **ventana `$E000`** (bancos de PSRAM, Fase 25), cargado con la ROM API **`ps_load`** |
| 7 | Créditos que se encienden línea a línea y scroller de saludos | Una paleta por línea; la música baja de volumen y la imagen se funde a negro |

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
| `mux.s` | Rutina de la IRQ de línea que reescribe los 48 sprites |
| `fx_twist.c`, `twist.s` | Escena 6: van en la PSRAM (segmentos `OVL*`). `twist.s` escribe las dos tablas por línea y tiene la IRQ de la orilla |
| `aurora.cfg` | Linker: el programa en `$0800` y la zona `OVL` de `$E000` (4 KB), que sale en `output/aurora.bin.ovl` |
| `data.c` | Tablas generadas por `tools/gen.py`: seno, colores, letras-sprite, logo y canción |
| `CUBO.DAT` | Fotogramas del cubo con texturas, generados por `tools/gen_cubo.py` (va en la SD) |
| `TWIST.DAT` | Rebanadas del twister, generadas por `tools/gen_twister.py` |
| `AURORA.OVL` | Lo genera `make`: los 4 KB de código de la escena 6 y detrás `TWIST.DAT` (va en la SD) |

`make data` regenera `data.c` y `make cubo` regenera `CUBO.DAT` (necesitan Python y la
fuente del C64 de EmuladorFpga6502). `make twister` regenera `TWIST.DAT` (solo Python).

### El cubo con texturas

`tools/gen_cubo.py` dibuja el cubo por *ray casting* (2×2 muestras por píxel, luz desde
arriba a la izquierda), con un panel de circuito y "65/02" en las caras y anillos en la
tapa. Gira sobre el eje vertical, inclinado 28°. Las cuatro caras laterales son iguales
y la tapa tiene simetría de 90°, así que 8 fotogramas de un cuarto de vuelta en bucle
parecen un giro continuo. Cada tile de 8×8 elige una de 6 paletas de 3 colores,
optimizadas entre todas con k-means; los tiles repetidos se comparten (344 en total).
Al arrancar, la demo sube esos patrones a la VRAM: tiles 128-255 del banco 0 y el
banco 1, que no usa ninguna escena anterior (el twister, que va después, los reutiliza).
Durante la escena solo se reescriben las 64 celdas del cubo, un fotograma cada 4 frames.

### El twister, desde la PSRAM

Un twister es una columna de sección cuadrada que gira, y cada línea de la pantalla es
un corte horizontal de ella: de una línea a otra solo cambia el ángulo. Así que
`tools/gen_twister.py` dibuja una vez cada corte, de 1 píxel de alto: 128 rebanadas
que cubren 180° (las caras opuestas son del mismo color), con 1,4° entre una y otra.
Ocupan las líneas 0-127 del mapa (16 filas de 13 celdas, 136 tiles). Cada fila de
tiles usa una paleta, con el brillo de sus dos caras visibles. Los cantos son
transparentes, así que el fondo los dibuja como un filo oscuro.

En cada frame, `twist.s` escribe las 240 entradas de cada tabla por línea:

- **Líneas 0-171 (la columna):** el ángulo avanza un poco en cada línea, y eso es lo
  que la retuerce. Una curva lo deforma, y la tabla X la hace ondular y la lleva de un
  lado a otro.
- **Líneas 172-175 (la orilla):** vacías. En la 172, la IRQ de línea cambia los 21
  colores y el fondo por sus versiones de agua, más oscuras y azuladas.
- **Líneas 176-239 (el agua):** cada una repite al revés una línea de la columna, con
  ondas en X y en Y.

En total gasta unos 25.000 ciclos por frame. En el VBLANK vuelven los colores de
arriba.

La RAM del programa estaba llena, así que esta escena no está en `aurora.bin`. Su
código, sus tablas y su BSS se enlazan en la zona `OVL` de `$E000-$EFFF`, que es la
ventana de los bancos de PSRAM. Al arrancar, `main.c`:

1. Copia `AURORA.OVL` de la SD a la PSRAM `$080000` con `rom_ps_load` (la ROM API del
   monitor v3.7.0).
2. Pone la ventana en el banco 128.
3. Comprueba la firma de `$E000`, que son las direcciones de `twist_init` y
   `twist_frame` de esta compilación.

A partir de ahí el secuenciador llama a esas funciones como a cualquier otra escena,
y la CPU ejecuta el código directamente desde la PSRAM. Los datos de `TWIST.DAT` van
detrás, en `$081000`, y la escena los lee por el puerto (`$C063-$C066`).

## Detalles técnicos

- El color 3 de la paleta de fondo 3 es `BG_COLOR`. Por eso las barras y el plasma usan
  23 ranuras de color y no 24, y el texto nunca usa la paleta 3.
- La música avanza una vez por cada VBLANK que cuenta la IRQ, así que no se atrasa
  aunque una escena tarde en prepararse.
- `mapbuf` y `attrbuf` (4 KB) solo hacen falta para preparar el mapa: después sirven de
  memoria de trabajo (la onda Y del plasma, las tablas del enjambre, los mapas del cubo).
  El programa ocupa casi toda la RAM, de `$0800` a `$7D5D`. Por eso la escena 6 vive en
  la PSRAM.
- En el emulador hace falta una versión que pinte línea a línea (EmuladorFpga6502 de
  diciembre de 2026 o posterior). Con una anterior, que dibuja el frame de una vez, la
  escena 4 muestra solo el enjambre de arriba y en la escena 6 el agua sale con los
  colores de arriba.
