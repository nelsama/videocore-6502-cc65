# Changelog

Historial de cambios y correcciones de la biblioteca `vc`.

El formato sigue, de forma ligera, [Keep a Changelog](https://keepachangelog.com/).
La documentación de uso está en [`VIDEO-LIB.md`](VIDEO-LIB.md); este archivo es
solo el registro de cambios.

---

## [Sin publicar]

> **Alineado con:** Manual de Programación del Core de Vídeo **v3.4**
> (hardware de referencia `6502_board_v3`, con **setup de VRAM por hardware**). Ver
> [`07-MANUAL-PROGRAMACION.md`](07-MANUAL-PROGRAMACION.md). Al recompilar el core,
> revisa esa versión antes de dar por buena esta de la librería.
>
> Última revisión frente al core: `e4c959b` (2026-11-30). Anteriores: `e396a49`, `0ae9253`, `7ac602f`, `f8e2069`, `b2aff50`,
> `182d505`, `c40db9c`, `9d7b89f`, `cac7049`, `b545716`, `109fc5f`, `ac34350`,
> `0633341`, `bd5e160`, `57774ed`. Sin cambios de registros ni de firmas de la API.

### Demo AURORA

- Nuevo ejemplo `examples/aurora`: demo de 7 escenas con música SID que usa todo el
  hardware (tablas de scroll X e Y por línea, bandas, 64 sprites multiplexados con la IRQ
  de línea y la OAM sombra, multiplicador/divisor, colisión sprite↔sprite, fundido, 8+8
  paletas). Todas las escenas a 60 frames por segundo, probada en la placa.

### Franjas en la tabla de scroll por línea (fpga-6502-16k Fase 28, monitor v3.11.0)

- `vc_line_scroll_run(eje, primera, cuantas, valor)`: el mismo valor en `cuantas`
  líneas seguidas con una sola escritura (`LS_COUNT`, `$D828`); deja `LS_COUNT` en 1.
  Un fondo de parallax de 5 franjas cuesta 5 escrituras en vez de 240.
- `VID_LS_COUNT` en `video.h` y `vc.inc`. Test `ls_run_test`.
- La misma función en la ROM (monitor v3.11.0, tabla `V2`) y en `vcrom.lib`.
- Nuevo ejemplo `examples/lsrun` (pruebas por la UART, medida de tiempo y demo de
  parallax). En la placa, la tabla X entera línea a línea tarda 2.750 µs; 5 franjas
  + 40 líneas de agua, 977 µs.

### Puerto de VRAM con lectura y auto-incremento (fpga-6502-16k Fase 27, monitor v3.10.0)

Los programas anteriores siguen funcionando igual: `$D802` escribe como siempre y lo
nuevo está en registros que antes no existían.

- `vc_read(area, addr)`: lee un byte de la VRAM (`$D802` ahora se lee).
- `vc_write_n` / `vc_read_n(area, addr, ptr, n)`: `n` bytes seguidos por `$D82F`, que
  avanza solo; `vc_vram_step(paso)` fija el paso (`$D82E`; 64 = columna del mapa).
  En los patrones los bloques van con los planos alternados.
- `VID_STEP`, `VID_DATA_INC` y `VC_AREA_*` en `video.h`; `VID_STEP`/`VID_DATA_INC` en
  `vc.inc`. Módulo `vram_port.s`, test `vram_port_test`.
- Las mismas cuatro funciones en la ROM (monitor v3.10.0, tabla `V2`) y en `vcrom.lib`.
- Nuevo ejemplo `examples/vramport` (prueba del hardware por la UART, en la placa).

### Monitor v3.9.0: todo el core de vídeo en la ROM

- La ROM tiene ahora todo lo de la librería que es del core de vídeo: una segunda
  tabla (`V2`, `$BDC0`) con `vc_irq_install`, `vc_irq_remove`, `vc_wait_frame`,
  `vc_irq_line`, `vc_spr_hit` (48 sprites), `vc_fade`, `vc_fade_out`, `vc_fade_in`
  y un `oam_dma` de 240 bytes, más `vc_frames` y `vc_fade_level` en `$0770-$0771`.
- Para usarlas sin enlazar `vc.lib`: las macros `rom_vc_*` de `romapi.h`, o el puente
  `vcrom.lib` del monitor con los mismos nombres `vc_*` (comprobar `vc_rom_v2()`).
  Probado con `examples/irqmath` enlazado contra `vcrom.lib`.
- La librería no cambia: sigue teniendo sus propias copias para quien la enlaza.
- AURORA se enlaza ahora contra `vcrom.lib`: el vídeo sale de la ROM y el binario baja
  de 21.888 a 21.225 bytes, con los mismos frames por segundo (probada en la placa y en
  el emulador). Necesita el monitor v3.9.0; con uno anterior lo avisa y sale.

### Core de 48 sprites (fpga-6502-16k Fase 26, monitor v3.8.0)

Los programas anteriores siguen funcionando igual: los sprites 32-47 arrancan ocultos,
el SETUP (`vc_clear_vram`) los vuelve a ocultar y la copia de la sombra solo los incluye
cuando el programa escribe en `$D9A0`-`$D9EF`.

- `VC_NUM_SPRITES` pasa de 32 a **48**. Los sprites 32-47 van a continuación: sombra
  `$D9A0`-`$D9EF` (`VC_OAM_SHADOW[32..47]`) y direcciones 160-239 del puerto.
- `vc_clear_oam()` apaga los 48 y `vc_oam_dma()` copia 240 bytes: el array tiene que
  ser de `VC_NUM_SPRITES` (un `vc_sprite_t oam[32]` escrito a mano se queda corto).
- `vc_spr_hit(n)` acepta 0-47: los sprites 32-47 están en `$D826`-`$D827`
  (`VID_SPR_COLL2`), después de `FADE`.
- Con el core de 32 sprites todo sigue funcionando, pero solo se ven los 0-31.
- Nuevo ejemplo `examples/sprites48` (comprueba por la UART la compatibilidad y mueve
  48 bolas). Tests `f23_test` (sprites 33, 40 y 47) y `ls_dma_test` (240 bytes).
- AURORA: la escena 4 pasa a 96 sprites (dos enjambres de 48, como mucho 12 por
  línea) y las estrellas 3D de la escena 5 a 48. Mismos fps en la placa.

### Core con fundido por hardware (fpga-6502-16k Fase 24, monitor v3.6.1)

- **Fundido** (`$D825`): `vc_fade(valor)`, `vc_fade_out(frames)`, `vc_fade_in(frames)`,
  `vc_fade_level`, `VC_FADE_WHITE` y `VC_FADE_MAX`. Módulo `fade.s`.
- Registro `VID_FADE` en `video.h` y `vc.inc` (también con `TEST_HOOKS`).
- Nuevo ejemplo `examples/fade` (probado en la placa) y test `f24_test`.

### Core con IRQ de vídeo, colisión sprite↔sprite y multiplicador/divisor (fpga-6502-16k, monitor v3.6.0)

Los programas anteriores siguen funcionando igual: las IRQ de vídeo arrancan apagadas
y los registros nuevos no cambian nada si no se usan.

- **IRQ de vídeo** (`$D81E`-`$D820`, monitor v3.6.0 con vector en `$077E`):
  `vc_irq_install()`, `vc_wait_frame()`, `vc_irq_line(linea, rutina)`,
  `vc_irq_remove()` y el contador `vc_frames`. Módulo `irq.s`.
- **Colisión sprite↔sprite por hardware** (`$D821`-`$D824`): `vc_spr_hit(n)` y
  `VC_STATUS_SPR_HIT`. Módulo `spr_hit.s`.
- **Multiplicador/divisor** (`$C050`-`$C05F`): nuevo `mathhw.h` con `hw_mul16`,
  `hw_muls16`, `hw_div16`, `hw_mod16`, `hw_divs16`, `hw_mods16` y las macros `MU_*`.
  Módulo `mathhw.s`.
- Registros nuevos en `video.h` y `vc.inc`: `VID_IRQ_CTRL`, `VID_IRQ_LINE`,
  `VID_IRQ_STAT`, `VID_SPR_COLL` (también con `TEST_HOOKS`), y `VC_IRQ_VBLANK`,
  `VC_IRQ_LINE`. En `vc.inc`, `IRQ_VEC` y `MU_*`.
- Nuevo test `f23_test`. Probado en la placa con un programa en C: mismos resultados
  que en el emulador.

### Core con tabla por línea, OAM sombra y 16 sprites por línea (fpga-6502-16k, monitor v3.5.0)

Los programas anteriores siguen funcionando igual: la tabla arranca apagada, la OAM
sombra solo se copia si se pide, y con 12 sprites o menos por línea no cambia nada.

- **Tabla de scroll por línea** (`$D819`-`$D81C`): `vc_line_scroll_enable(ejes)`,
  `vc_line_scroll_set(eje, linea, valor)`, `vc_line_scroll_load(eje, primera, cuantas,
  valores)` y `vc_line_scroll_fill(eje, valor)`, con `VC_LS_X`, `VC_LS_Y` y
  `VC_LS_LINES`. Módulo `line_scroll.s`.
- **OAM sombra** (`$D900`-`$D99F` y `$D81D`, de lectura y escritura): el juego puede
  usarla directamente como su tabla de sprites (`VC_OAM_SHADOW[n]`) y llamar a
  `vc_oam_commit()`; `vc_oam_dma(const vc_sprite_t *oam)` copia un array en RAM a la sombra y pide la copia a la OAM, que el hardware hace al empezar
  el próximo VBLANK (atómica, sin parar el CPU). Módulo `oam_dma.s`.
- **16 sprites por línea**: `VC_SPRITES_PER_LINE` = 16 (antes 12).
- Registros nuevos en `video.h` y `vc.inc`: `VID_LS_CTRL`, `VID_LS_LINE`, `VID_LS_LO`,
  `VID_LS_HI`, `VID_OAM_COMMIT` (también con `TEST_HOOKS`) y `VID_OAM_SHADOW` en `vc.inc`.
- Nuevo ejemplo `examples/raster` y test `ls_dma_test`.

### Core con 512 tiles y 256 patrones de sprite (fpga-6502-16k, monitor v3.4.0)

Los programas anteriores siguen funcionando igual: dejan a 0 el bit 3 del atributo y
usan patrones de sprite 0-127.

- **512 tiles de fondo** en dos bancos de 256. El banco de cada celda es el bit 3 del
  atributo: `VC_ATTR_BANK1` (`$08`). Macros `VC_TILE_LO(t)` y `VC_TILE_BANK(t)` para
  repartir un tile 0-511 entre celda y atributo. Áreas `VC_AREA_PAT_BG0_B1` (`$90`) y
  `VC_AREA_PAT_BG1_B1` (`$B0`). `VC_NUM_TILES` = 512, nuevo `VC_NUM_TILES_BANK` = 256.
- Funciones nuevas: `vc_load_bg_pattern_bank(banco, tile, p0, p1)` y
  `vc_load_tiles_bank(banco, base, count, p0, p1)`. Las de siempre siguen cargando el
  banco 0.
- **256 patrones de sprite** (antes 128): `VC_NUM_SPRITE_PAT` = 256 y el campo TILE
  usa los 8 bits. `vc_load_spr_pattern()` ya generaba bien la dirección.
- `vc_clear_bg_patterns()` limpia los dos bancos y `vc_clear_spr_patterns()` los 256
  patrones de sprite.
- `vc_set_cell_attr()` combina `(flags & $F8) | (paleta & $07)`: antes era
  `(flags & $F0) | (paleta & $0F)`, que perdía `VC_ATTR_BANK1` y dejaba que una paleta
  mayor que 7 lo activara.
- Nuevo ejemplo `examples/bancos` y test `tile_bank_test`.

### Core con 8+8 paletas y atributo de tile completo (fpga-6502-16k, monitor v3.3.0)

Los programas anteriores siguen funcionando igual: los bits nuevos van a 0 en ellos.

- **8 paletas de fondo y 8 de sprite.** Constantes `VC_BGPAL_4..7` (4-7) y
  `VC_SPPAL_4..7` (`$08`-`$0B`, ya codificadas para FLAGS: el tercer bit de paleta
  de sprite es el bit 3, porque el 2 es `VC_SPR_XBIT8`). Nuevas `VC_SPR_PAL(n)`,
  `VC_SPR_PAL_HI`, `VC_PAL_BG_HI_BASE` y `VC_PAL_SPR_HI_BASE`.
- **Mapa de paletas de 64 entradas:** 0-15 fondo 0-3, 16-31 sprite 0-3, 32-47 fondo
  4-7, 48-63 sprite 4-7. `VC_PAL_BG`/`VC_PAL_SPR`, `vc_pal_set_bg/spr` y
  `vc_pal_load_bg/spr` calculan la entrada nueva (módulo `pal_entry.s`) y aceptan
  la paleta de sprite como 0-7 o como `$08`-`$0B`.
- **Atributo de tile:** `VC_ATTR_FLIP_X` (`$20`), `VC_ATTR_FLIP_Y` (`$40`) y
  `VC_ATTR_PRIO` (`$80`, la celda tapa a los sprites).
- `vc_put_str_pal()` acepta paletas 0-7 (antes cortaba a 0-3).
- **Corregido:** `vc_sprite16_set()` borraba el bit 3 de los flags (`AND #$F7`) en vez
  del bit 8 de X (`$04`). Ahora borra `VC_SPR_XBIT8` y respeta la paleta alta.
- Nuevo ejemplo `examples/novedades`: pantalla de prueba de flips, paletas 4-7 y
  prioridad de celda. **Probado en la placa**: flips, paletas 4-7 de fondo y sprite,
  PRIO de celda y `PAL_PTR` de 6 bits (el margen sigue azul).
- La ROM del monitor v3.3.0 lleva los mismos cambios (`vc_pal_*`, `vc_put_str_pal`
  y `vc_sprite16_set`); la tabla de vídeo pasa a la versión 2 (`$BE42`).
- Tests: `pal_bank_test` (entradas de las paletas 4-7) y un caso nuevo en
  `sprite16_test` (bit 3 de FLAGS).

### Core `e4c959b` y monitor v3.x

- **128 patrones de sprite** (antes 64): `VC_NUM_SPRITE_PAT` = 128 y el campo
  `TILE` va de 0 a 127. `vc_load_spr_pattern()` ya generaba bien la dirección.
- **Corregido:** `vc_clear_spr_patterns()` solo limpiaba los patrones 0-63; ahora
  limpia los 128.
- **Mapa de memoria para el monitor v2.9.0 o posterior:** el programa (código, datos
  y BSS) ocupa `$0800-$7DFF` seguido, y la pila `$7E00-$7FFF`. Desaparece la zona
  `HIRAM`. La página cero del programa empieza en `$28`, porque el monitor v3.x
  ocupa `$02-$27`.
- Manual del core actualizado (HDMI con audio y ROM del monitor: sin efecto en la API).

### Reducción de tamaño

- **Toda la biblioteca en ensamblador, un módulo por función**: 2280 → **1218 B** de
  código y 38 → **0 B** de Zero Page propia (usa los temporales de cc65). La API no
  cambia. Los ejemplos bajan entre 1,4 y 1,9 KB.
- Sustituye a `video.s`, `collide.s` y `gfx*.c`. El `ptr` de Zero Page que importan
  algunos juegos se conserva en `compat_ptr.s`.
- `startup.s` pone a cero el BSS con menos código y sin Zero Page propia.
- **Corregido:** `vc_box_overlap()`/`vc_box_contains()` devolvían basura en X.
- Los tests de cajas usan la API pública; `cl_overlap`/`cl_point` ya no existen.
- Verificado con 120.250 llamadas aleatorias frente a la versión anterior (VRAM,
  OAM, paletas, registros, retornos y pila). `vc_clear_*_patterns` limpia ahora un
  plano y luego el otro: mismo resultado final.

### Actualización al core v3.1

- **12 sprites por línea** (antes 8): `VC_SPRITES_PER_LINE` pasa a 12.
- **Transparencia entre sprites**: gana el opaco de menor índice. Es automática.
  Sustituye a lo indicado más abajo para el core `0ae9253`.
- **`VC_STATUS_OVERFLOW`** se activa al llegar a 12 y se recalcula en cada línea.
- **RAM de 32 KB**: la pila pasa a `$7E00-$7FFF` (mapa definitivo en la sección
  de arriba). `startup.s` toma el tope de `__STACKSTART__` en vez de `$3DFF` fijo:
  **copia ambos a la vez** en los juegos. ⚠️ Con un core de 16 KB este mapa no
  funciona. Además, la pila ya no crece sobre el final de la zona del programa.
- **Corregido:** `vc_clear_vram()` solo borra los patrones de fondo 0-7 y de sprite
  0-2; la documentación decía que los borraba todos.
- Manual del core v3.1 copiado. `$C005` (pulsadores) no es de vídeo y no entra en la API.

### Corregido

- **La librería exponía `VC_ATTR_PRIO`, `VC_ATTR_FLIP_X` y `VC_ATTR_FLIP_Y`, que no
  hacen nada.** El RTL del core solo lee **tres bits** del byte de atributo: paleta
  en 1:0 y `SOLIDO` en el bit 4. Los bits 5 (FLIP_X), 6 (FLIP_Y) y 7 (PRIO) llegan a
  la BSRAM y **se descartan**. Se han eliminado de `video.h` y de la documentación
  (no los usaba ningún ejemplo). Para voltear o dar prioridad hay que usar **sprites**
  o patrones de tile distintos. Detectado al revisar el core `b545716`.

- **Los patrones de sprite ya no arrancan con arte de demo.** El manual decía que
  0-2 traían formas de demo y había que sobrescribirlos; el core actual los inicializa
  **a cero**. Corregido en `VIDEO-LIB.md` y en la guía.

- **`vc_sprite_disable()` no ponía `X = 0`.** Solo escribía `Y = 248` y `COLL = 0`, así
  que el punto de colisión se quedaba en la **columna donde murió el sprite** (y con
  `scroll_y ≠ 0` en la fila 0, que sí suele ser sólida). Ahora deja `X = 0`,
  `Y = 248`, `FLAGS = 0` y `COLL = 0`: el punto cae en la fila 31, columna 0, fuera
  de pantalla. Detectado al montar la demo como banco de pruebas de `vc_solid_hit()`.
  Cubierto por `tests/disable_test.s`.

- **`vc_solid_hit()` devolvía la máscara `$20`, no `0/1`.** Funcionaba en `if (…)`,
  pero `== 1` nunca se cumplía. Ahora devuelve `0` o `1`. Si necesitas el byte
  completo de `STATUS`, usa `vc_status()`.

### Añadido

- **`vc_cell(col, row)` — versión FUNCIÓN de `VC_CELL`.** La macro repite el
  producto en **cada** uso con argumentos variables (~45 B por uso, medido); la
  función lo tiene una vez (32 B) y cada uso es un `jsr`. Con 8 usos el ahorro
  medido es de **~144 B**. La macro se conserva: gana con argumentos constantes
  (se pliega a 0), con columna constante y en bucles.

  Ojo: `(row << 6) | col` y `row * 64 + col` generan **el mismo código**; cc65 ya
  usa shifts, así que reescribirlo no ahorra nada.

### Cambiado

- **La capa de alto nivel se divide en módulos `.o`** para que el linker descarte
  lo que un juego no use (cc65 descarta por archivo, no por función). `gfx.c`
  pasa a ser 5 ficheros:

  | Módulo | Código |
  |---|---|
  | `gfx.o` (sprites, cajas, colisión) | 360 B |
  | `gfx_text.o` | 263 B |
  | `gfx_tiles.o` | 234 B |
  | `gfx_pal.o` | 145 B |
  | `gfx_vram.o` | 58 B |

  **La API no cambia**: mismas firmas, mismo `video.h`. Medido: `examples/palette`
  bajó de 4240 a **3807 B** (−433 B) al poder descartar `gfx.o`.

  `gfx_text.c` llama a `vc_put_attr` (asm) en vez de `vc_set_cell_attr` para no
  arrastrar `gfx_tiles.o` solo por escribir texto con color.

  **Los juegos no se ven afectados:** cada uno enlaza su copia en `lib/vc.lib`.

### Corregido

- **Corregidas dos imprecisiones sobre el atributo y los solapes de sprites**
  (core `0ae9253`). La tabla de áreas decía que el atributo guarda "flips/PRIO" y
  la de conceptos también; **esos bits no existen** en el fondo (solo paleta 1:0 y
  sólido). Se documenta además que **no hay transparencia entre sprites**: donde el
  de delante es transparente se ve el fondo, no el sprite de atrás.

- **Documentado qué pasa al escribir fuera de VBLANK** (core `0ae9253`). La VRAM
  **no se corrompe** (doble puerto): el efecto es *tearing*. La OAM tampoco es más
  segura. Única excepción: durante init/SETUP las escrituras se ignoran.

  ⚠️ **El emulador no reproduce el tearing** (renderiza por frame completo), así
  que depurar ahí no valida las escrituras fuera de VBLANK.

- **Los patrones de sprite 0-2 y los tiles de fondo 0-7 SÍ traen arte de demo**
  (core `f8e2069`). La revisión anterior del manual decía lo contrario (que
  arrancaban a cero) y esta librería lo copió; **estaba mal**. Corregido en
  `VIDEO-LIB.md` y en la guía. Un setup de VRAM los deja a cero.

- **Documentado el efecto colateral de reescribir una entrada de paleta** (core
  `b2aff50`). Una entrada es **compartida**: cambiarla afecta a los tiles gráficos
  **y** al texto de esa paleta, no solo a uno. Se documenta el reparto fondo
  (0-15) / sprite (16-31), que los colores 0 son transparentes y el truco de
  reservar una paleta entera para el texto. Aviso añadido también en `video.h`
  sobre `vc_pal_set_bg()`.

- **`vc_set_font_color(0-3)` — color global del trazo de la fuente** (`$D818`, core
  `cac7049`). La fuente se expande con una sola entrada de paleta para el trazo;
  hasta ahora estaba fija a 3. El valor 0 la deja **invisible**.

  ⚠️ Es **global** y **no repinta**: hay que re-expandir con el setup (`$D816`), que
  además **limpia el tilemap**, así que cambiarlo obliga a redibujar la pantalla.
  Para varios colores a la vez se usa la **paleta de cada celda**.

  Soporte añadido: registro `VID_FONT_COLOR`, función, test
  (`tests/fontcolor_test.s`) y documentación. Además `video.h` ahora respeta
  `TEST_HOOKS` redirigiendo los registros a RAM, para poder probarlos en sim65.

  **Verificado en emulador** (tras el commit `f7d993e` del emulador, que implementa
  `$D818`): con un solo setup y `vc_set_font_color(1)`, cuatro textos con distinta
  paleta de celda salen en cuatro colores distintos, sin repintar.

- **Test de regresión `tests/disable_test.s`** (añadido al `tests/run.sh`). Comprueba
  qué escribe `vc_sprite_disable()` en el OAM. Enlaza `gfx.c` de verdad, así que si
  la implementación cambia, el test lo detecta.

- **`VC_COLL_TOPLEFT`** (`$00`, esquina superior izquierda). El manual lo documenta en
  la tabla de `COLL_POINT` y sirve como punto "neutro".

- **Informe de bug del core: `docs/BUG-solid-hit-ignora-scroll.md`.** Documenta que el
  barrido de colisión sprite↔tile **ignoraba el scroll** (`celda = (X+dx)/8` sin
  sumar `scroll_x`), mientras que el dibujado **sí** lo aplica. Con scroll activo,
  `vc_solid_hit()` se disparaba con celdas que no estaban debajo del sprite en
  pantalla. **Corregido en el core `cc645d3` (v2.9)** y replicado en el emulador:
  ahora la celda se calcula con el scroll aplicado. Limitación residual: con **split
  de raster** el hardware tiene un único scroll, así que la colisión solo es exacta
  en la última banda dibujada (manual §10.1). Incluye el procedimiento de
  **verificación en emulador**: con split se midió un desfase de **19 columnas**
  (152 px); con la prueba de control **sin split** la celda coincide en todas las
  muestras estables, lo que confirma la corrección del core.

- **Manual del core actualizado a la revisión vigente (v2.9).** Copiado desde el
  proyecto FPGA (`fpga-6502-16k`). Novedades relevantes:
  - §2.5: registro de sistema `$C004` (`USER_FLAG`, fuera del dominio de reset;
    **no** es un registro de vídeo, así que **no** entra en esta API).
  - §6.0: los patrones de sprite **0-2 no arrancan vacíos** (el core graba ahí
    formas de demo); **no están reservados**, los 64 patrones son utilizables si se
    sobrescriben. El setup los deja a cero. Lo mismo con los **tiles de fondo 0-7**.
  - §6.2b: `SCALE2X` **duplica píxeles de un solo patrón** (no compone 4 cuadrantes).
  - §4.4: el auto-incremento de `PAL_PTR` **satura en 31**.
  - §6.1 y §10.1: `Y ≥ 248` **solo desactiva el dibujado**; el barrido de colisión
    **no filtra por `Y`**, así que un sprite aparcado puede activar `SOLID_HIT`.
  - §10.3: el cálculo de celda **no recorta a pantalla** y `Y = 255` **desborda**
    (`255 + dy` envuelve a la fila 0).
  - Confirmado como límite duro de hardware: **8 sprites por línea**.

- **Guía de juegos sin scroll (`docs/GUIA-JUEGOS-SIN-SCROLL.md`).** Documento
  autocontenido (pensado también para asistentes de IA) para construir un juego de
  pantalla fija: hardware resumido, arranque del proyecto (makefile, mapa de memoria,
  esqueleto de `game.c`), patrón "rejilla en tiles + actores en sprites", colisiones,
  cinco arquetipos (Snake, Space Invaders, Pac-Man, Arkanoid, Tetris), snippets
  reutilizables, rendimiento, depuración y checklist. Destilado de los cinco juegos
  reales que usan la biblioteca. Enlazada desde el `README.md`.

- **Setup de VRAM por hardware (`$D816`/`$D817`).** El core puede limpiar la VRAM y
  recargar la fuente en hardware (~120-275 µs). Nueva función:
  - `vc_wait_setup()` — espera a que termine el setup (`BUSY=0`).
  - Macros `VID_SETUP` / `VID_SETUP_ST` y constante `VC_SETUP_BUSY` en `video.h`.

- **Guía de conceptos (`docs/CONCEPTOS-JUEGO.md`).** Documento introductorio para quien
  sabe 6502 pero no conoce los gráficos de 8 bits: tile, patrón, tilemap, atributos,
  sprite, OAM, scroll, bandas (split de raster), paletas, VBLANK, colisiones, modo
  texto y el esqueleto de un juego. Enlazado desde el `README.md`. `VIDEO-LIB.md` queda
  como referencia de API.

- **Color de fondo global (`BG_COLOR`).** El manual del core lo define como la entrada
  15 del banco de fondo, sin registro propio; hasta ahora solo se podía tocar de forma
  indirecta (`vc_pal_set_bg(3, 3, ...)`). Nuevo helper dedicado:
  - `vc_set_bgcolor(rgb444)` (`gfx.c`) — fija el color de fondo y del margen.
  - Constantes `VC_PAL_BGCOLOR` (=15) y `VC_BG_COLOR_DEFAULT` (=`$48C`) en `video.h`.
  - Los ejemplos (`demo`, `collision`, `animation`, `palette`) fijan ahora el fondo
    a `VC_BG_COLOR_DEFAULT` en su arranque, en vez de depender del valor que deje el
    hardware al inicializar la VRAM.

### Cambiado

- **`vc_clear_vram()` usa ahora el setup de VRAM por hardware.** Antes recorría las
  2048 celdas del tilemap desde el CPU (~ms); ahora dispara el setup del core
  (`$D816`) y espera a que termine (~120-275 µs). **Cambio de comportamiento:**
  - Además de tilemap/atributos/OAM, ahora **borra los patrones** de fondo y de sprite;
    el setup **recarga la fuente de texto** (`$20-$7F`) automáticamente.
  - Si el juego había dibujado tiles propios en `$20-$7F`, **se pierden** (ese rango
    vuelve a ser la fuente).
  - Mientras corre el setup, las escrituras de CPU a VRAM/OAM se ignoran;
    `vc_clear_vram()` espera a que acabe antes de retornar.
  - Los cuatro ejemplos actualizados; sus comentarios ya no asumen que los patrones
    sobreviven al clear.

- **Constantes de paleta renombradas a índices neutros (cambio incompatible).** Los
  nombres anteriores describían el color *por defecto* de cada paleta, lo que engañaba
  ahora que las paletas son reprogramables (`$D813-$D815`). Renombrados:
  - `VC_BGPAL_TEXT/TERRAIN/VEGETATION/TEXTGREEN` -> `VC_BGPAL_0/1/2/3`.
  - `VC_SPPAL_HEART/BLUE/MAGENTA/GREEN` -> `VC_SPPAL_0/1/2/3`.
  - `VC_TINTA_BLANCA`/`VC_TINTA_VERDE` -> `VC_TINTA(paleta)` (p. ej.
    `VC_TINTA(VC_BGPAL_0)`).
  - `VC_COLOR0..3` sin cambios (ya eran neutros).

  Los colores de cada paleta siguen siendo los mismos **presets por defecto**; lo que
  cambia es que el nombre ya no afirma un color concreto. Migrados los cuatro ejemplos
  y toda la documentación.

### Corregido

- **`vc_sprite_disable()` y `vc_clear_oam()` limpian ahora el `COLL_POINT`.** El manual
  actualizado confirmó que **`Y ≥ 248` solo desactiva el dibujado**: el barrido de
  colisión recorre los 32 sprites **sin filtrar por `Y`**, así que un sprite
  "aparcado" podía seguir activando `SOLID_HIT` si su `COLL_POINT` caía sobre una
  celda sólida.

  - `vc_sprite_disable(spr)` → escribe `Y = 248` **y** `COLL = $00`.
  - `vc_clear_oam()` → escribe `Y = 248` **y** `COLL = $00` en los 32 sprites.
  - **Coste:** +1 escritura OAM por sprite (+18 bytes en `video.s`). Sin cambios de
    firma: compatible.
  - **Falso positivo encontrado en `demo`:** lee `vc_solid_hit()` y marcaba como
    sólida la **fila 31**, que está fuera de pantalla pero es justo donde caen los
    sprites aparcados (`Y = 248` → fila 31). Como el barrido no filtra por `Y`, el
    flag se activaba de forma permanente. **Corregido en el ejemplo**: el suelo
    sólido ahora es solo la fila 30 (la 31 sigue con tile visual, sin el bit).
    Verificado contra el emulador (`test_video` cubre exactamente este caso).
  - Los otros ejemplos y **ningún juego de `juegos_6502/`** estaban afectados
    (ninguno de esos juegos lee `SOLID_HIT`).

- **Ejemplos movidos a patrones de sprite ≥ 3.** `demo`, `collision` y `palette`
  usaban los patrones 0-2 (que arrancan con arte de demo del core). No es
  obligatorio (los 64 patrones son utilizables), pero usar ≥3 evita depender de que
  el juego sobrescriba los de demo.

- **Documentación alineada con el manual del core (`6502_board_v3`).**
  - `README.md`: corregido el árbol de `examples/` (`palette/` estaba mal anidado) y
    actualizada la cabecera (plataforma Tang Nano 9K / Gowin GW1NR-9, mención a
    paletas programables).
  - `docs/VIDEO-LIB.md`: corregida la referencia a la demo (`examples/demo/main.c`,
    no `src/main.c`); el manual **sí** se incluye en el repositorio
    (`docs/07-MANUAL-PROGRAMACION.md`); añadidos `vc_set_bgcolor`, `VC_PAL_BGCOLOR`
    y `VC_BG_COLOR_DEFAULT` a la referencia rápida; añadido `src/collide.s` a la
    tabla de archivos.
  - `docs/VIDEO-LIB.md`: aclarado que el banco de paleta de **sprite** es aparte
    (16-31, manual §4.2), por lo que `BG_COLOR` (entrada 15) **no** afecta a los sprites.

- **`vc_oam_put` escribía el índice del sprite en vez del dato.**
  `vc_oam_put(spr, field, data)` guardaba `data` en `VC_TILE`, pero los dos `popa`
  posteriores (para `field` y `spr`) dejaban `A = spr`. `oam_write` volvía a hacer
  `sta VC_TILE`, **pisando el dato con `spr`**. El campo se escribía con el índice
  del sprite, no con `data`.

  - **Síntoma:** para el sprite 0, cualquier `vc_oam_put(0, VC_OAM_TILE, n)` dejaba
    `TILE = 0` → el sprite dibujaba siempre el **patrón 0**. La animación por cambio
    de `TILE` parecía no funcionar, y engañaba como si el **hardware ignorase** el
    `TILE` (se llegó a sospechar un bug del core de vídeo, que resultó **no existir**).
  - **Corrección:** restaurar `A = data` antes de saltar a `oam_write`:

    ```asm
    _vc_oam_put:
            sta VC_TILE            ; data
            jsr popa
            sta VC_FIELD
            jsr popa
            sta VC_SPRIDX
            lda VC_TILE            ; restaurar A = data
            jmp oam_write
    ```

  - **Alcance:** solo `vc_oam_put` (y quienes lo usan, p. ej. `vc_sprite_disable`).
    `vc_sprite_set` y `vc_sprite_move` **no** estaban afectados (cargan `A` con el
    dato justo antes de llamar a `oam_write`).
  - **Test de regresión:** `tests/sprite_test.s` incluye ahora casos que llaman
    `vc_oam_put(0, VC_OAM_TILE, 0x2A)` y `vc_oam_put(4, VC_OAM_TILE, 0x2A)` y
    verifican que se escribe `0x2A` y no `spr`. (Con el bug, el test falla con
    `exit=51`.)

  > **Lección:** al depurar "el hardware ignora X", comprobar **primero** que la
  > librería escribe el valor correcto. Un byte mal pasado puede parecer un bug de
  > hardware.

### Pendiente / ideas (no implementado)

Anotado para valorar más adelante. **Nada de esto está en la API actual.**

- **`vc_sprite16_set` con punto de colisión configurable.** Hoy escribe siempre
  `COLL = $24` (`VC_COLL_CENTER`) en los 4 cuadrantes; el valor está *hardcodeado*
  en `spr16_quad` (`lda #$24`) y la función no acepta un parámetro para cambiarlo.
  Opciones:
  - añadir un parámetro `coll` (rompe la firma actual), o
  - nueva `vc_sprite16_set_coll(first, x, y, tile0, flags, coll)`, o
  - variante que deje la colisión solo en los cuadrantes que se indiquen.

  Mientras tanto el usuario puede **sobrescribir** `VC_OAM_COLL` de los cuadrantes
  con `vc_oam_put` después de llamar a `vc_sprite16_set`.

- **Helpers de composición 16×8 y 8×16.** Hoy solo existe el atajo 2×2. Añadir
  funciones que compongan 2 sprites en horizontal o vertical, cuidando los mismos
  puntos que resuelve la de 16×16:
  - **desplazamiento**: `+8` en X (16×8) o en Y (8×16), con el **bit 8 de X**
    gestionado (X de 9 bits, suma de 16 bits);
  - **patrones**: `tile0` y `tile0+1`;
  - **colisión**: decidir `COLL` (centro por defecto, o configurable como arriba);
  - **flip**: si se voltea en X, además de `VC_SPR_FLIP_X` hay que **intercambiar**
    las posiciones de las dos mitades (un helper lo haría solo);
  - **slots OAM**: reservar 2 consecutivos, y documentar el **límite de 8 sprites
    por línea** (16×8 = 2 por línea; 8×16 = 1 por cada una de sus 2 filas).

  Mientras tanto se hace a mano con `vc_sprite_move` + `vc_oam_put` (ver
  `docs/VIDEO-LIB.md`, sección de sprites).

- **Tamaños arbitrarios N×M.** Generalizar la composición (32×16, 24×8, …) sobre
  una rejilla de celdas de 8×8, con una única función que reciba filas y columnas.

- ~~Borrar `gfx.c` para enlazar solo lo usado~~ — **APLICADO**. `gfx.c` (un único
  objeto de 1006 B) se dividió en cinco módulos. Ver *Cambiado* arriba y la sección
  *Coste de tamaño* de `VIDEO-LIB.md`. Medido: `examples/palette` bajó de 4240 a
  3807 B.

## [Inicial]

### Corregido

- **Convención de llamada cc65 en `video.s`.** La primera versión asumía "todo por
  el stack" y leía todos los argumentos con `popa`. `vc_fill_tilemap(0)` leía basura
  del stack (el `0` iba en A y el stack estaba vacío) y el tilemap se llenaba de
  **patrones aleatorios**. Se corrigió cada función según la convención real de cc65
  (el último argumento va en `A` / `A+X`, no en el stack). Ver `VIDEO-LIB.md` →
  "Convención de llamada cc65".

- **Dirección de patrón para tiles ≥ 32.** `vc_load_bg_pattern` calculaba
  `dir = tile*8 + fila` con solo 3 `asl` sobre el byte del tile, recogiendo un único
  bit de acarreo. Para `tile ≥ 32`, `tile*8 ≥ 256` (hacen falta 11 bits) y se
  perdían los bits 9 y 10. Ahora se calcula en 16 bits (`VC_PATHI:VC_PATDIR`) y
  `calc_pat_dir` propaga el acarreo. Cubierto por `tests/pat_base_test.s`.

### Añadido

- Tests unitarios en ensamblador con `sim65` (`tests/`): colisiones AABB, sprites
  8×8 y 16×16, dirección de patrón, y `vc_sprite_set`.
- Núcleo de colisiones AABB en ensamblador (`src/collide.s`).
- Ejemplos: `examples/demo`, `examples/collision`, `examples/animation`.
