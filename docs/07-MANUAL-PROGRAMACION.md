# Manual de Programación del Core de Vídeo

**Plataforma:** computador 6502 sobre Sipeed Tang Nano 9K (Gowin GW1NR‑9)
**Salida:** HDMI, 320×240 lógicos (720×480 físicos, escalado 2×), 60 Hz
**Modelo:** coprocesador gráfico estilo NES/VIC‑II (tiles + sprites, **sin framebuffer**)
**Público:** programadores y asistentes de IA que escriban juegos en ensamblador 6502.

> Este manual es **autocontenido**: describe el comportamiento del vídeo como una
> **caja negra** (registros y memoria). No necesitas conocer cómo está hecho por
> dentro. Los ejemplos están en ensamblador (ca65 / cc65).

**Versión del manual:** 3.8 (2026-12-09). **32 KB de RAM** (`$0000-$7FFF`), **4 MB
de PSRAM** por bancos (§2.8) y **48 sprites** (§6.6).
En 3.8: franjas en la tabla de scroll por línea: un valor en N líneas con una escritura (`LS_COUNT`, §8.3).
En 3.7: la VRAM se lee y el puerto tiene auto-incremento (`$D82E`/`$D82F`, §2.4b).
En 3.6: 48 sprites, compatibles con los programas de 32 (§6.6).
En 3.5: bancos de PSRAM, con una ventana de 4 KB en `$E000` y un puerto (§2.8).
En 3.4: fundido a negro o a blanco por hardware (§4.6).
En 3.3: IRQ de vídeo (§11.4), colisión sprite↔sprite por hardware (§10.5) y
multiplicador/divisor (§2.7).
En 3.2: 16 sprites por línea (§6.2c), OAM sombra (§6.5) y tabla de scroll por línea (§8.3).
En 3.0: 12 sprites por línea, transparencia
entre sprites y comportamiento exacto de `OVERFLOW`; resumen en el Apéndice B.1.

**Hardware de referencia:** `6502_board_v3` (módulo de vídeo cerrado: tiles + sprites
+ texto + scroll + split de raster + colisión sprite↔tile y sprite↔sprite + IRQ de
vídeo + setup de VRAM por hardware).
Si recompilas el hardware, anota aquí la versión del manual correspondiente.

---

## Índice

1. [Visión general y modelo mental](#1-visión-general-y-modelo-mental)
2. [Mapa de memoria](#2-mapa-de-memoria)
3. [Resolución, coordenadas y unidades](#3-resolución-coordenadas-y-unidades)
4. [Colores y paletas](#4-colores-y-paletas)
5. [El fondo: tiles y tilemap](#5-el-fondo-tiles-y-tilemap)
6. [Sprites (OAM)](#6-sprites-oam)
7. [Scroll](#7-scroll)
8. [Split de raster (bandas / HUD)](#8-split-de-raster-bandas--hud)
9. [Modo texto](#9-modo-texto)
10. [Colisiones: sprite↔tile y sprite↔sprite](#10-colisiones-spritetile-y-spritesprite)
11. [STATUS, VBLANK e IRQ de vídeo](#11-status-vblank-e-irq-de-vídeo)
12. [Recetas completas](#12-recetas-completas)
13. [Limitaciones y buenas prácticas](#13-limitaciones-y-buenas-prácticas)
14. [Esqueleto de juego](#14-esqueleto-de-juego)
15. [Apéndice A — Chuletas de referencia](#apéndice-a--chuletas-de-referencia)
16. [Apéndice B — Especificación para el emulador](#apéndice-b--especificación-para-el-emulador)

---

## 1. Visión general y modelo mental

El vídeo funciona como un **coprocesador gráfico**. Tú (el programa) **no dibujas
píxeles**: escribes **memoria de vídeo** (VRAM) y **registros**, y el vídeo se
encarga de generar la imagen. Para ti es una caja negra: solo importan sus registros
en `$D800`-`$D827`, la OAM sombra en `$D900`-`$D9EF` y la memoria de vídeo que llenas
a través de ellos.

Tres capas, de atrás a delante:

```
   ┌─────────────────────────────────────────┐
   │ MARGEN (barra de color `BG_COLOR`)      │  ← no dibujable
   ├─────────────────────────────────────────┤
   │ FONDO  (tiles 8×8 desde el tilemap)     │  ← capa 1
   ├─────────────────────────────────────────┤
   │ SPRITES (8×8, con prioridad/transparencia) │ ← capa 2
   └─────────────────────────────────────────┘
```

- **Pantalla visible:** 40×30 tiles = 320×240 píxeles lógicos.
- **Mapa de fondo:** 64×32 celdas (más grande que la pantalla → scroll).
- **Tiles:** 256 patrones de 8×8, 2 bpp (4 colores c/u).
- **Sprite:** 8×8 píxeles, con hasta **256 dibujos (patrones)** distintos, flips, escala
  2× y prioridad. Se controlan con la **OAM** (48 sprites).
- **Color 0 de sprite** = transparente. **Color 0 del fondo** = transparente
  (se ve `BG_COLOR` o un sprite detrás).

Todo se controla por **un puerto indirecto de 3 registros** (`$D800/$D801/$D802`)
para memoria, y **registros directos** para scroll/status/bandas.

### 1.1 Escribir en VRAM mientras se barre: qué pasa y qué NO

Es la duda más habitual, así que conviene ser exacto.

**La VRAM NO se corrompe.** Las escrituras del CPU y las lecturas del barrido van por
puertos distintos de la misma BSRAM (doble puerto). Escribir la celda 500 mientras el
barrido lee la celda 120 no afecta a ninguna de las dos: son operaciones
independientes. Un valor escrito **nunca** se mezcla con otro ni queda a medias.

| Afirmación | ¿Cierta? |
|---|---|
| "Escribir mientras se barre corrompe la VRAM" | ❌ **falso** |
| "Las escrituras pueden perderse o mezclarse" | ❌ falso (salvo durante init/SETUP, ver abajo) |
| "Se puede ver el cambio a mitad de frame" | ✅ **cierto** → *tearing* |

**Lo que sí ocurre es tearing (desgarro):** si cambias una celda a mitad de frame, la
parte de la pantalla que el barrido **ya dibujó** muestra el valor viejo y la que
**aún no** ha dibujado muestra el nuevo. En una misma imagen ves las dos versiones,
con un corte horizontal.

```
   ┌──────────────────────┐
   │  valor NUEVO         │  ← escrito antes de que el barrido pase
   ├──────────────────────┤  ← corte visible (tearing)
   │  valor VIEJO         │  ← ya dibujado
   └──────────────────────┘
```

**La única excepción real:** mientras `init_done='0'` (arranque y durante un `SETUP`
`$D816`), el hardware **ignora** las escrituras del CPU para no corromper la
secuencia de inicialización. Hay que esperar `VIDEO_READY` (bit 4 de `$D803`).

**Recomendación:** escribe en **VBLANK** (bit 7 de `$D803`) no porque el hardware se
rompa, sino para que el frame se dibuje **entero con el mismo estado**. En la
práctica:

| Qué escribes | ¿Hace falta VBLANK? |
|---|---|
| Tilemap / patrones que cambian de golpe (cambio de pantalla) | ✅ sí, o se ve el corte |
| Scroll, paletas, bandas (registros que se leen al inicio de frame) | ✅ sí |
| OAM (posición de sprites) | ✅ sí, por el mismo motivo |
| Rellenar la pantalla **antes** de mostrarla | ❌ da igual, nadie la ve aún |

> **El OAM no es "más seguro" que el tilemap.** También se lee al vuelo: las entradas
> se evalúan línea a línea mientras se llena el line buffer (fase 1 de cada línea de
> barrido). Escribir un sprite a mitad de frame desplaza el sprite en las líneas que
> faltan por dibujar y lo deja quieto en las ya dibujadas → el sprite sale **partido**.
> El motivo para escribir en VBLANK es el mismo en ambos casos: **coherencia visual**,
> no integridad de memoria.

---

## 2. Mapa de memoria

### 2.1 Registros de vídeo (escritura/lectura directa)

| Dir | Nombre | R/W | Descripción |
|-----|--------|-----|-------------|
| `$D800` | `VID_ADDR_LO` | W | Dirección de VRAM, byte bajo (8 bits) |
| `$D801` | `VID_ADDR_HI` | W | Área + dirección alta (ver §2.2) |
| `$D802` | `VID_DATA` | R/W | Dato; **escribirlo dispara la escritura**; leerlo da el dato de la dirección actual (§2.4b) |
| `$D803` | `STATUS` | R | VBLANK / OVERFLOW / SOLID_HIT / VIDEO_READY / SPR_HIT. Ver §11 |
| `$D804` | `SCROLL_X_LO` | W | Scroll X (banda media), byte bajo |
| `$D805` | `SCROLL_X_HI` | W | Scroll X, bits 2:0 |
| `$D806` | `SCROLL_Y_LO` | W | Scroll Y (banda media), byte bajo |
| `$D807` | `SCROLL_Y_HI` | W | Scroll Y, bits 2:0 |
| `$D808` | `MAP_STRIDE` | W | **Reservado.** El hardware usa stride 64 fijo; no escribir |
| `$D809` | `RASTER_LINE0` | W | Fin de banda superior. `$FF` = sin banda |
| `$D80A/$D80B` | `BAND2_X` lo/hi | W | Scroll X de la banda superior |
| `$D80C/$D80D` | `BAND2_Y` lo/hi | W | Scroll Y de la banda superior |
| `$D80E` | `RASTER_LINE1` | W | Fin de banda media. `$FF` = sin banda |
| `$D80F/$D810` | `BAND3_X` lo/hi | W | Scroll X de la banda inferior |
| `$D811/$D812` | `BAND3_Y` lo/hi | W | Scroll Y de la banda inferior |
| `$D813` | `PAL_PTR` | W | Puntero de paleta (0-63: 0-15 fondo 0-3, 16-31 sprite 0-3, 32-47 fondo 4-7, 48-63 sprite 4-7). Ver §4.4 |
| `$D814` | `PAL_LO` | W | Color de paleta, bits 7:0 (RGB444) |
| `$D815` | `PAL_HI` | W | Color de paleta, bits 11:8 → **escribe la entrada y auto-incrementa `PAL_PTR`** |
| `$D816` | `SETUP` | W | **Dispara el setup de hardware** (limpiar VRAM + re-expandir fuente). Ver §11.3 |
| `$D817` | `SETUP_ST` | R | Estado del setup: bit0 = BUSY, bit4 = VIDEO_READY. Ver §11.3 |
| `$D818` | `FONT_COLOR` | W | **Color del trazo de la fuente** (0-3). Ver §4.5 |
| `$D819` | `LS_CTRL` | W | **Tabla de scroll por línea**: bit 0 = tabla X activa, bit 1 = tabla Y activa. Ver §8.3 |
| `$D81A` | `LS_LINE` | W | Línea lógica (0-239) que se va a escribir; avanza sola |
| `$D81B` | `LS_LO` | W | Valor de la entrada, bits 7:0 |
| `$D81C` | `LS_HI` | W | Bits 2:0 = bits 10:8 del valor; bit 7 = tabla (0 X, 1 Y) → **escribe la entrada (o `LS_COUNT` entradas) y avanza `LS_LINE`** |
| `$D81D` | `OAM_COMMIT` | W | Cualquier valor: **copia la OAM sombra a la OAM** al empezar el próximo VBLANK. Ver §6.5 |
| `$D81E` | `IRQ_CTRL` | W | bit 0 = IRQ de VBLANK, bit 1 = IRQ de línea. Ver §11.4 |
| `$D81F` | `IRQ_LINE` | W | Línea lógica (0-239) de la IRQ de línea; de 240 a 255 no dispara. Ver §11.4 |
| `$D820` | `IRQ_STAT` | R/W | Pendientes: bit 0 = VBLANK, bit 1 = línea. Escribir 1 en un bit lo borra. Ver §11.4 |
| `$D821`-`$D824` | `SPR_COLL` | R | Sprites 0-31 que tocaron a otro en el frame anterior (bit *n* = sprite *n*). Ver §10.5 |
| `$D825` | `FADE` | W | Fundido: bits 3:0 = nivel (0 normal, 15 negro o blanco), bit 4 = a blanco. Ver §4.6 |
| `$D826`-`$D827` | `SPR_COLL2` | R | Lo mismo para los sprites 32-39 y 40-47. Ver §6.6 y §10.5 |
| `$D828` | `LS_COUNT` | W | Líneas que escribe cada `LS_HI` (1 tras el reset; 0 = 256). Ver §8.3 |
| `$D82E` | `VID_STEP` | W | Paso del auto-incremento de `$D82F` (1 tras el reset). Ver §2.4b |
| `$D82F` | `VID_DATA_INC` | R/W | Como `$D802` y después avanza la dirección. Ver §2.4b |
| `$D900`-`$D9EF` | `OAM_SHADOW` | R/W | **OAM sombra**: 240 bytes de lectura y escritura, mismo formato que la OAM (§6.1). Ver §6.5 |

### 2.2 Encoding de `$D801` (área + dirección alta)

`$D801` = `area(7:6)` + `pat_hi(5)` + `bit3` + `dir_alta(2:0)`

| bits 7:6 | bit 5 | bit 3 | Destino | Dirección |
|----------|-------|-------|---------|-----------|
| `00` | – | – | **tilemap** | `0..2047` |
| `01` | – | – | **atributos** (del fondo) | `0..2047` |
| `10` | 0/1 | – | **patrón de fondo** (plano 0/1) | `tile*8+fila` |
| `11` | – | 0 | **OAM** (byte de sprite) | `0..159` |
| `11` | 0/1 | 1 | **patrón de sprite** (plano 0/1) | `patron*8+fila` |

**Patrón de fondo/sprite:** cada tile/patrón tiene **2 planos** (`pat_hi=0` → plano 0,
`pat_hi=1` → plano 1). Se escriben por separado.

Cada **fila** del patrón son **2 bytes**: el plano 0 y el plano 1. El color de cada
píxel es `(bit_plano1 << 1) | bit_plano0`.

> **Cómo se almacena en memoria de vídeo:** cada fila es una **palabra de 16 bits**,
> con el **plano 0 en el byte bajo** y el **plano 1 en el byte alto**:
> `palabra = (plano1 << 8) | plano0`. El hardware **retiene el byte del plano 0**
> cuando escribes el plano 0 y, **al escribir el plano 1, guarda la palabra completa**
> de esa fila. (En la terminología de los registros: `$D801` bit 5 = 0 → plano 0,
> bit 5 = 1 → plano 1.)

- Puedes escribir **plano 0 y plano 1 en cualquier orden**. El color visible no
  cambia hasta que se escribe el **plano 1** de esa fila; mientras tanto se usa el
  plano 0 anterior.
- **No difieras** plano 0 y plano 1 de la misma fila entre frames distintos: si
  cargas un tileset "todo el plano 0 y luego todo el plano 1", durante esa carga se
  verán colores intermedios. Para evitar parpadeo, escribe ambos planos de la fila
  seguidos (o hazlo entero dentro del mismo VBLANK).

### 2.3 Reparto de la dirección alta (bits 2:0 de `$D801`)

Sea `D` la dirección dentro del área (para el tilemap `D = fila*64+col`; para un
patrón `D = tile*8+fila`). Entonces:

```
$D800 = D & $FF
$D801 = area | ((D >> 8) & $07)      ; bits 2:0 = bits 10:8 de D
```

Ejemplo (tilemap, celda 1300 = `$0514`): `$D800 = $14`, `$D801 = $05` (área `00`).
Para un patrón de fondo (`area=10`, `tile=200`, `fila=3`): `D = 200*8+3 = 1603 = $0643`
→ `$D800 = $43`, `$D801 = $86` (área `10` | `$06`).

> Para patrones de fondo, `tile=0..255` y `fila=0..7` dan `D=0..2047` (11 bits);
> no hay desbordamiento y `dir_alta` usa sus 3 bits cuando `tile >= 32`.
>
> **Banco de tiles (bit 4 de `$D801`, solo en el área de patrones de fondo):** hay
> 512 tiles en dos bancos de 256. El bit 4 elige el banco al escribir: `$80`/`$A0` =
> banco 0 (tiles 0-255), `$90`/`$B0` = banco 1 (tiles 256-511). `D` sigue siendo
> `tile*8+fila` con el tile **dentro** de su banco (0-255). Ejemplo: tile 300 =
> banco 1, tile 44, fila 0 → `D = 352 = $160` → `$D800 = $60`, `$D801 = $91` (plano 0).
> En las demás áreas el bit 4 se ignora.

### 2.4 Mapa de memoria completo de la VRAM

La memoria de vídeo se organiza en **áreas independientes**, seleccionadas por los
bits del `$D801`. Cada una tiene su propio espacio de direcciones (empieza en 0):

| Área | `$D801` (bits 7:5 / bit3) | Tamaño | Unidad | Dirección | Uso |
|------|---------------------------|--------|--------|-----------|-----|
| **Tilemap** | `$00` | 2048 | bytes | `fila*64 + col` | índice de patrón por celda (mundo 64×32) |
| **Atributos** | `$40` | 2048 | bytes | `fila*64 + col` | paleta (bits 2:0), BANK1 (bit 3), SÓLIDO (bit 4), FLIP_X (bit 5), FLIP_Y (bit 6), PRIO de celda (bit 7) |
| **Patrones de fondo, banco 0** | `$80`/`$A0` (plano 0/1) | 2048 | **palabras** | `tile*8 + fila` | tiles 0-255, 8×8, 2bpp |
| **Patrones de fondo, banco 1** | `$90`/`$B0` (plano 0/1) | 2048 | **palabras** | `(tile-256)*8 + fila` | tiles 256-511, 8×8, 2bpp |
| **OAM** | `$C0` (bit3=0) | 240 | bytes | `sprite*5 + campo` | 48 sprites × 5 campos (§6.6) |
| **Patrones de sprite** | `$C8`/`$E8` (plano 0/1) | 2048 | **palabras** | `patron*8 + fila` | 256 patrones de 8×8, 2bpp (§6.0) |

**Aclaraciones:**

- Cada área **empieza en dirección 0**; el `$D801` lo que hace es *seleccionar el área*
  y aportar los bits altos de la dirección.
- **Tilemap y atributos:** aunque el mundo es 64×32 = 2048 celdas, la pantalla visible
  usa 40 columnas × 30 filas. Los bits 11 de dirección cubren las 2048 celdas.
- **Patrones de fondo:** 2 bancos de 2048 palabras de 16 bits ÷ 8 filas = **512 patrones**
  (0..511). Una celda usa el banco 1 si su atributo tiene `BANK1` (bit 3): el índice
  del tilemap da los 8 bits bajos del tile y `BANK1` el noveno. La fuente está en el
  banco 0 (`$20`-`$7F`); el banco 1 entero es para gráficos y el setup no lo toca.
- **Patrones de sprite:** 2048 palabras ÷ 8 filas = **256 patrones** (0..255). Ver §6.0.
- El banco de **fuente** (los glifos del modo texto) es una **memoria aparte**, no
  direccionable por este puerto desde el CPU; se copia a los patrones de fondo en el
  arranque (ver §9).
- El OAM **no tiene “dirección de patrón”**: es una memoria propia, fuera de la VRAM;
  su dirección es simplemente el índice de byte (0..239).

### 2.4b Leer la VRAM y auto-incremento (`$D802`, `$D82E`, `$D82F`, manual 3.7)

El puerto de la VRAM también **se lee** y tiene un segundo registro de datos que
**avanza solo**. `$D800`-`$D802` siguen funcionando exactamente igual que antes al
escribir.

| Registro | | Qué hace |
|---|---|---|
| `$D802` `VID_DATA` | R | **Lee** el dato de la dirección actual. En los patrones, el plano que indica `pat_hi` (bit 5 de `$D801`). La dirección no cambia |
| `$D82E` `VID_STEP` | W | Paso del auto-incremento, 0-255. Vale **1** tras el reset; **64** = una celda hacia abajo en el mapa |
| `$D82F` `VID_DATA_INC` | R/W | Lee o escribe como `$D802` y **después suma `VID_STEP` a la dirección** (11 bits, de 2047 vuelve a 0; el área no cambia) |

- **Lectura por adelantado:** al fijar la dirección (`$D800`/`$D801`), después de cada
  escritura y después de cada acceso a `$D82F`, el core trae el dato siguiente. Cuando
  el CPU lee, ya está: un `LDA $D802` justo después de `STA $D801` funciona, y lo que
  se acaba de escribir se lee bien.
- **Patrones con `$D82F`:** en las áreas de patrones de fondo y de sprite, `$D82F`
  alterna **plano 0 y plano 1** (sin mirar `pat_hi`) y avanza después del plano 1. Una
  fila se escribe (o se lee) con dos accesos seguidos: plano 0, plano 1. Escribir
  `$D800` o `$D801` vuelve al plano 0.
- **Solo instrucciones absolutas con `$D82F`** (`LDA`/`LDX`/`LDY`/`STA`/`STX`/`STY
  $D82F`). Las indexadas (`STA $D82F,X`) y las de lectura-modificación-escritura
  (`INC $D82F`) hacen lecturas fantasma que también avanzarían la dirección.
- **La OAM no se lee por el puerto** (devuelve 0): se lee la OAM sombra (§6.5).
- Durante el setup (`BUSY`) las lecturas no valen, igual que las escrituras se ignoran.
- Con el core anterior, `$D802` leído y `$D82E`/`$D82F` no responden (bus libre).

```asm
; Columna nueva de 30 celdas para el scroll horizontal (col en X, datos en COLD)
    LDA #64
    STA $D82E           ; paso 64: una fila del mapa por acceso
    STX $D800           ; fila 0, columna X
    LDA #$00
    STA $D801           ; area tilemap
    LDY #0
@c: LDA COLD,Y
    STA $D82F           ; escribe y baja una fila
    INY
    CPY #30
    BNE @c
    LDA #1
    STA $D82E           ; paso 1 otra vez

; Leer la celda (col 5, fila 3): que tile hay ahi
    LDA #3*64+5
    STA $D800
    LDA #$00
    STA $D801
    LDA $D802           ; tile de la celda
```

En C: `vc_read`, `vc_write_n`, `vc_read_n` y `vc_vram_step` (librería y ROM API del
monitor v3.10.0).

### 2.5 Registros de sistema: flag de usuario (`$C004`)

Aparte del área de vídeo, el CPU dispone de un registro de propósito general en
`$C004`:

| Dir | Bits | R/W | Descripción |
|-----|------|-----|-------------|
| `$C004` | 0 | R/W | `USER_FLAG`: 1 bit libre para el programa/SO |
| `$C004` | 7-1 | R | Siempre leen 0 |

**Característica principal:** **no se resetea con S1** ni con un reset por software,
porque su lógica no está unida al reset del sistema. Solo vuelve a 0 al recargar el
bitstream o al apagar la placa.

```asm
    LDA #$01
    STA $C004      ; activa el flag

    LDA $C004      ; leer: bit 0 = estado
    AND #$01
    BEQ flag_off
```

> Al escribir solo se guarda el **bit 0**; el resto de bits se ignoran.
> Para el mapa de memoria completo del sistema (RAM, ROM, GPIO, I2C, UART, timer,
> SPI, SID), consulta `03-FORMATOS-Y-MEMORIA.md` §5.

### 2.6 Pulsadores de uso general (`$C005`)

Dos pulsadores conectados a los pines **85** y **86** de la FPGA se leen en `$C005`:

| Dir | Bit | Pin | Nombre | Sin pulsar | Pulsado |
|-----|-----|-----|--------|-----------:|--------:|
| `$C005` | 0 | 86 | `BTN_A` | 1 | **0** |
| `$C005` | 1 | 85 | `BTN_B` | 1 | **0** |
| `$C005` | 7-2 | — | reservado | 0 | 0 |

**Características:**

| Aspecto | Valor |
|---|---|
| Sentido | **activos en bajo** (0 = pulsado) |
| Conexión | pulsador a **GND**, pull-up **interno** (no hacen falta resistencias) |
| Nivel | pines de **1,8 V** |
| Antirrebote | ❌ **NO hay en hardware**: el software debe filtrar |
| Latencia | 1 ciclo de `clk_sys` (6,75 MHz) |

**Leer un pulsador:**

```asm
    LDA $C005
    AND #$01        ; bit 0 = BTN_A  (usa #$02 para BTN_B)
    BEQ btn_a_pulsado
```

**Filtrar los rebotes por software.** Un pulsador mecnico produce varios flancos en
unos pocos milisegundos. Patrón típico:

```asm
; espera una pulsacion limpia de BTN_A y retorna
wait_btn_a:
    LDA $C005
    AND #$01
    BNE wait_btn_a      ; esperar el flanco de bajada
    JSR delay_20ms      ; confirmar que sigue pulsado
    LDA $C005
    AND #$01
    BNE wait_btn_a      ; rebote: volver a empezar
    RTS
```

> ⚠️ **No esperes en bucle dentro de un juego**: bloquea el CPU. En un bucle de
> juego, muestrea `$C005` una vez por frame y compara con el valor del frame
> anterior para detectar el flanco.

> El `reset` del sistema está en el pin **4** (`reset_in`), no en estos pulsadores.

### 2.7 Multiplicador y divisor por hardware (`$C050`-`$C05F`)

Unidad aritmética de 16 bits. Multiplica 16 × 16 → 32 bits y divide 16 / 16 con
cociente y resto, con o sin signo.

| Dir | Nombre | R/W | Descripción |
|-----|--------|-----|-------------|
| `$C050/$C051` | `MU_A` lo/hi | R/W | Operando A (multiplicando o dividendo) |
| `$C052/$C053` | `MU_B` lo/hi | R/W | Operando B (multiplicador o divisor) |
| `$C054`-`$C057` | `MU_P` | R | Producto A × B, 32 bits (`$C054` = byte bajo) |
| `$C058/$C059` | `MU_Q` lo/hi | R | Cociente A / B |
| `$C05A/$C05B` | `MU_R` lo/hi | R | Resto A % B |
| `$C05C` | `MU_CTRL` | R/W | bit 0 = `SIGNED` (A y B en complemento a 2). Lectura: bit 6 = `DIV0` (B = 0), bit 7 = `BUSY` |
| `$C05D`-`$C05F` | — | R | Leen 0 |

- **Sin esperas.** El producto está listo en cuanto se escribe el último operando. La
  división tarda 2,5 ciclos de CPU después de la última escritura, así que la siguiente
  instrucción `LDA abs` ya la lee terminada: no hace falta mirar `BUSY`.
- **Con signo** (`SIGNED = 1`) los resultados son los de C: el cociente se trunca hacia 0
  y el resto lleva el signo de A (`-7 / 2 = -3`, resto `-1`). Los 16 bits bajos del
  producto son iguales con o sin signo.
- **Dividir por 0** da cociente `$FFFF` y resto = A, y pone `DIV0`.
- Cualquier escritura en A, B o `MU_CTRL` recalcula todo. Los operandos se conservan:
  para multiplicar varios números por el mismo B basta con escribir A.
- Una **rutina de IRQ** que use la unidad debe guardar A, B y `MU_CTRL` y restaurarlos
  al salir, o el programa interrumpido leerá un resultado ajeno.

```asm
; P = 300 * 250 (sin signo)
    LDA #0    : STA $C05C       ; SIGNED = 0
    LDA #<300 : STA $C050
    LDA #>300 : STA $C051
    LDA #<250 : STA $C052
    LDA #>250 : STA $C053
    LDA $C054 : STA prod        ; 75000 = $000124F8
    LDA $C055 : STA prod+1
    LDA $C056 : STA prod+2
    LDA $C057 : STA prod+3
    LDA $C058                   ; y, de paso, 300/250 = 1 (resto 50 en $C05A)
```

En C (cc65), la librería `videocore-6502-cc65` trae `mathhw.h`: `hw_mul16`, `hw_muls16`,
`hw_div16`, `hw_divs16`, `hw_mod16` y `hw_mods16`.

### 2.8 Bancos de PSRAM: 4 MB (`$C060`-`$C06F` y `$E000`-`$EFFF`)

La RAM del CPU de `$0800` a `$7FFF` vive en un chip de PSRAM de **4 MB**. El resto del
chip se alcanza de dos formas, que se pueden usar a la vez:

- **Ventana:** `$E000-$EFFF` (4 KB) muestra el banco de 4 KB que diga `BK_WIN`
  (0-1023). Está **siempre activa** y se lee y escribe como RAM normal, sin esperas.
  Esa zona estaba vacía, así que no le quita memoria a ningún programa.
- **Puerto:** un puntero de 22 bits (`PS_PTR`) y un registro de datos (`PS_DATA`).
  Cada lectura o escritura de `PS_DATA` accede al byte del puntero y le suma 1. Sirve
  para recorrer bloques grandes sin cambiar de banco.

| Dir | Nombre | R/W | Descripción |
|-----|--------|-----|-------------|
| `$C060` | `BK_WIN_LO` | R/W | Banco de la ventana, bits 7:0 |
| `$C061` | `BK_WIN_HI` | R/W | Bits 1:0 = bits 9:8 del banco |
| `$C062` | — | R | Lee 0 |
| `$C063`-`$C065` | `PS_PTR` | R/W | Puntero del puerto, 22 bits (`$C065` usa los bits 5:0) |
| `$C066` | `PS_DATA` | R/W | Byte en `PS_PTR`; después `PS_PTR += 1` (vuelve a 0 tras `$3FFFFF`) |
| `$C067` | `PS_PEEK` | R/W | Byte en `PS_PTR`, sin mover el puntero |
| `$C068`-`$C06F` | — | R | Leen 0 |

**Direcciones físicas.** Byte físico = banco × 4096 + (dirección AND `$0FFF`).
- Los **bancos 0-7** (`$000000-$007FFF`) **son la RAM normal** del CPU: el byte físico
  `$001234` es el mismo que la dirección `$1234`. Los datos van del **banco 8**
  (`$008000`) en adelante: quedan 4.064 KB libres.
- Los físicos `$000000-$0007FF` no los ve el CPU en `$0000-$07FF` (ahí está la RAM
  interna con la página cero y la pila); solo por la ventana o el puerto.
- Al **encender** la placa solo los 32 KB de abajo están a cero; el resto tiene basura.
  El **reset** (S1) pone la ventana en el banco 8 y el puntero a 0, pero no borra nada.

**Velocidad.** Cada acceso es un ciclo de CPU, como la RAM normal. Copiar con el puerto
cuesta unos 16-20 ciclos por byte (`LDA PS_DATA` / `STA (ptr),Y` / `INY` / `BNE`):
unos 200 KB por segundo.

**Cuidado con el puerto:**
- Usar `LDA`/`STA` **absolutos**. Las instrucciones que leen dos veces o hacen una
  lectura fantasma (`INC PS_DATA`, `STA PS_DATA,X`, `LDA PS_DATA,X` al cruzar página)
  también cuentan como acceso y mueven el puntero de más.
- Una **rutina de IRQ** que use el puerto o la ventana debe guardar `PS_PTR` o `BK_WIN`
  y restaurarlo al salir.

```asm
; Copiar 256 bytes de la PSRAM ($123400) a buf, por el puerto
    LDA #$00 : STA $C063
    LDA #$34 : STA $C064
    LDA #$12 : STA $C065
    LDY #0
@b: LDA $C066                   ; byte y puntero + 1
    STA buf,Y
    INY
    BNE @b

; Lo mismo por la ventana: $123400 = banco $123, desplazamiento $400
    LDA #$23 : STA $C060
    LDA #$01 : STA $C061
    LDA $E400                   ; primer byte
```

En C (cc65), la librería trae `psram.h`: `ps_seek`, `ps_read`, `ps_write`, `ps_fill`,
`ps_to_vram` (de la PSRAM al mapa o los atributos) y `ps_window`.

**Cargar de la SD a la PSRAM:** el monitor v3.7.0 trae el comando `PLOAD archivo dir` y la
ROM API `ps_load` (`$BFA0`, `rom_ps_load` en `romapi.h`), que copian archivos de cualquier
tamaño (o un trozo desde cualquier posición) directamente a la PSRAM, a unos 23 KB/s. Un
juego puede guardar todos sus niveles en un solo archivo y cargar cada uno al entrar.

**Ejecutar código desde la PSRAM (overlays).** La CPU también ejecuta código desde la
ventana, así que un programa puede tener partes que no ocupan su RAM: una escena, un
nivel, un menú. En el linker se declara una zona en `$E000` que sale en un archivo
aparte, y se ponen ahí los segmentos de esa parte:

```
MEMORY {
    ...
    OVL: start = $E000, size = $1000, type = rw, file = "%O.ovl", fill = yes;
}
SEGMENTS {
    ...
    OVLCODE: load = OVL, type = ro;   OVLRODATA: load = OVL, type = ro;
    OVLDATA: load = OVL, type = rw;   OVLBSS:    load = OVL, type = bss;
}
```

En C, el archivo de esa parte empieza con `#pragma code-name (push, "OVLCODE")` (y lo
mismo con `rodata-name`, `data-name` y `bss-name`). El programa copia el `.ovl` de la
SD a la PSRAM con `rom_ps_load`, pone la ventana en ese banco y llama a sus funciones
como a cualquier otra: el linker ya conoce sus direcciones. Varias zonas en `$E000`,
cada una con su archivo, dan varios overlays; se elige cuál con el banco.

- Mientras se ejecuta código de la ventana, **no se puede cambiar de banco**: para leer
  otros datos de la PSRAM, usar el puerto.
- El `.ovl` es de **una compilación concreta**: conviene guardar al principio las
  direcciones de sus funciones y compararlas antes de llamarlas.
- El código del overlay sí puede llamar al programa y a la librería, que están en la
  RAM normal; esas funciones ocupan RAM aunque solo las use el overlay.
- Ejemplo completo: la escena 6 de AURORA (`examples/aurora`: `aurora.cfg`,
  `fx_twist.c`, `twist.s` y `ovl_load` en `main.c`).

---

## 3. Resolución, coordenadas y unidades

- **Píxel lógico** = 2×2 píxeles físicos. Trabajas siempre en **320×240**.
- **Tile/celda** = 8×8 píxeles lógicos.
- **Pantalla visible:** 40 tiles de ancho × 30 de alto.
- **Mapa de fondo:** 64 tiles de ancho × 32 de alto.

```
  Eje X: 0..319 (píxeles)   |  0..39 (tiles visibles)  |  0..63 (mapa)
  Eje Y: 0..239 (píxeles)   |  0..29 (tiles generados) |  0..31 (mapa)
```

> **Filas realmente utilizables:** aunque el hardware genera 30 filas (0..29),
> las filas **0 y 29** pueden quedar fuera de pantalla por overscan del monitor.
> Usa como contenido las filas **1..28**. Ver el aviso de overscan más abajo.

> **Sprites:** X es de **9 bits** (0-511) para cubrir los 320 px de ancho; Y es de
> 8 bits (0-255, sobra para 240). El bit 8 de X va en FLAGS(2). Ver §6.2.

**Dirección de celda en el tilemap:** `celda = (y_tile * 64) + x_tile`

> ⚠️ **Margen:** el margen son **80 px físicos en total (40 px físicos por lado = 20 px
> lógicos por lado)**, que se pintan con `BG_COLOR` y no muestran tiles. La pantalla
> útil de tiles es **40×30 = 320×240 píxeles lógicos**, exactamente las 40 columnas
> visibles; el margen está **fuera** de esos 320 px lógicos.

> ⚠️ **Desfase de la fila 0:** la **fila 0 del mapa** tiende a verse parcialmente
> corrida. Es una peculiaridad del hardware que el programador no controla. Por eso
> se reserva la **fila 0 como margen** y el contenido empieza en la **fila 1**. Esto
> afecta **solo al fondo** (no a los sprites).

> ⚠️ **Recorte del monitor (overscan):** las filas **0 y 29** (los 8 píxeles lógicos
> superiores e inferiores, es decir los **bordes absolutos** de la imagen) pueden
> **quedar fuera** de la pantalla según el monitor/TV, que suele recortar el overscan.
> El hardware dibuja las 30 filas pegadas al límite de la zona visible, así que no deja
> colchón vertical (a diferencia del eje X, que sí tiene margen).
>
> **Recomendación:** no coloques información crítica en las filas **0 y 29**; úsalas
> como margen y pon tu contenido entre las filas **1 y 28**. Ver §13.

---

## 4. Colores y paletas

Cada píxel es **2 bpp** → índice de color **0-3** dentro de la paleta de su celda/sprite.

### 4.1 Paletas de FONDO (8 paletas × 4 colores)

> Los colores de esta tabla son los **valores por defecto** al arrancar. El CPU
> puede reescribirlos (ver §4.4).

El **atributo de la celda usa los bits 2:0** para seleccionar una de las 8 paletas
(el bit 3 está reservado). Dentro del banco de fondo, el índice (0-31) se forma con
la **paleta en los bits altos** y el **color en los bajos**:

```
índice = (paleta << 2) | color          ; paleta 0-7, color 0-3
```

Las **paletas 4-7 arrancan como copia de las 0-3** (misma tabla de abajo). Así, un
programa antiguo que tuviera basura en el bit 2 del atributo se ve igual mientras no
las redefina. La paleta 7, color 3 es una entrada **normal**: solo la entrada 15
(paleta 3, color 3) es `BG_COLOR`.

| Paleta | color0 | color1 | color2 | color3 | Uso |
|--------|--------|--------|--------|--------|-----|
| 0 | (transparente) | azul (`$00A`) | cian (`$0CF`) | blanco | texto / cielo |
| 1 | (transparente) | marrón (`$A62`) | gris (`$AAA`) | blanco | terreno |
| 2 | (transparente) | verde (`$0A0`) | verde oscuro (`$060`) | verde | vegetación |
| 3 | (transparente) | gris (`$888`) | marrón (`$840`) | **BG_COLOR** | entrada 15 = fondo |

> **El color 0 del fondo es SIEMPRE transparente**: donde el patrón tiene color 0 no
> se pinta fondo y se ve `BG_COLOR` (o un sprite que esté detrás). Por eso la columna
> "color0" es transparente, no negro. El **color 3** es el que usa la fuente de texto.
>
> ⚠️ **La entrada 15 (paleta 3, color 3) coincide con `BG_COLOR`** (§4.3). Si un tile
> usa este color, se pinta con el **color del fondo** (y cambia con él). No es un
> color independiente para tiles: úsalo si quieres que un tile tenga "fondo del color
> de BG" (sólido, a diferencia del color 0 que es transparente).

### 4.2 Paletas de SPRITE (8 paletas × 4 colores, banco aparte)

> Los colores de esta tabla son los **valores por defecto** al arrancar. El CPU
> puede reescribirlos (§4.4).

Colores **RGB exactos** (24 bits, formato `#RRGGBB`). El valor es un nibble por canal
(0-F) expandido a 8 bits, igual que en el fondo:

| Paleta | color0 | color1 | color2 | color3 |
|--------|--------|--------|--------|--------|
| 0 | **transparente** | naranja/piel `#FF8800` | marrón `#884400` | negro `#000000` |
| 1 | **transparente** | azul `#0000FF` | cian `#00FFFF` | blanco `#FFFFFF` |
| 2 | **transparente** | magenta `#FF00FF` | rojo `#FF0000` | blanco `#FFFFFF` |
| 3 | **transparente** | verde `#00FF00` | naranja `#FF8800` | blanco `#FFFFFF` |

> **Nota sobre el valor crudo:** el hardware guarda 12 bits (nibble por canal) y los
expande a 24 bits duplicando el nibble. Según eso, el valor `$F80` de la paleta 0
es `#FF8800` (R=F, G=8, B=0 → `FF 88 00`), no un naranja genérico.

Las paletas 4-7 arrancan como **copia de las 0-3**.

Se selecciona con los **bits 1:0 y el bit 3** de FLAGS del sprite (8 paletas; el bit 2
es el bit 8 de X, por eso la paleta no es contigua):

```
paleta = (FLAGS.bit3 << 2) | FLAGS(1:0)     ; 0-7
FLAGS  = (paleta & 3) | ((paleta & 4) << 1)  ; p. ej. paleta 6 -> $0A
```

El índice se forma igual que en el fondo:
`índice = (paleta << 2) | color`. Recuerda que el **color 0 del sprite también es
transparente** (nunca se ve la columna "transparente"): donde el patrón del sprite
tiene color 0, se ve lo que haya detrás (fondo o `BG_COLOR`).

### 4.3 Color de fondo global (`BG_COLOR`)

Es lo que se ve en el **margen** (barras) y en el **fondo vacío** (donde el tile de
fondo tiene color 0 y no hay sprite).

**BG_COLOR = la entrada 15 de la paleta de FONDO** (`pal_bg(15)`). No tiene registro
propio: se cambia escribiendo esa entrada con el puerto de paleta:

```asm
    LDA #15  : STA $D813     ; entrada 15 = BG_COLOR
    LDA #$8C : STA $D814     ; bits 7:0
    LDA #$04 : STA $D815     ; bits 11:8  -> aplica BG = $48C (azul cielo)
```

- Valor por defecto: `$48C` = azul cielo (`#4488CC`).
- Formato **RGB444**, igual que el resto de colores.
- **La entrada 15 se comparte con el color 3 de la paleta 3 del fondo.** Un tile que
  use "paleta 3, color 3" se pintará con el **mismo color que BG_COLOR** (y cambiará
  junto con él). Es decir: **sí puedes usarla en tiles**, pero su color es **el del
  fondo**, no uno independiente.

  > **Truco útil:** como el color 15 siempre coincide con el fondo, un tile puede
  > usarlo como "fondo opaco del color de BG": a diferencia del **color 0** (que es
  > transparente y deja ver sprites detrás), el **color 15** pinta el color del fondo
  > de forma **sólida** (tapa lo de abajo).
- Es **global**: un solo color para toda la pantalla. Para "fondos por zona", coloca
  **tiles** en las celdas deseadas (las letras transparentes dejarán ver ese tile).

### 4.4 Paleta ESCRIBIBLE por el CPU (`$D813-$D815`)

Las tablas de §4.1 y §4.2 son los valores **por defecto** (al arrancar). El CPU puede
**reescribir cualquier entrada de paleta** en cualquier momento mediante un puerto
indirecto con **auto-incremento**. Esto permite crear tu propia paleta, hacer fundidos,
parpadeos, paletas por nivel, etc.

**Registros:**

| Dir | Nombre | R/W | Función |
|-----|--------|-----|---------|
| `$D813` | `PAL_PTR` | W | Puntero de entrada (6 bits, 0-63): ver el mapa de abajo |
| `$D814` | `PAL_LO` | W | `color[7:0]` |
| `$D815` | `PAL_HI` | W | `color[11:8]` (bits 3:0) → **escribe la entrada y `PAL_PTR++`** |

- Hay **64 entradas de 12 bits (RGB444)**: 32 de fondo + 32 de sprite.
- Mapa de `PAL_PTR` (las entradas 0-31 son las mismas que en el core de 4+4 paletas):

  | Entradas | Banco | Paletas |
  |---|---|---|
  | 0-15 | fondo | 0-3 (`paleta*4 + color`) |
  | 16-31 | sprite | 0-3 (`16 + paleta*4 + color`) |
  | 32-47 | fondo | 4-7 (`32 + (paleta-4)*4 + color`) |
  | 48-63 | sprite | 4-7 (`48 + (paleta-4)*4 + color`) |

  Es decir: bit 4 = banco (0 fondo, 1 sprite) y bit 5 = paletas altas.
- **`PAL_PTR` avanza solo** al escribir `$D815`, así que para cargar una paleta
  completa pones el puntero **una vez** y encadenas escrituras. Ojo: tras la
  entrada 15 viene la 16 (sprite), no la 32.
- **El auto-incremento satura en 63**: tras escribir la entrada 63 el puntero se
  queda ahí y no vuelve a 0. Para volver a empezar hay que recargar `$D813`.
- **Compatibilidad:** hasta la Fase 20 el puntero era de 5 bits y saturaba en 31.
  Un programa antiguo solo nota la diferencia si escribía más de 32 colores
  seguidos sin recargar `$D813`, o si escribía `$D813` con el bit 5 a 1.
- Formato del color: **RGB444**, un nibble por canal. Ej.: `$F80` = rojo F, verde 8,
  azul 0 = naranja `#FF8800`.

**Ejemplo: definir los 4 colores de la paleta de fondo 0**

```asm
; entrada 0 del fondo (paleta 0, color 0)
    LDA #0   : STA $D813      ; puntero = entrada 0
    LDA #$00 : STA $D814      ; color[7:0]
    LDA #$00 : STA $D815      ; color[11:8] -> escribe, ptr=1
; entrada 1 (paleta 0, color 1)
    LDA #$0A : STA $D814
    LDA #$00 : STA $D815      ; color=00A (azul), ptr=2
; entrada 2 (paleta 0, color 2)
    LDA #$CF : STA $D814
    LDA #$00 : STA $D815      ; color=0CF (cian), ptr=3
; entrada 3 (paleta 0, color 3)
    LDA #$FF : STA $D814
    LDA #$0F : STA $D815      ; color=FFF (blanco), ptr=4
```

**Ejemplo: un color de SPRITE (paleta 1, color 2 = entrada 22)**

```asm
    LDA #22  : STA $D813      ; entrada 22 (sprite)
    LDA #$F0 : STA $D814
    LDA #$0F : STA $D815      ; color=FF0 (amarillo)
```

> **Al arrancar**, las paletas valen lo de §4.1/§4.2 (hardware). Si no escribes nada,
> todo funciona como siempre.

> ⚠️ **Escribe la paleta en VBLANK** si cambias muchos colores: aunque el motor aplica
> el color al vuelo, hacerlo a mitad de frame puede mostrar una franja con el color
> viejo y otra con el nuevo.

#### ⚠️ Qué afecta reescribir una entrada de paleta

Una entrada de paleta **no pertenece a una sola cosa**: es el color que usan **todas
las celdas y sprites** que la referencien. Al cambiar una entrada cambia todo lo que
caiga sobre ella, de golpe y sin aviso.

**Paleta de FONDO** (entradas 0-15 = `paleta*4 + color`):

| Entrada | La usan |
|---|---|
| color 0 (0, 4, 8, 12) | **nada**: el color 0 del fondo es siempre transparente; escribir ahí no tiene efecto visible |
| color 1, 2, 3 | **tiles gráficos** del juego (muros, fruta, suelo…) **y** el **texto**, si su celda usa esa paleta |

- El **texto** usa siempre una sola entrada: la que diga `$D818` (3 por defecto).
  Con `$D818 = 3`, el color del texto de cada celda es la entrada `paleta*4 + 3`.
- Los **tiles gráficos** pueden usar cualquiera de los 4 colores de su paleta, según
  sus dos planos de bits.

**Paleta de SPRITE** (entradas 16-31):

| Entrada | La usan |
|---|---|
| color 0 (16, 20, 24, 28) | **nada**: el color 0 del sprite es transparente |
| color 1, 2, 3 | **solo los sprites**, cada uno con la paleta de su byte FLAGS |

**Ejemplo de efecto colateral:** si tu juego dibuja un muro con "paleta 1, color 1"
(entrada 5 = `$A62` marrón) y cambias la entrada 5 a verde para tener texto verde,
**el muro también se vuelve verde**.

**Cómo evitar sorpresas:**

1. Reserva **una paleta entera para el texto** y no la uses para gráficos. Con 4
   paletas de fondo, dedica por ejemplo la 2 al texto y las 0, 1 y 3 a gráficos.
2. Cambia la paleta **al cargar la pantalla**, no a mitad de partida.
3. Si cambias una entrada que usan gráficos, **redibuja** o acepta el cambio de color.

> ⚠️ **`BG_COLOR` es la entrada 15** (paleta 3, color 3). Si cambias esa entrada
> cambia **el fondo de toda la pantalla** (el margen y las zonas transparentes), no
> solo el texto que use "paleta 3, color 3".

### 4.5 Color del texto (`$D818`)

La fuente se expande a los patrones con **una sola entrada de paleta** para todo el
trazo. `FONT_COLOR` elige cuál:

| Dir | Nombre | R/W | Función |
|-----|--------|-----|---------|
| `$D818` | `FONT_COLOR` | W | Entrada de paleta del trazo: **0-3** (bits 1:0) |

| Valor | Trazo |
|-------|-------|
| 0 | color 0 → **transparente** (el texto no se ve) |
| 1 | color 1 de la paleta de la celda |
| 2 | color 2 de la paleta de la celda |
| **3** | color 3 de la paleta de la celda (**valor al arrancar**) |

- **Es global**: un valor para **toda** la fuente a la vez.
- **No repinta solo.** Escribir `$D818` no cambia nada en pantalla: los patrones ya
  están en la BSRAM. Hay que **re-expandir la fuente** con `SETUP` (`$D816`).
- ⚠️ **`SETUP` limpia el tilemap**: hay que redibujar la pantalla después.

**Ejemplo: texto en el color 2**

```asm
    LDA #2   : STA $D818      ; color de trazo = 2
    LDA #0   : STA $D816      ; SETUP: re-expande la fuente (limpia la VRAM)
wait:
    LDA $D817
    AND #$10                  ; VIDEO_READY
    BEQ wait
    ; ...redibujar el tilemap...
```

**Colores de texto por celda, sin `$D818`.** Como cada celda elige su propia
**paleta** (bits 1:0 del atributo), con `FONT_COLOR = 3` ya tienes 4 colores de
texto simultáneos, uno por paleta:

| Paleta de la celda | Color de texto (entrada 3 por defecto) |
|---|---|
| 0 | blanco `FFF` |
| 1 | blanco `FFF` |
| 2 | verde `0F0` |
| 3 | azul `48C` (**igual que `BG_COLOR`**) |

Combinando ambos: **paleta por celda** (inmediato) + **color de trazo global**
(cambia con SETUP). Ver `src/asm/demo_fontcolor.asm`.

### 4.6 Fundido a negro o a blanco (`$D825`)

Oscurece o aclara **toda la imagen** (fondo, texto, sprites, márgenes y `BG_COLOR`) sin
tocar las paletas. Sirve para transiciones entre pantallas, destellos y efectos de
"apagar la luz".

| Bits de `$D825` | Significado |
|---|---|
| 3:0 | Nivel *N*: 0 = imagen normal, 15 = todo negro (o todo blanco) |
| 4 | 0 = fundido a negro, 1 = fundido a blanco |
| 7:5 | Sin uso |

Cada componente *c* (R, G y B, 0-15) del color final sale como:

```
a negro:   c' = round(c * (15 - N) / 15)
a blanco:  c' = 15 - round((15 - c) * (15 - N) / 15)
```

- El nivel nuevo se aplica **al empezar el VBLANK siguiente**: un frame nunca se dibuja
  con dos niveles. Escribirlo varias veces en un frame equivale a la última escritura.
- Es de solo escritura. Tras el reset de la placa vale 0. El monitor (v3.6.1 y posteriores)
  también lo pone a 0 al volver de un programa.
- No cambia nada más: las paletas, `SOLID_HIT`, la colisión entre sprites y los tiempos
  siguen igual.

```asm
; fundido a negro en 15 pasos, uno cada 2 frames
    LDX #0
@paso:
    INX
    STX $D825          ; nivel X (bit 4 = 0: a negro)
    JSR esperar_frame
    JSR esperar_frame
    CPX #15
    BNE @paso
```

Para aclarar a blanco, escribe el nivel con el bit 4 a 1 (`$10`-`$1F`). Para volver a la
imagen normal, baja el nivel hasta 0.

En C (cc65): `vc_fade(n)`, `vc_fade_out(frames)` y `vc_fade_in(frames)`.

---

## 5. El fondo: tiles y tilemap

### 5.1 Concepto

- **Patrón de tile:** los 8 bytes (×2 planos) que definen el dibujo de un tile 8×8.
- **Tilemap:** 64×32 celdas; cada celda guarda el **índice de patrón** (0-255).
- **Atributos:** 64×32 bytes; cada uno = paleta + flips + PRIO + SÓLIDO de esa celda.

El fondo se genera así: por cada celda se toma el **índice de patrón** guardado en el
tilemap y con él se busca el **dibujo (patrón)** correspondiente, que es lo que se
pinta en pantalla. El programador nunca ve ese proceso: solo escribe tilemap y patrones.

### 5.2 Escribir una celda (tilemap)

```asm
; Escribe TILE en la celda (col, fila).  celda = fila*64 + col (16 bits)
; Entrada: TILE (índice), COL, ROW
put_cell:
    JSR calc_cell          ; CUR_LO/CUR_HI = fila*64+col
    LDA CUR_LO
    STA $D800              ; addr lo
    LDA CUR_HI
    STA $D801              ; area 00 = tilemap
    LDA TILE
    STA $D802              ; dispara la escritura
    RTS

; calc_cell: CUR = ROW*64 + COL  (stride potencia de 2 -> shifts)
calc_cell:
    LDA ROW
    LSR A
    LSR A
    STA CUR_HI             ; CUR_HI = ROW >> 2
    LDA ROW
    AND #$03
    ASL A : ASL A : ASL A : ASL A : ASL A : ASL A
    STA CUR_LO             ; (ROW & 3) << 6
    LDA CUR_LO
    CLC
    ADC COL
    STA CUR_LO
    BCC cc_done
    INC CUR_HI
cc_done:
    RTS
```

### 5.3 Escribir el atributo de una celda

```asm
; put_attr: escribe el atributo de la celda ya calculada.
; Entrada: A = valor del atributo
;          CUR_LO/CUR_HI = celda (fila*64+col), p. ej. tras JSR calc_cell
; Atributo: bit7 PRIO | bit6 FLIP_Y | bit5 FLIP_X | bit4 SOLIDO | bit3 BANK1 | bits2:0 PALETA
put_attr:
    PHA
    LDA CUR_LO
    STA $D800
    LDA CUR_HI
    ORA #$40               ; area 01 = atributos
    STA $D801
    PLA
    STA $D802
    RTS
```

> **Ojo:** `put_attr` **no** calcula la celda. Debes llamar antes a `calc_cell`
> (o tener `CUR_LO/CUR_HI` ya puestos) para la celda correcta.

### 5.4 Cargar un patrón de tile (2 planos)

Un patrón ocupa `tile*8` a `tile*8+7`; se escriben **plano 0** y **plano 1**.

```asm
; Carga 8 filas del patrón TILE.  pat0/pat1 = tablas en ROM (8 bytes c/u)
load_tile:
    LDY #0
lt_loop:
    ; plano 0: area 10, pat_hi=0
    LDA #$80               ; area 10
    STA $D801
    LDA tile_dir_lo,Y      ; = (tile*8+fila) & $FF
    STA $D800
    LDA pat0,Y
    STA $D802
    ; plano 1: area 10, pat_hi=1
    LDA #$A0               ; area 10 | pat_hi
    STA $D801
    LDA tile_dir_lo,Y
    STA $D800
    LDA pat1,Y
    STA $D802
    INY
    CPY #8
    BNE lt_loop
    RTS
```

> **2bpp planar:** el color de cada píxel = `(bit del plano1, bit del plano0)`.
> Ej.: sólo plano 0 = color 1; sólo plano 1 = color 2; ambos = color 3; ninguno = 0.

---

## 6. Sprites (OAM)

### 6.0 Banco de patrones de sprite

Los sprites usan un **banco aparte** del de fondo. Su tamaño y direccionamiento:

| Aspecto | Valor |
|---------|-------|
| Patrones de sprite | **128** (índices 0..127) |
| Formato | 2bpp planar, igual que el fondo (8×8 = 8 filas × 2 planos) |
| Palabras de 16 bits | **1024** (0..1023) |
| Dirección de una fila | `patron*8 + fila` → 0..1023 |

> **Terminología (importante):** distinguir dos cosas que suenan parecido:
> - **índice de patrón de sprite**: qué dibujo usar (0..127). Es el valor que se
>   escribe en el campo **`TILE`** del OAM (offset `+2`, ver §6.1).
> - **campo `TILE` del OAM**: el byte que guarda ese índice. Rango **0..127**.
>
> En esta sección, `patron` = índice de patrón (0..127), equivalente al valor del
> campo `TILE` del OAM.

**Cómo se direcciona `patron*8+fila` en el banco:**

- `$D800` = `(patron*8 + fila) & $FF` (bits 7:0)
- `$D801` = área `11` + bit3=1 + `pat_hi` + `dir_alta` (`$C8` = plano 0, `$E8` = plano 1;
  ver §2.2 y Apéndice A.1).

> **Dirección con `dir_alta`:** el banco tiene 2048 palabras, así que `patron*8+fila`
> llega hasta 2047 (11 bits). Para `patron*8+fila <= 255` basta `$D800`; para valores
> mayores (índice de patrón ≥ 32) los bits altos van en los bits 2:0 de `$D801`:
> `$D800 = dir & $FF` y `$D801 = $C8/$E8 | (dir >> 8)`. Ejemplos:
> - patrón 5, fila 3 → dir 43 → `$D800=$2B`, `$D801=$C8` (plano 0)
> - patrón 40, fila 0 → dir 320 → `$D800=$40`, `$D801=$C9` (plano 0, dir_alta=1)
> - patrón 100, fila 7 → dir 807 → `$D800=$27`, `$D801=$CB` (plano 0, dir_alta=3)
> - patrón 255, fila 7 → dir 2047 → `$D800=$FF`, `$D801=$CF` (plano 0, dir_alta=7)

> **Rango del campo `TILE` del OAM:** el byte `TILE` (+2) usa los **8 bits (0..255)** y
> el banco tiene **256 patrones**. (Hasta la Fase 20 eran 128 y el bit 7 se ignoraba:
> TILE = 128..255 equivalía a TILE − 128.)

> ⚠️ **Los patrones 0-2 NO arrancan vacíos**: la secuencia de inicialización los
> **graba con arte de demo** (fase 3, ver §9). Los 256 patrones son utilizables, pero
> los tres primeros traen dibujos hasta que se sobrescriban.

| Patrones | Al arrancar | ¿Utilizable? |
|---|---|---|
| **0** | **cara** (arte de demo) | ✅ Sí, sobrescribiendo |
| **1** | **rombo** (arte de demo) | ✅ Sí, sobrescribiendo |
| **2** | **X** (arte de demo) | ✅ Sí, sobrescribiendo |
| 3-255 | Ceros | ✅ Sí |

Los tres son dibujos multicolor 8×8 que se usan en las demos de sprites. Si tu juego
usa los patrones 0, 1 o 2, **sobrescríbelos** antes de mostrar sprites.

**Sobrescribir los patrones 0-2** (mismo mecanismo que cualquier patrón de sprite;
dirección `patron*8 + fila`, `$D801` = `$C8` plano 0 / `$E8` plano 1; ver §2.2 y
Apéndice A.1):

```asm
; patron de sprite 0, fila 0, plano 0
    LDA #$00 : STA $D800     ; dir = patron*8 + fila = 0
    LDA #$C8 : STA $D801     ; area 11 + sprite + plano 0
    LDA #$FF : STA $D802     ; plano 0
; plano 1 (escribe la palabra completa de 16 bits)
    LDA #$E8 : STA $D801
    LDA #$00 : STA $D802
```

> **Importante:** las escrituras del CPU se **ignoran mientras `init_done='0'`**, es
> decir durante el arranque (~275 µs) y mientras un setup `$D816` tenga `BUSY=1`.
> **Espera `VIDEO_READY`** (bit 4 de `$D803`) antes de escribir patrones.

> Los **tiles de fondo 0-7** tienen el mismo caso: vienen con texturas de demo y se
> sobrescriben exactamente igual por la misma vía.

### 6.1 Estructura (5 bytes por sprite)

| Offset | Campo |
|--------|-------|
| +0 | `X` (bits 0-7 de la X de 9 bits) |
| +1 | `Y` (0-255). **Y ≥ 248 = deshabilitado para dibujar** (ver nota) |
| +2 | `TILE` (**0-255**, ver §6.0) |
| +3 | `FLAGS` (incluye el bit 8 de X) |
| +4 | `COLL_POINT` |

**FLAGS:** `bit7 FLIP_Y | bit6 FLIP_X | bit5 PRIO | bit4 SCALE2X | bit3 PALETA(2) | bit2 X_bit8 | bits1:0 PALETA(1:0)`

- `PRIO=1` → sprite **detrás** del fondo (sólo se ve en huecos del fondo).
- `PRIO=0` → sprite **delante** del fondo.
- `SCALE2X=1` → sprite dibujado al doble (16×16 en pantalla), **duplicando los
  píxeles de un único patrón**. No compone 4 patrones: ver §6.2b y §13.
- **`X_bit8` (bit 2)** = bit 8 de la coordenada X → permite X de **0 a 511**
  (toda la pantalla, 0-319). Ver §6.2.
- Prioridad entre sprites: **menor índice de OAM gana**.

**Dirección del byte en el OAM:** `sprite*5 + offset` (sprite 0..47 → byte 0..239).

> ⚠️ **`Y ≥ 248` solo desactiva el dibujado.** El barrido de colisión (§10) recorre
> los sprites 0-31 **sin filtrar por Y** (los 32-47 solo con `Y < 240`, §6.6), así que
> un sprite 0-31 “aparcado” en `Y = 248`
> **puede activar `SOLID_HIT`** si su `COLL_POINT` cae sobre una celda sólida. Si
> deshabilitas sprites aparcándolos, pon también su `COLL_POINT` en `$00` sobre una
> zona no sólida, o asigna a las celdas de destino un atributo sin el bit 4.

### 6.2 Coordenada X de 9 bits

La pantalla tiene 320 px de ancho, pero el byte X del OAM es de 8 bits (0-255).
Para que un sprite llegue a la **mitad derecha** (X 256-319), la X es de **9 bits**:

- **Bits 7:0** → en el byte `X` (+0) del OAM.
- **Bit 8** → en el **bit 2 de FLAGS**.

Ejemplos:

| X deseada | byte X (+0) | FLAGS bit 2 |
|-----------|-------------|-------------|
| 4 | `$04` | 0 |
| 200 | `$C8` | 0 |
| 255 | `$FF` | 0 |
| 256 | `$00` | 1 |
| 312 | `$38` | 1 |

(El bit 2 de FLAGS se combina con la paleta y demás flags; p. ej. paleta 0 + X>255 → FLAGS = `$04`.)

```asm
; mover un sprite 1 px a la derecha con X de 9 bits (XLO = byte X, XHI = bit 8)
    INC XLO
    BNE .lim
    INC XHI           ; acarreo 255->256 -> bit 8
.lim:
    ; escribir byte X y FLAGS (bit2 = XHI)
    LDA XLO : STA $D802   ; (tras poner addr al byte X)
    ; FLAGS = (XHI<<2) | flags/paleta
```

### 6.2b Escalado 2× (`SCALE2X`)

El bit 4 de `FLAGS` activa el escalado 2×. **Escala en los dos ejes**: un sprite
8×8 pasa a ocupar **16×16 píxeles** en pantalla.

**Lo que hace exactamente:** cada píxel del patrón se dibuja como un bloque de
2×2. Se sigue leyendo **un solo patrón** (el del campo `TILE`), y cada fila y
cada columna se repiten dos veces.

| | Ancho en pantalla | Patrón leído |
|---|---|---|
| `SCALE2X=0` | 8 px | `TILE` |
| `SCALE2X=1` | 16 px | `TILE` (el mismo) |

> ⚠️ **No compone 4 patrones.** No lee `TILE+1`, `TILE+2` ni `TILE+3`. Un
> `SCALE2X` **no** es un "sprite grande" hecho de cuadrantes: es el mismo dibujo
> ampliado. Para un objeto de 16×16 con detalle propio, usa 4 sprites de 8×8 (4
> patrones del banco de 128).

**Qué usar según el caso:**

| Quieres | Cómo |
|---|---|
| El mismo dibujo al doble | `SCALE2X=1`, 1 sprite |
| Un dibujo de 16×16 **distinto** (4 patrones) | **4 sprites** de 8×8, sin `SCALE2X` |
| Un dibujo de 32×32 | 16 sprites de 8×8 |
| Efecto pixel-art "gordo" en 2× | `SCALE2X=1` |

**Efecto en la colisión:** si el sprite es 2×, `COLL_POINT` se escala solo
(`dx 0-7 → 0-15`). Tú sigues escribiendo dx/dy en escala 0-7. Ver §10.3.

```asm
; mismo dibujo (patron 9) al doble: ocupa 16x16 desde (X,Y)
    LDA #$10          ; FLAGS: bit4 = SCALE2X
    STA $D802
```

**Coste:** el `SCALE2X` se resuelve **dentro del line buffer**, sin sprites ni
patrones extra. Pero el sprite 2× sigue ocupando **1 de los 12 huecos por
línea** (§13), no 4.

### 6.2c Prioridad, transparencia y solapes entre sprites

Tres reglas que conviene tener claras antes de diseñar los gráficos:

**1. Cada sprite es transparente contra su propio patrón.** Donde sus dos planos
valen 0 (`pixcode 00`), ese píxel **no existe**: se ve lo que haya detrás (fondo o
`BG_COLOR`). No depende del fondo ni de otros sprites.

**2. Solo se dibuja UN sprite por píxel: el OPACO de menor índice.** El line buffer
guarda los primeros 16 sprites de la línea en orden de índice; en cada píxel gana el
de índice más bajo **cuyo píxel no sea color 0**.

| Píxel del sprite de índice bajo | Píxel del de índice alto | Se ve |
|---|---|---|
| opaco | opaco | **el de índice bajo** |
| opaco | transparente | **el de índice bajo** |
| transparente | opaco | **el de índice alto** |
| transparente | transparente | **fondo / `BG_COLOR`** |

**3. SÍ hay transparencia entre sprites.** Donde el sprite de delante es transparente
se ve el sprite de detrás, y si no hay ninguno opaco, el fondo. Es automática: no usa
registros ni bits nuevos.

- **`PRIO`:** primero se elige el sprite y después se aplica **su** `PRIO` frente al
  fondo. Un sprite opaco de índice bajo con `PRIO=1` sigue ocultando a los de índice
  mayor, aunque a él lo tape el fondo.
- **Cambiar un patrón de sprite a mitad de pantalla:** la opacidad se lee al principio
  de cada línea física; la línea en curso puede usar la anterior.
- **Límite de 16 por línea:** cuentan los sprites que cruzan la línea en Y, aunque sean
  totalmente transparentes o estén fuera de pantalla en X.

**Consejos de diseño:**

- Usa **contornos con esquinas transparentes** para que el solape se lea bien.
- El orden visual se controla con el **índice del sprite** (menor = delante) y con
  **`PRIO`** (bit 5 de FLAGS) frente al fondo.

> **Presupuesto:** máximo **16 sprites por línea**. Del 17.º en adelante se pierden;
> `OVERFLOW` (bit 6 de `$D803`) se activa al llegar a 16. Dos personajes de 16×16 (2×2 sprites) ocupan
> **2 sprites por línea cada uno**: sobran 12 para proyectiles y efectos.

### 6.3 Escribir un campo del OAM

El byte de un campo del sprite `SPR` está en `SPR*5 + FIELD`. Para multiplicar por 5
sin instrucción de multiplicar, mantén una tabla `SPR_BASE` en ROM con
`[0, 5, 10, 15, ..., 235]` y usa `LDA SPR_BASE,X` (una entrada por sprite).

```asm
; oam_put: escribe DATA en el campo FIELD del sprite SPR.
; Entrada: A = DATA, X = SPR (0-47), Y = FIELD (0-4)
; Requiere: tabla SPR_BASE con SPR*5 para cada sprite.
oam_put:
    PHA                    ; guardar DATA
    LDA SPR_BASE,X         ; byte base = SPR*5
    STA BIDX
    TYA                    ; FIELD
    CLC
    ADC BIDX               ; byte = SPR*5 + FIELD
    STA BIDX
    LDA BIDX
    STA $D800              ; direccion baja = byte del OAM
    LDA #$C0               ; area 11, bit3=0 -> OAM; dir alta = 0
    STA $D801
    PLA                    ; recuperar DATA
    STA $D802              ; dispara la escritura
    RTS
```

> El OAM tiene 240 bytes (48 sprites × 5). Todos caben en `$D800` con la dirección
> alta en 0, por eso `$D801` es siempre `$C0`.

### 6.4 Definir un sprite completo (helper de juego)

```asm
; sprite_put: escribe los 5 campos del sprite SPR de una vez.
; Entrada: XSPR, YSPR, TILE, FLAGS, COLL = valores de los 5 campos
;          SPR = indice del sprite (0-47)
; Usar dentro del VBLANK.
sprite_put:
    LDX SPR                ; indice de sprite para oam_put
    LDA XSPR
    LDY #0                 ; campo 0 = X
    JSR oam_put
    LDA YSPR
    LDY #1                 ; campo 1 = Y
    JSR oam_put
    LDA TILE
    LDY #2                 ; campo 2 = TILE
    JSR oam_put
    LDA FLAGS
    LDY #3                 ; campo 3 = FLAGS (paleta, flips, PRIO, X_bit8)
    JSR oam_put
    LDA COLL
    LDY #4                 ; campo 4 = COLL_POINT
    JSR oam_put
    RTS
```

> `oam_put` espera: **A = dato**, **X = sprite**, **Y = campo**. `sprite_put` toma
> los datos de sus variables y los pasa uno a uno. El sprite queda **completo**
> (los 5 campos); los sprites no usados deben llevar **Y ≥ 248** para deshabilitarse.

### 6.5 OAM sombra (`$D900`-`$D9EF`) y copia en el VBLANK (`$D81D`)

Escribir 32 sprites por el puerto indirecto cuesta unos 2.000-2.900 ciclos de CPU (48: ~1,5×)
y, para que no se vean sprites a medias, hay que hacerlo dentro del VBLANK. La **OAM
sombra** es una segunda copia de la OAM (240 bytes, el mismo formato de 5 bytes por
sprite de §6.1) que se **lee y se escribe como memoria normal**, sin el puerto, en
cualquier momento del frame: puede ser directamente la tabla de sprites del juego. Escribir `$D81D` pide al hardware que la pase **entera** a la OAM al
**empezar el próximo VBLANK**:

```asm
OAM_SHADOW = $D900           ; sprite*5 + campo (X, Y, TILE, FLAGS, COLL)
OAM_COMMIT = $D81D

    ; ... en cualquier momento del frame:
    INC OAM_SHADOW+0*5+0     ; jugador 1 pixel a la derecha (lee y escribe)
    LDA OAM_SHADOW+0*5+1     ; Y del jugador
    CLC : ADC vel_y
    STA OAM_SHADOW+0*5+1
    ; ...
    STA OAM_COMMIT           ; cualquier valor: copia en el proximo VBLANK
```

- **El cambio es atómico**: el frame en curso se dibuja con la OAM de antes y el
  siguiente con la sombra entera. Nunca se ven sprites a medio mover, aunque la
  sombra se escriba en mitad de la pantalla.
- **El CPU no se para**. La copia la hace el vídeo en ~6 µs (~9 µs con los 48
  sprites, §6.6) al empezar el VBLANK (línea física 480), antes del barrido de
  colisión (`SOLID_HIT`).
- **Se lee como RAM**: leer `$D900`-`$D9EF` devuelve lo último escrito, sin esperas.
  Valen las instrucciones de lectura-modificación-escritura (`INC`, `DEC`, `ASL`,
  `ROL`... también indexadas). No hace falta otra copia de las posiciones en RAM.
  Lo que se lee es la sombra, no la OAM que se está dibujando: tras escribir, se lee
  el valor nuevo aunque todavía no se haya hecho la copia.
- **Escribe la sombra entera antes del primer commit**: arranca con valores sin
  definir (usa `Y ≥ 248` en los sprites que no uses). Después basta con cambiar los
  campos que cambien: la sombra conserva lo demás.
- **Un commit por frame**: varias escrituras de `$D81D` antes del VBLANK equivalen a
  una. Si se escribe durante el VBLANK, la copia espera al **siguiente** VBLANK.
- **El puerto sigue funcionando**: lo escrito en la OAM por `$D800`-`$D802` vale hasta
  la siguiente copia, que lo pisa. No mezcles los dos métodos en los mismos sprites.
- **Durante el setup (`BUSY`)** la copia no se hace: queda pendiente hasta el primer
  VBLANK con el setup terminado. El reset de la placa cancela una copia pendiente.
- `$D800`/`$D801` no se tocan. Si el core no tiene OAM sombra, escribir `$D81D` o
  `$D900`-`$D9EF` no hace nada.
- **Sprites 32-47:** la copia lleva sus 80 bytes (`$D9A0`-`$D9EF`) solo desde que el
  programa escribe alguno de ellos; ver §6.6.

### 6.6 48 sprites (manual 3.6)

El OAM tiene **48 sprites**. Los 16 nuevos (32-47) van **a continuación** de los 32 de
siempre, con el mismo formato de 5 bytes, así que los programas hechos para 32 sprites
funcionan sin cambios:

| | Sprites 0-31 | Sprites 32-47 |
|---|---|---|
| Puerto (`$D800`-`$D802`, área `$C0`) | direcciones 0-159 | direcciones **160-239** |
| OAM sombra (§6.5) | `$D900`-`$D99F` | **`$D9A0`-`$D9EF`** |
| Colisión sprite↔sprite (§10.5) | `$D821`-`$D824` | **`$D826`-`$D827`** (`$D825` es `FADE`) |
| Prioridad | delante | detrás de los 0-31 (menor índice gana, como siempre) |

Los 240 bytes caben en una página: con `X` = `sprite*5 + campo` (0-239) se llega a
cualquier campo de cualquier sprite con `LDA $D900,X` / `STA $D900,X`.

**Un programa de 32 sprites nunca ve los sprites 32-47:**

- **El reset y el `SETUP` (`$D816`) los ocultan** (`Y = $FF`). A los sprites 0-31 no
  los tocan, como siempre.
- **La copia de la sombra (`$D81D`) solo los incluye si el programa escribió algo en
  `$D9A0`-`$D9EF`** desde el último reset o `SETUP`. Mientras tanto copia 160 bytes,
  como antes, y los sprites 32-47 siguen ocultos aunque la sombra tenga datos viejos.
  Con los 240 bytes la copia tarda ~9 µs.
- **Ocultos (`Y ≥ 240`) no dan `SOLID_HIT`** (§10). Los 0-31 siguen contando aunque
  estén aparcados en `Y = 248`, como siempre.
- **El monitor v3.8.0 los oculta** al arrancar y al volver de un programa (en la OAM y
  en la sombra), así un programa de 32 sprites que se ejecute después de uno de 48 no
  los hereda.

Para usarlos basta con escribirlos como los otros. En C, `VC_NUM_SPRITES` vale 48 y
`vc_spr_hit(n)` acepta 0-47. **Rellena la sombra de los 48 antes del primer commit**
(`Y ≥ 248` en los que no uses).

> **¿Qué core hay?** Escribe un valor en `$D9A0` y léelo: con el core de 48 sprites se
> lee lo escrito; con el de 32, esa dirección no existe (el bus queda libre). Con el core
> de 32, escribir en `$D9A0`-`$D9EF` o en las direcciones 160-239 del puerto no hace
> nada: el programa funciona, pero solo se ven los sprites 0-31.

El límite de **16 sprites por línea** (§6.2c) y `OVERFLOW` no cambian: con 48 sprites
es más fácil llegar a él (por ejemplo, 3 filas de 16 a la misma altura).

---

## 7. Scroll

El **scroll** desplaza la cámara sobre el mapa 64×32. Es global (por banda, ver §8).

### 7.1 Registros

- `$D804/$D805` = scroll X, en **píxeles lógicos**: 0..511 (bits 2:0 en `$D805`).
- `$D806/$D807` = scroll Y, en **píxeles lógicos**: 0..255 (bits 2:0 en `$D807`).

> Los registros almacenan **11 bits** (0..2047), pero el mapa mide 64×32 tiles =
> 512×256 px. El scroll se **suma en 11 bits** y el exceso lo absorbe el módulo al
> calcular la celda: **X envuelve módulo 512 y Y módulo 256**. Así, `512` equivale a
> `0` en X y `256` a `0` en Y.
>
> Los valores fuera de rango **no se descartan**: entran en la suma y vuelven a caer
> en el mapa por esa envoltura. Como 512 y 256 son múltiplos del tamaño del tile
> (8), el resultado práctico coincide con haber escrito el valor reducido — pero
> **conviene escribir siempre 0..511 en X y 0..255 en Y** para que el código
> diga lo mismo que hace el hardware.

### 7.2 Mover la cámara

```asm
; Avanzar la cámara 1 px a la derecha (en VBLANK)
    INC SCX_LO
    BNE sc_ok
    INC SCX_HI
sc_ok:
    LDA SCX_LO
    STA $D804
    LDA SCX_HI
    STA $D805
```

- **Envoltura:** el mapa envuelve en X **módulo 512 px (64 tiles)** y en Y
  **módulo 256 px (32 tiles)**. Al salir por un borde, reaparece por el otro.
- **Velocidad:** cambia `scroll` una vez por frame (en VBLANK) para 1 px/frame máx.

> ⚠️ **Rellena todo el mundo:** las celdas que el scroll pueda alcanzar
> (columnas 0-63, filas 0-31) deben tener contenido, o se verá basura.

---

## 8. Split de raster (bandas / HUD)

Divide la pantalla en **hasta 3 bandas verticales** con scroll independiente.
Ideal para **HUD fijo** arriba y/o abajo.

### 8.1 Registros

| Dir | Registro | Significado |
|-----|----------|-------------|
| `$D809` | `RASTER_LINE0` | **Primera línea (en píxeles) NO incluida en la banda superior.** `$FF` = sin banda superior |
| `$D80A/$D80B` | `BAND2_X` lo/hi | Scroll X de la banda superior |
| `$D80C/$D80D` | `BAND2_Y` lo/hi | Scroll Y de la banda superior |
| `$D80E` | `RASTER_LINE1` | **Primera línea (en píxeles) NO incluida en la banda media.** `$FF` = sin banda inferior |
| `$D80F/$D810` | `BAND3_X` lo/hi | Scroll X de la banda inferior |
| `$D811/$D812` | `BAND3_Y` lo/hi | Scroll Y de la banda inferior |

- `RASTER_LINE0`/`RASTER_LINE1` están en **píxeles** (0-239), no en filas de tile.
- **Banda superior** = líneas `0 .. RASTER_LINE0-1` → usa `BAND2_*`.
- **Banda media** = líneas `RASTER_LINE0 .. RASTER_LINE1-1` → usa scroll normal (`$D804`).
- **Banda inferior** = líneas `RASTER_LINE1 .. 239` → usa `BAND3_*`.

**`BAND2_X`/`BAND3_X`/`_Y` funcionan igual que el scroll global** `$D804/$D805`
(bits 2:0 en el registro `_HI`), pero recuerda que **BAND2_X lo/hi ocupan `$D80A`/`$D80B`**
y **BAND3_X lo/hi ocupan `$D80F`/`$D810`** (ver la tabla de registros de §2.1).

**¿Qué pasa si desactivas una banda (`$FF`)?** Hay 4 casos:

| `RASTER_LINE0` | `RASTER_LINE1` | Resultado |
|----------------|----------------|-----------|
| `$FF` | `$FF` | Toda la pantalla usa el **scroll global** (`$D804`). Nada de bandas |
| valor | `$FF` | Arriba `BAND2_*`, el resto **scroll global** (no hay banda inferior) |
| `$FF` | valor | Arriba+medio **scroll global**, abajo `BAND3_*` (no hay banda superior) |
| valor | valor | Arriba `BAND2_*`, medio **scroll global**, abajo `BAND3_*` |

> Es decir: la **banda media siempre existe** y usa el scroll global. Si desactivas
> la superior, la media empieza desde la línea 0. Si desactivas la inferior, la media
> llega hasta abajo. `BAND2_*` solo se usa si `RASTER_LINE0` no es `$FF`.

> El corte entre bandas ocurre en un **límite de fila de tile** (el valor de
> `RASTER_LINE` se redondea hacia abajo a la fila de 8 píxeles correspondiente).
> Por eso conviene fijar `RASTER_LINE` en un **múltiplo de 8**. `$FF` (`255`) = banda
> desactivada.

### 8.2 Ejemplo: HUD fijo arriba y abajo, juego al medio

```asm
; En el arranque:
    LDA #24                ; banda superior = 3 filas de tiles (0 margen + 2 HUD)
    STA $D809
    LDA #216               ; banda inferior empieza en linea 216 (filas 27..28 utiles)
    STA $D80E
    ; HUD fijo: scroll 0 en ambas bandas
    LDA #0
    STA $D80A : STA $D80B : STA $D80C : STA $D80D
    STA $D80F : STA $D810 : STA $D811 : STA $D812
```

- La fila de tilemap `n` empieza en la línea de píxeles `n*8`.
- Con `RASTER_LINE0=24`, la banda superior cubre las **líneas 0..23 = filas 0..2**
  (fila 0 = margen; usa filas 1-2 para el HUD).
- Con `RASTER_LINE1=216`, la banda inferior cubre las **líneas 216..239 = filas 27..29**
  (la fila 27 del mapa se solapa también con la banda media). Recuerda que la **fila 29
  puede recortarse** por overscan: para el HUD inferior usa las **filas 27-28**.

### 8.3 Tabla de scroll por línea (`$D819`-`$D81C`, `$D828`)

Las bandas dan 3 cortes. La **tabla por línea** da un scroll X y/o Y **distinto para cada
una de las 240 líneas lógicas**, que el hardware aplica solo, sin gastar CPU: parallax
de muchas franjas, ondas de agua o de calor, carreteras pseudo-3D, efectos de espejo…

| Dir | Registro | Significado |
|-----|----------|-------------|
| `$D819` | `LS_CTRL` | bit 0 = tabla X activa, bit 1 = tabla Y activa. **Al arrancar, 0** |
| `$D81A` | `LS_LINE` | Línea (0-239) de la próxima escritura |
| `$D81B` | `LS_LO` | Bits 7:0 del valor |
| `$D81C` | `LS_HI` | Bits 2:0 = bits 10:8 del valor; **bit 7 = tabla** (0 = X, 1 = Y). Escribe la entrada y **avanza `LS_LINE`** (se detiene en 255) |
| `$D828` | `LS_COUNT` | Cuántas líneas seguidas escribe cada `LS_HI` (manual 3.8). **1 tras el reset**; 0 = 256 |

- Con la tabla de un **eje** activa, la línea lógica `L` usa `tabla[L]` como scroll de
  ese eje, **en vez del scroll de su banda** (`$D804`/`$D806`, `BAND2_*`, `BAND3_*`). El
  otro eje sigue como siempre: se pueden mezclar, p. ej. bandas para Y y tabla para X.
- El valor se aplica en las **dos líneas físicas** de la línea lógica, y en el mismo
  instante en que hoy cambian las bandas (al final de la línea anterior).
- Las tablas viven en el core (2 × 256 entradas de 11 bits). **No las borra el setup**
  ni el reset; solo `LS_CTRL` vuelve a 0 con el reset.
- **Colisión (`SOLID_HIT`):** en el VBLANK queda el scroll de la línea 239, así que el
  barrido de colisión usa ese valor (igual que con las bandas usa el de la última).
- Puedes reescribir la tabla en cualquier momento; si lo haces a mitad de imagen, las
  líneas ya dibujadas usan el valor viejo hasta el frame siguiente.

```asm
; Onda en las líneas 24-175: X[L] = seno[(L + fase) & 31]
    LDA #24 : STA $D81A          ; empezar en la línea 24
    LDX fase
    LDY #152                     ; 152 líneas
@l: LDA seno,X : STA $D81B       ; valor (0-16)
    LDA #$00   : STA $D81C       ; bits altos = 0, tabla X -> escribe y avanza
    INX : TXA : AND #31 : TAX
    DEY : BNE @l
    LDA #$01 : STA $D819         ; activar solo la tabla X
```

**Franjas con una escritura (`LS_COUNT`, manual 3.8).** En un fondo de parallax casi
todas las líneas repiten el valor de su franja (cielo, nubes, montañas, suelo,
marcador); solo zonas como el agua cambian línea a línea. Con `LS_COUNT = N`, cada
escritura de `LS_HI` copia el valor en **N líneas seguidas** desde `LS_LINE`, y
`LS_LINE` avanza N (se detiene en 255; las líneas más allá de la 255 no se escriben).
Una franja de 80 líneas cuesta lo mismo que una línea:

```asm
    LDA #80  : STA $D828         ; LS_COUNT: 80 líneas por escritura
    LDA #0   : STA $D81A         ; desde la línea 0
    LDA nub  : STA $D81B         ; scroll de las nubes
    LDA #0   : STA $D81C         ; escribe las líneas 0-79 (LS_LINE pasa a 80)
    LDA cer  : STA $D81B
    LDA #0   : STA $D81C         ; líneas 80-159, otra franja
    LDA #1   : STA $D828         ; LS_COUNT = 1: el agua, línea a línea
```

- El core copia el valor a **una línea por ciclo de 27 MHz** (256 líneas = 9,5 µs) sin
  detener al CPU, y guarda hasta **4 escrituras en cola** mientras copia. Una franja de
  menos de ~95 líneas termina antes de que el CPU pueda escribir la siguiente; con 4 en
  cola no se pierde ninguna aunque se llenen las dos tablas enteras seguidas.
- `LS_COUNT` se mantiene hasta que se vuelve a escribir: **déjalo en 1** antes de volver
  a escribir línea a línea (las funciones de la librería y de la ROM lo esperan así).
- Con el core anterior `LS_COUNT` no existe y cada `LS_HI` escribe una sola línea.

Con la librería cc65 (y en la ROM API): `vc_line_scroll_enable`, `vc_line_scroll_set`,
`vc_line_scroll_load`, `vc_line_scroll_fill` y `vc_line_scroll_run(eje, primera,
cuantas, valor)`, que escribe una franja y deja `LS_COUNT` en 1.

---

## 9. Modo texto

No es un modo aparte: es **el mismo sistema de tiles, con una fuente cargada como
dibujos**. Escribes el **código ASCII** como índice de tile en el tilemap y aparece
el carácter correspondiente.

- Fuente: charset del C64 (96 caracteres, `$20`-`$7F`), 8×8, 1bpp expandido a 2bpp.
- **`tile = ASCII`** → aparece el glifo. No tienes que dibujar las letras: basta
  con escribir el código ASCII como índice de patrón.
- Usa la **paleta 0** del fondo (color 3 = tinta = blanco).
- **Rango útil:** `$20` (espacio) a `$7F`. Mayúsculas `$41-$5A`, minúsculas `$61-$7A`
  (están remapeadas internamente), dígitos `$30-$39`, signos `$21-$3F`.

> **Reserva de tiles:** la fuente ocupa los patrones `$20`-`$7F`, que el hardware
> **ya deja cargados al arrancar**. Estos patrones **no son un rango vacío: contienen
> la fuente**.
>
> ⚠️ **No borres ni sobrescribas `$20`-`$7F`** si quieres usar texto: un "clear de
> patrones" que escriba 0 en todo el banco **borra la fuente y el texto deja de
> verse**. Si necesitas ese rango para gráficos, tendrás que recargar los glifos
> después (o renunciar al texto). Los tiles `$00`-`$1F` y `$80`-`$FF` están libres.

### 9.1 La rejilla de texto

El texto vive en el **tilemap** (64×32 celdas). Una pantalla de texto usa las
40 columnas visibles × **29 filas útiles** (filas 1..28; la 0 y la 29 se reservan
por el desfase y por overscan). La **celda del cursor** se calcula igual que
cualquier celda:

```
celda = fila * 64 + columna
```

### 9.2 Variables de la consola (zero page sugeridas)

```
CX = $40        ; columna del cursor (0..39)
CY = $41        ; fila del cursor (0..28)   ; la fila 29 puede recortarse (overscan)
CTMP = $42      ; temporal
```

### 9.3 `put_xy`: escribir un carácter en una posición

```asm
; A = caracter ASCII, CX = columna, CY = fila
put_xy:
    STA CTMP
    ; celda = CY*64 + CX  (stride 64 = shift)
    LDA CY
    LSR A : LSR A : STA $18      ; celda_hi = CY >> 2
    LDA CY
    AND #$03
    ASL A : ASL A : ASL A : ASL A : ASL A : ASL A
    ORA CX                        ; | CX (0..39, cabe en 6 bits)
    STA $17                       ; celda_lo
    ; escribir en el tilemap (area 00)
    LDA $17 : STA $D800
    LDA $18 : STA $D801
    LDA CTMP : STA $D802          ; tile = ASCII -> glifo
    RTS
```

### 9.4 `put_char`: carácter en el cursor y avanzar

```asm
; A = caracter ASCII. Avanza el cursor; al final de linea, salta.
; Usa CX/CY como posicion del cursor (ver §9.2).
put_char:
    CMP #$0D               ; CR = fin de linea
    BEQ .cr
    JSR put_xy             ; dibuja A en (CX,CY); put_xy conserva A
    ; avanzar columna
    INC CX
    LDA CX
    CMP #40                ; 40 columnas
    BCC .fin
    LDA #0 : STA CX        ; nueva linea
    INC CY
.fin:
    RTS
.cr:
    LDA #0 : STA CX
    INC CY
    RTS
```

### 9.5 `put_str`: imprimir una cadena

```asm
; X = indice en la cadena (terminada en 0)
put_str:
    LDA cadena,X
    BEQ .fin
    JSR put_char
    INX
    JMP put_str
.fin:
    RTS
```

### 9.6 Borrar pantalla (llenar con espacios)

La pantalla visible son 40 columnas × 29 filas útiles (filas 1..28), pero el mapa
mide 64 de ancho. Por eso NO vale con rellenar celdas seguidas: hay que recorrer
**fila por fila** (40 celdas en cada una) saltando el resto de la línea del mapa.

```asm
; Rellena las 40x29 celdas utiles (filas 1..28) con espacio ($20).
;   celda(fila,col) = fila*64 + col
;   $D800 = celda_lo = ((fila & 3) << 6) | col
;   $D801 = celda_hi = fila >> 2          (area 00)
; FROW = fila actual (empieza en 1).  Y = columna actual (0..39)
clear_screen:
    LDA #1
    STA FROW              ; fila actual = 1
    LDX #28               ; 28 filas (1..28)
clr_row:
    LDY #0                ; columna visible 0..39
clr_col:
    ; $D801 = fila >> 2  (calcular desde FROW)
    LDA FROW
    LSR A : LSR A
    STA $D801             ; area 00 | (fila >> 2)
    ; $D800 = ((fila & 3) << 6) | col   (col = Y)
    LDA FROW
    AND #$03
    ASL A : ASL A : ASL A : ASL A : ASL A : ASL A
    STY CTMP              ; guardar Y (TYA borraria el resultado)
    ORA CTMP              ; ORA col
    STA $D800
    LDA #$20              ; espacio
    STA $D802             ; dispara la escritura
    INY
    CPY #40
    BNE clr_col
    INC FROW              ; siguiente fila
    DEX
    BNE clr_row
    RTS
```

> **Cálculo de la dirección de celda:** la fila `f` empieza en `celda = f*64`.
> El byte bajo para col 0 es `((f & 3) << 6)` y el bit alto (`f >> 2`) va en `$D801`.
> Esta versión recalcula ambos bytes desde `f` y `col` en cada celda (sin llevar
> acarreo), igual que `put_xy` (§9.3). Requiere las variables `FROW` y un temporal.

> **Nota:** `$D802` no auto-incrementa; hay que reescribir `$D800/$D801` antes de cada
> `$D802`, como hace el ejemplo. Con el core de la Fase 27 se puede usar `$D82F`, que
> avanza solo (§2.4b).

### 9.7 Scroll de texto (subir una línea)

Cuando el cursor pasa de la última fila, desplaza todo el texto una fila hacia
arriba y deja la última línea en blanco. Se hace **copiando el tilemap** desde RAM
(o releyendo si tuvieras lectura de VRAM; hoy se mantiene **una copia en RAM**):

```asm
; Idea: el juego mantiene el texto en una RAM de 40x29 (1160 bytes) para las filas
; utiles 1..28. scroll_text: copia fila N+1 sobre fila N, y limpia la fila 28.
; Luego reescribe las celdas de VRAM que cambiaron (o toda la pantalla).
```

> **Recomendación:** la memoria de vídeo es de **solo escritura** (no se puede leer
> de vuelta; la única excepción es la OAM sombra, §6.5), así que la consola mantiene su propia **copia del texto en RAM**
> (1160 B para 29 filas) y la vuelca a la VRAM por bloques. Es lo estándar.

### 9.8 HUD de texto con split de raster

Para un marcador **fijo** (score, vidas) sobre el juego, usa el **split de raster**
(§8): reserva una banda (p. ej. la superior) con **scroll 0** y escribe el texto en
las filas del tilemap que caen en esa banda. El texto queda fijo mientras el juego
scrollea.

```asm
; banda superior de 3 filas (raster_line0 = 24): filas 1-2 para el HUD
; escribir "SCORE 000000" en la fila 1, columnas 2..
```

### 9.9 Ejemplo completo: pantalla de título

```asm
start_text:
    JSR clear_screen
    LDA #10 : STA CX       ; columna 10
    LDA #5  : STA CY       ; fila 5
    LDX #0
    JSR put_str_title
    RTS

title:  .byte "MI JUEGO", $0D
        .byte "PULSA FIRE", 0
```

### 9.10 Colores del texto

El color lo da la **paleta de la celda** (bits 1:0 del atributo de esa celda), no el
tilemap. Para cambiar el color de un texto, escribe el **atributo** de la celda:

```asm
; poner el texto de la celda (CX,CY) en paleta P (0..3)
; (usar la misma celda; area 01 = atributos)
    ; celda = CY*64 + CX  -> $17/$18
    LDA $17 : STA $D800
    LDA $18 : STA $D801    ; OJO: aqui area 00; para atributo, ORA #$40 en $18
    ; ... ver put_attr del manual §5.3
```

### 9.11 Resumen de la fuente

| Rango ASCII | Contenido |
|-------------|-----------|
| `$20` | espacio |
| `$21`-`$2F` | signos (`!"#$%&'()*+,-./`) |
| `$30`-`$39` | dígitos `0`-`9` |
| `$3A`-`$40` | signos (`:;<=>?@`) |
| `$41`-`$5A` | mayúsculas `A`-`Z` |
| `$5B`-`$60` | signos (`[\]^_` + backtick) |
| `$61`-`$7A` | minúsculas `a`-`z` |
| `$7B`-`$7F` | `{|}~` (algunos en blanco) |

> `CR` (`$0D`) se usa como **fin de línea** en las rutinas de consola (no es un glifo).

---

## 10. Colisiones: sprite↔tile y sprite↔sprite

### 10.1 Concepto

- Marca celdas del fondo como **sólidas**: bit 4 del **atributo** de la celda.
- El hardware comprueba el **COLL_POINT** de cada sprite **una vez por frame,
  al entrar en VBLANK** (barrido completo del OAM), y pone el flag `SOLID_HIT`
  (bit 5 de `$D803`) si **algún** sprite toca una celda sólida.
- `SOLID_HIT` **no es un evento pegajoso**: refleja la situación del **frame en
  curso**. Se vuelve a evaluar cada frame (con los `COLL_POINT` y el OAM del momento)
  y el resultado se mantiene hasta el siguiente frame. Si quieres construir una copia
  en RAM del OAM, **escríbelo en el mismo VBLANK**.
- **Leer `$D803` no limpia `SOLID_HIT`**; el bit refleja el frame en curso hasta el
  siguiente VBLANK.
- **No hay filtro por `Y` en los sprites 0-31:** el barrido los recorre todos,
  incluidos los que están en `Y ≥ 248` (que sí están deshabilitados para *dibujar*, ver
  §6.1). Los sprites 32-47 solo cuentan si están en pantalla (`Y < 240`, §6.6).
- **El scroll SÍ se aplica** (desde v2.9): el barrido suma `scroll_x`/`scroll_y` a la
  posición del sprite antes de calcular la celda, exactamente igual que el dibujado.
  El punto de colisión cae sobre la **misma celda que se ve en pantalla**.
- **No hay recorte a la pantalla:** la celda es la del **mapa** (64×32), no la de la
  pantalla. Con scroll, un punto fuera del área visible apunta a la celda del mapa
  que tocaría ver; sin scroll, puede caer fuera de las 40 columnas visibles.

> ⚠️ **Limitación con split de raster (§8):** el hardware tiene **un solo** par
> `scroll_x`/`scroll_y`, que se reescribe en cada transición de banda. El barrido de
> colisión corre en el VBLANK, **un único instante**, y usa el valor que quedó tras
> dibujar la **última banda** de la pantalla (la INFERIOR si hay split).
>
> Como los sprites pueden estar repartidos entre las tres bandas, y cada banda
> tiene su propio scroll, **no hay un único scroll correcto para todos**. Resultado:
> con split activo, solo los sprites de la última banda colisionan bien; los de las
> demás lo hacen contra la celda que les correspondería con el scroll de esa última
> banda.
>
> **Recomendación:** no combines `SOLID_HIT` con split de raster. Sin split (scroll
> único) la colisión es exacta.

### 10.2 Marcar una celda sólida

```asm
; Marcar la celda (ROW,COL) como solida (bit 4 del atributo)
    JSR calc_cell
    LDA CUR_LO
    STA $D800
    LDA CUR_HI
    ORA #$40               ; area 01 = atributos
    STA $D801
    LDA #$10               ; bit 4 = SOLIDO
    STA $D802
```

### 10.3 Punto de colisión (COLL_POINT)

- `COLL_POINT`: `bits 2:0 = dx`, `bits 5:3 = dy` (**offset libre 0-7**).
- **Auto-escala (en hardware):** **siempre escribes dx/dy en escala 0-7** (como si el
  sprite fuera 1×). Si el sprite tiene `SCALE2X`, el hardware **escala el punto
  automáticamente**: `dx 0..6 → dx*2` y `dx=7 → 15`. El `7 → 15` (en vez de `14`) es
  para que el valor máximo cubra el **borde exterior** del sprite 2× (que ocupa 16 px,
  índices 0-15). La misma regla aplica a `dy`. Así **no tienes que saber la escala**:
  los mismos valores dan los mismos puntos lógicos.

| Punto | Byte | 1× alcanza (píxel) | 2× alcanza (píxel) |
|-------|------|--------------------|--------------------|
| esquina sup-izq | `$00` | 0 | 0 |
| centro | `$24` | 4 | 8 |
| pie | `$3C` | 7 | 15 |
| cabeza | `$04` | 0 | 0 |
| borde izq | `$20` | 0 | 0 |
| borde der | `$27` | 7 | 15 |

> **En 1×** los índices son **píxeles** dentro del sprite 8×8: `dx=0` es el primer
> píxel (columna 0) y `dx=7` es el **último píxel** (columna 7), no un punto fuera del
> sprite. El rectángulo del sprite ocupa los píxeles 0-7.
>
> **En 2×** el sprite ocupa 16 px (0-15). Por eso `dx=7 → 15` es el **último píxel**
> del sprite ampliado, y los valores intermedios dan posiciones **pares** (`dx*2`).
> Al escribir siempre dx/dy en escala 0-7 obtienes el mismo punto lógico en ambas
> escalas; el hardware hace la conversión.

#### Sin recorte a la pantalla

El punto se calcula en el dominio de la pantalla, se le **suma el scroll** y **después**
se toma la celda, sin comprobar que el punto esté dentro de los 320×240 visibles:

- **Horizontalmente:** la pantalla tiene 40 columnas, pero el mapa tiene 64. Sin
  scroll, un sprite en `X = 316` con `dx = 7` da punto 323 → **celda 40**, fuera de
  pantalla pero válida en el mapa. Si ahí hay algo sólido, el sprite “colisiona” sin
  que se vea nada. Con scroll, el envolvente es el propio mapa (64 columnas).
- **Verticalmente:** el mapa tiene 32 filas y `Y` es de 8 bits, así que la suma
  envuelve módulo 256 en lugar de saturar:

| Sprite | `COLL_POINT` | Punto (pantalla) | `+scroll_y` | Celda |
|--------|--------------|------------------|-------------|-------|
| `Y = 240` | `$3F` (15) | 255 | `255+s` | `(255+s)/8 mod 32` |
| `Y = 255` | `$27` (7) | **6** ← envuelve | `6+s` | fila de `6+s` |

> ⚠️ `255 + 7 = 262`, que en 8 bits es **6**. Esto ocurre **antes** de sumar el
> scroll, así que no lo corrige: un sprite que sale por abajo (punto > 255) puede
> colisionar con una celda de la **fila superior** del mapa. Si un sprite va a salir
> de pantalla, no confíes en su `SOLID_HIT`.

### 10.4 Patrón de uso (varios sprites: deducción en software)

El flag `SOLID_HIT` es **global** (no dice **qué** sprite chocó). Si tienes varios
objetos, cada uno con su posición en RAM, **deduces cuál chocó** comparando su borde
(el que avanza) contra la columna/pared:

```asm
; cada frame, en VBLANK:
;   1) ajustar COLL_POINT segun direccion (borde que avanza)
;   2) LEER SOLID_HIT; si activo, deducir QUE sprite choco comparando su borde
;      con la posicion de la pared, y rebotar SOLO ese.
    LDA $D803
    AND #$20               ; SOLID_HIT
    BEQ no_hay
    ; --- deducir sprite 0 ---
    LDA DIR0
    BNE s0_izq
    LDA X0 : CLC : ADC #7  ; borde derecho
    CMP PARED_X_IZQ        ; ¿llego a la pared?
    BCC s0_no
    LDA DIR0 : EOR #$01 : STA DIR0
s0_no:
    ; (repetir para el sprite 1 con su borde = X+15 si es 2x)
no_hay:
```

> **Regla:** el hardware dice **"alguien chocó"**; el software decide **"quién"**.
> Para 1 solo objeto colisionador, la bandera basta sin deducción.

> **Latencia:** 1 frame. El barrido de colisión se evalúa al **entrar en VBLANK**;
> si el juego mueve el sprite y reescribe el OAM en *el mismo* VBLANK, el `SOLID_HIT`
> que leas corresponde a la posición que tenía el OAM **al final del frame anterior**.
> En la práctica basta con mover, reescribir OAM, leer `SOLID_HIT` y rebotar en el
> mismo VBLANK. Al chocar el sprite puede "pasarse" ~1 px; compénsalo con push-out
> si lo necesitas.

### 10.5 Colisión sprite↔sprite (`SPR_HIT`, `$D821`-`$D824` y `$D826`-`$D827`)

El hardware anota qué sprites se tocan **píxel a píxel**: dos sprites colisionan cuando
un píxel **opaco** (color ≠ 0) de cada uno cae en el mismo punto de la pantalla.

- `$D821`-`$D824` (`SPR_COLL`) es una máscara de 32 bits: el bit *n* = 1 si el sprite
  *n* tocó a otro. `$D821` bit 0 = sprite 0, `$D821` bit 7 = sprite 7, `$D822` bit 0 =
  sprite 8, …, `$D824` bit 7 = sprite 31.
- Los sprites 32-47 (§6.6) siguen en `$D826` (bit 0 = sprite 32 … bit 7 = sprite 39) y
  `$D827` (sprites 40-47). `$D825` es `FADE`: no forma parte de la máscara.
- `STATUS` (`$D803`) bit 3 = `SPR_HIT`: 1 si la máscara no es 0.
- Se acumula durante todo el frame visible y se publica **al empezar el VBLANK**. El
  valor que se lee corresponde al **frame anterior** y se mantiene todo el frame
  siguiente; leer no lo borra.
- La máscara dice *quién* chocó, no *con quién*. Si sólo dos sprites están marcados,
  chocaron entre sí; con más, compara sus cajas en software para emparejarlos.
- En cada píxel cuentan los **dos sprites opacos de menor índice**: si tres se solapan
  en el mismo punto, el de mayor índice no se marca por ese píxel.
- Cuentan los píxeles **dibujados**: sprites fuera de la pantalla o descartados por el
  límite de 16 por línea no colisionan. El bit `PRIO` y el fondo no influyen: un sprite
  oculto detrás del fondo sí colisiona.

```asm
; ¿el sprite 0 (jugador) tocó algo?
    LDA $D803
    AND #$08            ; SPR_HIT
    BEQ nada
    LDA $D821
    AND #$01            ; bit del sprite 0
    BEQ nada
    ; ... el jugador chocó con otro sprite ...
nada:
```

En C (cc65): `vc_spr_hit(n)` devuelve distinto de 0 si el sprite *n* (0-47) tocó a otro.

> Cuando la colisión depende de una caja distinta del dibujo (por ejemplo, una caja más
> pequeña que el sprite), sigue haciéndola en software comparando las posiciones en RAM.

---

## 11. STATUS, VBLANK e IRQ de vídeo

`$D803` (lectura):

| Bit | Nombre | Significado |
|-----|--------|-------------|
| 7 | `VBLANK` | 1 = fuera de la zona visible (seguro escribir VRAM/OAM) |
| 6 | `OVERFLOW` | 1 = la línea llegó a 16 sprites. Se recalcula **en cada línea**; no se limpia al leer |
| 5 | `SOLID_HIT` | 1 = algún sprite tocó un tile sólido este frame. No se limpia al leer |
| 4 | `VIDEO_READY` | 1 = inicialización de VRAM terminada (esperar al arrancar) |
| 3 | `SPR_HIT` | 1 = algún sprite tocó a otro en el frame anterior (§10.5). No se limpia al leer |

> **`OVERFLOW` (detalle):** el hardware dibuja como máximo **16 sprites por línea**; los
> siguientes **se descartan en esa línea**. El flag se pone a 1 **al llegar a 16**, aunque
> no se pierda ninguno, y no indica *cuál* se descartó.

> ⚠️ **Leer `$D803` no limpia `OVERFLOW` ni `SOLID_HIT`:**
> - **`SOLID_HIT`**: se vuelve a evaluar al comenzar cada VBLANK y **se mantiene
>   durante todo el frame**, hasta el siguiente VBLANK.
> - **`OVERFLOW`**: se recalcula **en cada línea**. Leído en VBLANK solo indica
>   si la línea 239 está llena; para otra línea hay que leerlo mientras se dibuja (§B.5).
>
> Por tanto, simplemente revisa el bit que te interesa. Como son varios bits en un
> solo registro, **guarda el byte en RAM una vez por frame** si necesitas consultar
> más de uno.

### 11.1 Esperar VIDEO_READY al arrancar

```asm
wait_ready:
    LDA $D803
    AND #$10
    BEQ wait_ready
```

### 11.2 Sincronizar con el frame (VBLANK)

**Regla de oro:** mueve sprites, escribe OAM y scroll **durante el VBLANK**.

El bucle de espera del VBLANK lee `$D803` repetidamente; como esos flags **no se
limpian al leer**, no se pierden. Aun así, para `SOLID_HIT` recuerda que su valor
corresponde al **barrido de colisión de ese VBLANK** (mira §10.1).

```asm
; una iteración = un frame
frame:
wait_vb:
    LDA $D803
    AND #$80
    BEQ wait_vb            ; espera entrar en VBLANK
    ; ---- aquí actualizas todo (OAM, scroll, paletas) ----
    JSR update_game
wait_vb_end:
    LDA $D803
    AND #$80
    BNE wait_vb_end        ; espera salir del VBLANK
    JMP frame
```

> Escribir el OAM a mitad del frame visible **parte el sprite** (unas líneas con
> el valor viejo y otras con el nuevo). Hazlo siempre en VBLANK.

### 11.3 Setup de vídeo por hardware (`$D816` / `$D817`)

El core puede **limpiar la VRAM por hardware** y dejar la fuente de texto lista,
reusando la misma máquina de inicialización que corre al arrancar. Es útil para
**cambiar de pantalla/escena** sin hacerlo a mano celda por celda desde el CPU.

| Dir | Nombre | R/W | Función |
|-----|--------|-----|---------|
| `$D816` | `SETUP` | W | Escribir **cualquier valor** dispara el setup |
| `$D817` | `SETUP_ST` | R | bit0 = `BUSY`, bit4 = `VIDEO_READY` |
| `$D818` | `FONT_COLOR` | W | Color del trazo de la fuente (0-3). Ver §4.5 |

**Qué hace el setup (todo en hardware, ~120-275 µs):**
1. Limpia el **tilemap** completo (2048 celdas → tile 0).
2. Limpia los **atributos** (2048 celdas → 0).
3. Limpia los **patrones de fondo** (tiles 0-7) y de **sprite** (0-2): escribe
   **ceros**. Aquí se diferencian del arranque, que graba arte de demo (§6.0).
4. **Re-expande la fuente**: vuelve a copiar los glifos desde la ROM de fuente
   a los patrones `$20-$7F`, así el texto sigue disponible tras limpiar.
5. **No toca**: RAM, ROM, **OAM**, patrones de fondo 8-31 y 128-255, todo el banco 1 de tiles (256-511), patrones de sprite
   3-255, paletas, scroll, bandas, ni el estado del CPU.

> ⚠️ **Un SETUP borra el arte de los patrones 0-7 de fondo y 0-2 de sprite.** Si tu
> juego los usa, recárgalos después del setup.

**Mientras el setup corre (`BUSY=1`), las escrituras del CPU a la VRAM/OAM se
IGNORAN** (no pueden corromperlo). El CPU puede seguir escribiendo scroll y
paleta con normalidad, o esperar a que termine.

```asm
; disparar el setup (el CPU no necesita hacer el trabajo)
    LDA #1
    STA $D816

; (opcional) esperar a que termine
wait_setup:
    LDA $D817
    AND #$01          ; bit0 = BUSY
    BNE wait_setup
    ; aquí la pantalla ya está limpia y el texto re-expandido
```

**Especificación para la librería (implementación sugerida):**

| Aspecto | Valor |
|---------|-------|
| Nombre sugerido | `vc_setup()` (dispara) y `vc_setup_busy()` / `vc_wait_setup()` |
| Registro disparo | escritura a `$D816`, **cualquier valor** (usar `$01`) |
| Registro estado | lectura de `$D817`: bit0 = `BUSY`, bit4 = `VIDEO_READY` |
| Duración | **~120-275 µs** (menos de 0.3 ms, ~1% de un frame) |
| Bloqueante | no: el CPU da la orden y sigue; opcionalmente espera a `BUSY=0` |
| Efecto colateral | limpia tilemap, atributos, patrones de fondo 0-7 y de sprite 0-2; re-expande la fuente. **No borra el OAM** |
| No afectado | OAM, RAM, ROM, paletas, scroll, bandas, estado del CPU |
| Durante `BUSY=1` | escrituras del CPU a `$D800/$D801/$D802` y OAM **ignoradas** |

Recomendaciones para la función:
- **`vc_setup()`**: solo hace `STA $D816`. No espera (no bloquea).
- **`vc_setup_wait()`**: dispara y hace polling de `$D817` bit0 hasta que `=0`.
- Tras el setup, el **tilemap queda todo a 0** (tile 0) y los **patrones de
  fuente re-expandidos**; el juego redibuja su contenido con `$D800-$D802`.
- Dispararlo **en VBLANK** evita ver el rasgado de ~1 frame mientras limpia.

> El tile 0 apunta a un patrón en blanco (color 0 = transparente), así que tras
> el setup la pantalla se ve **del color de fondo** (`BG_COLOR`, §4.3). El juego
> dibuja encima lo que necesite.

> **Mejor dispararlo en VBLANK** (o justo antes de un `JSR` de limpieza de
> pantalla): el setup escribe la VRAM mientras corre, y si ocurre a mitad del
> frame visible la imagen puede verse rasgada durante ~1 frame. Es inocuo, pero
> el VBLANK lo evita.

**¿Qué se puede escribir fuera de VBLANK?**

| Registro | ¿Fuera de VBLANK? | Nota |
|----------|-------------------|------|
| `$D800/$D801/$D802` (VRAM, OAM, patrones) | ❌ **No** | Puede "partir" sprites y producir rasgado. Solo en VBLANK |
| `$D804-$D807` (scroll) | ⚠️ Idealmente no | Cambia a mitad de frame = salto de cámara |
| `$D809-$D812` (bandas/raster) | ⚠️ Idealmente no | Igual; normalmente se fijan una vez al arrancar |
| `$D808` (`MAP_STRIDE`) | — | Reservado; no escribir |
| `$D816` (`SETUP`) | ⚠️ Mejor en VBLANK | Limpia la VRAM mientras corre; fuera de VBLANK puede rasgar ~1 frame |
| `$D803` | solo lectura | `VBLANK`/`VIDEO_READY` combinacionales; `SOLID_HIT` del último VBLANK; `OVERFLOW` de la línea (§B.5) |

### 11.4 IRQ de vídeo (`$D81E`-`$D820`)

El vídeo puede interrumpir al CPU (línea `IRQ` del 6502) al empezar el VBLANK o al
empezar una línea concreta. Sirve para sincronizar el juego sin esperar en bucle y para
cambiar registros (paleta, scroll) en una línea exacta.

| Dir | Nombre | R/W | Descripción |
|-----|--------|-----|-------------|
| `$D81E` | `IRQ_CTRL` | W | bit 0 = IRQ de VBLANK activa, bit 1 = IRQ de línea activa |
| `$D81F` | `IRQ_LINE` | W | Línea lógica (0-239) de la IRQ de línea. De 240 a 255 no dispara nunca |
| `$D820` | `IRQ_STAT` | R | Pendientes: bit 0 = VBLANK, bit 1 = línea |
| `$D820` | `IRQ_STAT` | W | Escribir 1 en un bit lo borra (los bits a 0 no se tocan) |

- **VBLANK** se marca al empezar la línea física 480, en el mismo momento en que
  `STATUS` bit 7 pasa a 1. **Línea N** se marca al empezar la línea lógica *N* (la
  física 2*N*), justo cuando se empieza a dibujar.
- Los bits de `IRQ_STAT` se marcan **siempre**, estén activos o no. `IRQ_CTRL` sólo
  decide si piden interrupción. Por eso, antes de activar una fuente, borra su bit
  pendiente o saltará enseguida con un evento viejo.
- La IRQ es por **nivel**: mientras haya un bit pendiente y activo, la línea `IRQ` sigue
  baja. La rutina **debe borrarlo** escribiendo en `$D820`, o el CPU volverá a entrar
  en cuanto ejecute `RTI`.
- **Latencia:** entre el comienzo de la línea y la primera instrucción de la rutina pasan
  unos 15-20 ciclos de CPU (terminar la instrucción en curso, entrar en la IRQ y el
  `JMP` del monitor), más lo que tarde la rutina en guardar registros. Una línea
  lógica dura 214 ciclos de CPU, así que un cambio de scroll o paleta hecho en la IRQ de
  la línea *N* aparece a mitad de la línea *N*. Para que afecte a la línea *N* entera, pide
  la IRQ en la *N - 1*.
- Tras el reset de la placa, `IRQ_CTRL` = 0, `IRQ_LINE` = `$FF` y no hay nada pendiente.

**El vector.** El 6502 salta a la dirección de `$FFFE`, que está en ROM. El monitor
(v3.6.0 y posteriores) la reenvía con `JMP ($077E)`: el programa instala su rutina
escribiendo su dirección en `$077E`/`$077F` con las interrupciones desactivadas. El
valor por defecto apunta a un `RTI`.

Cuando un programa vuelve al monitor, éste hace `SEI`, restaura el vector, escribe
`IRQ_CTRL` = 0 y borra los pendientes. Un programa que termina con `RTS` no tiene que
deshacer nada.

```asm
IRQ_VEC  = $077E
IRQ_CTRL = $D81E
IRQ_STAT = $D820

instalar:
    SEI
    LDA #<irq    : STA IRQ_VEC
    LDA #>irq    : STA IRQ_VEC+1
    LDA #$03     : STA IRQ_STAT     ; borra lo que estuviera pendiente
    LDA #$01     : STA IRQ_CTRL     ; IRQ de VBLANK
    CLI
    RTS

irq:
    PHA
    LDA IRQ_STAT
    AND #$01
    BEQ @otra                       ; no es del vídeo: otra fuente (UART, timer...)
    STA IRQ_STAT                    ; borrar el pendiente
    INC frames                      ; contador de frames
@otra:
    PLA
    RTI
```

Para esperar al siguiente frame sin leer `STATUS` en bucle:

```asm
esperar_frame:
    LDA frames
@l: CMP frames
    BEQ @l
    RTS
```

> La rutina ve el **registro P** guardado y vuelve con `RTI`. Si usa X o Y, debe
> guardarlos también. Si usa la unidad matemática (§2.7), debe guardar sus registros.

En C (cc65), la librería trae `vc_irq_install()`, `vc_wait_frame()`, `vc_irq_line(n, hook)`
y `vc_irq_remove()`, y el contador `vc_frames`.

---

## 12. Recetas completas

### 12.1 Dibujar un fondo de un color (lleno)

> ⚠️ **`$D802` NO auto-incrementa.** Cada escritura a `$D802` usa la
dirección que haya en `$D800`/`$D801`. Para recorrer varias celdas hay que
**reescribir `$D800`/`$D801` antes de cada `$D802`**, o usar `$D82F`, que avanza solo
(core de la Fase 27, §2.4b).

```asm
; Rellena las 64*32=2048 celdas del mapa con el tile TILE
;   CUR_LO/CUR_HI = celda actual (0..2047)
    LDA #0 : STA CUR_LO : STA CUR_HI
    LDY #8                 ; 8 bloques de 256 celdas = 2048
blk:
    LDX #0
inner:
    LDA CUR_LO : STA $D800
    LDA CUR_HI : STA $D801   ; area 00 -> tilemap
    LDA #TILE  : STA $D802   ; dato (dispara la escritura)
    INC CUR_LO
    BNE inner_n
    INC CUR_HI
inner_n:
    DEX
    BNE inner
    DEY
    BNE blk
```

> **Nota de rendimiento:** el acceso a la memoria de vídeo es secuencial (un dato
> por escritura, sin auto-incremento). Si necesitas velocidad, mantén los búferes en
> RAM y vuelca solo lo que cambie cada frame.

> **Estado inicial del vídeo:** tras `VIDEO_READY`, la memoria de vídeo ya viene
> inicializada: **tilemap = `$20` (espacio)**, **atributos = 0**, los primeros
> patrones en blanco y la **fuente ya cargada** en `$20`-`$7F`. Escribir tu propio
> mundo desde cero es posible, pero recuerda que **`$20`-`$7F` contiene la fuente**
> (no la sobrescribas si usas texto).

### 12.2 Sprite que se mueve y rebota en los bordes

```asm
; en VBLANK: mover X, rebotar en 0 y 312
    LDA SPDIR
    BNE .left
    INC SPX
    LDA SPX
    CMP #232
    BCC .wr
    LDA #1
    STA SPDIR
    JMP .wr
.left:
    DEC SPX
    LDA SPX
    CMP #8
    BCS .wr
    LDA #0
    STA SPDIR
.wr:
    LDX #0                 ; sprite 0
    LDA SPX
    LDY #0                 ; campo X
    JSR oam_put
```

### 12.3 Un objeto 16×16 (4 sprites) a 1×

```asm
; cuadrantes A=0,B=1,C=2,D=3; posicion base (BX,BY)
;  A (BX, BY)     B (BX+8, BY)
;  C (BX, BY+8)   D (BX+8, BY+8)
    ; sprite 0 = A
    ... oam_put(sprites 0..3, X=BX/BX+8, Y=BY/BY+8, TILE=0..3, FLAGS=paleta)
```

### 12.4 Un objeto 16×16 a 2× (32×32)

Igual que 12.3 pero cada sprite con `FLAGS |= $10` (SCALE2X) y **paso +16** entre
cuadrantes (no +8).

### 12.5 Escribir texto

Ver la **sección 9** para la librería de consola completa (`put_xy`, `put_char`,
`put_str`, `clear_screen`, scroll). Resumen mínimo:

```asm
; Imprime "HOLA" en la fila CY, col CX (tile = ASCII)
    LDX #0
txt_loop:
    LDA msg,X
    BEQ txt_done
    JSR put_char           ; usa CX/CY; ver §9.4
    INX
    JMP txt_loop
txt_done:
    RTS
msg:
    .byte "HOLA", 0
```

### 12.6 Limpiar la pantalla / cambiar de escena (setup por hardware)

En vez de recorrer 2048 celdas escribiendo `$D802` (lento, ~ms), pedí el setup al
hardware: limpia toda la VRAM y re-expande la fuente en **~120-275 µs**.

```asm
; cambiar de escena: limpiar pantalla y dejar el texto disponible
    ; --- mejor hacerlo en VBLANK ---
wait_vb:
    LDA $D803
    AND #$80
    BEQ wait_vb            ; espera entrar en VBLANK

    LDA #1
    STA $D816              ; dispara el setup

    ; (opcional) esperar a que termine (no hace falta: ~0.1 ms)
wait_setup:
    LDA $D817
    AND #$01               ; bit0 = BUSY
    BNE wait_setup

    ; la pantalla ahora está limpia (color de fondo);
    ; redibuja tu escena con put_cell / put_char normalmente
```

> Tras el setup, el **tilemap queda todo a 0** y los **patrones de fuente**
> re-expandidos. Si querías texto, vuelve a escribirlo (los glifos ya están).

---

## 13. Limitaciones y buenas prácticas

| Limitación | Valor | Nota |
|------------|-------|------|
| Sprites | 32 en OAM | Más requeriría otro hardware |
| Coordenada X | **9 bits (0-511)** | bit 8 en FLAGS(2) → cubre toda la pantalla |
| Coordenada Y | 8 bits (0-255) | pantalla 240 → sobra |
| Sprites por línea | **16** | Al llegar a 16 → `OVERFLOW`; del 17.º en adelante se pierden. **Límite de este bitstream** (ver nota abajo) |
| Sprites (patrones) | **256** (0..255) | 8×8, 2bpp; el campo TILE usa 8 bits (§6.0). **Todos utilizables**; 0-2 traen arte de demo |
| Patrones de fondo | 512 (2 bancos) | la fuente ocupa `$20`-`$7F` del banco 0 |
| Paletas de fondo / sprite | 8 / 8 | cada una de 4 colores; **escribibles** por el CPU (§4.4) |
| Colores en pantalla | hasta 64 | 32 de fondo (8 paletas × 4) + 32 de sprite (8 × 4) |
| Mapa | 64×32 | scroll con envoltura |
| Framebuffer | **no hay** | los píxeles se generan al vuelo |
| `SCALE2X` | **duplica píxeles** | 8×8 → 16×16 con un **único** patrón (no compone 4). Ver nota abajo |
| Colisión sprite↔sprite | **no hay** | hacer por software (comparar X/Y) |
| Colisión sprite↔tile | flag **global** | no dice qué sprite; deducir por software |
| COLL_POINT | dx, dy **0-7** | auto-escala a 0-15 si el sprite es 2× |
| Colisión y scroll | usa el scroll de la **última banda** dibujada | con split de raster solo acierta en esa banda; no mezclar con `SOLID_HIT` (§10.1) |
| Rotación de sprites | **no hay** | usar sprites pre-rotados |
| Setup de VRAM (`$D816`) | limpia + re-expande fuente | ~120-275 µs; durante `BUSY` se ignoran escrituras CPU a VRAM/OAM |
| Overscan del monitor | variable | las filas 0 y 29 pueden recortarse según el monitor |

> **Sobre los 16 sprites por línea:** es el **límite de este bitstream** (`NSL = 16` en
> `video_core.vhd`). Antes fue 8 y luego 12. Los programas escritos para 12 funcionan igual,
> salvo que ahora se ven los sprites 13.º a 16.º y `OVERFLOW` se activa a los 16.

> **Sobre los 256 patrones de sprite:** el banco ha crecido de 64 a 128 y luego a 256
> (TILE de 8 bits). La API no cambia: mismos registros y misma fórmula
> `patron*8 + fila`, con los bits altos de la dirección en los bits 2:0 de `$D801`.
> Único cambio de comportamiento: con el banco de 128, un TILE 128..255 se plegaba sobre
> 0..127 (y escribir con el bit 2 de `$D801` a 1 sobrescribía 0..127); ahora son
> patrones distintos.

> **Sobre los patrones de sprite 0-2:** el arranque del core los **graba con arte de
> demo** (cara, rombo y X), así que **no** están a cero. No están reservados: **los
> 256 patrones (0-255) son utilizables**; solo hay que **sobrescribir 0-2** con el propio
> arte si se quieren usar. Las escrituras se ignoran mientras `init_done='0'`, así que
> hay que esperar `VIDEO_READY` (bit 4 de `$D803`). Lo mismo aplica a los **tiles de
> fondo 0-7**, que también vienen con texturas de demo.
> Ver §6.0.

> **Sobre `SCALE2X`:** es **duplicación de píxeles**, no composición. Un sprite
> con el bit 4 de FLAGS activo se dibuja a **16×16** leyendo **un único patrón**
> (cada fila y cada columna se repite). **No** lee `patron+1`, `+2` ni `+3`: no
> hay "sprites grandes" de 4 cuadrantes en hardware. Para un personaje de 16×16
> real (4 patrones distintos) hay que usar **4 sprites** de 8×8, que además
> admite cualquier tamaño por composición.

**Buenas prácticas:**

1. **Actualiza todo en VBLANK** (OAM, scroll, paletas). Nunca a mitad del frame.
2. **Rellena el mundo** completo (64×32) antes de hacer scroll.
3. **Espera VIDEO_READY** al arrancar antes de tocar la VRAM.
4. **No superes 16 sprites por línea**.
5. **Colisión de juego = software**: guarda X/Y de los objetos y compáralas.
6. **HUD arriba:** reserva la fila 0 del tilemap (margen) y usa las filas 1+.
7. **No uses las filas 0 ni 29 para información crítica:** dependiendo del monitor
   pueden quedar fuera de pantalla (overscan). Mantén el contenido entre las filas
   **1 y 28**.
8. **Personajes grandes:** usa varios sprites (16×16 = 4) o tiles (para muchos).
9. **Muchos objetos en pantalla** (Space Invaders, etc.): usa **tiles** en el
   tilemap, no sprites.

---

## 14. Esqueleto de juego

```asm
; ============================================
; Plantilla de juego minimo
; ============================================
    .setcpu "6502"

VID_LO = $D800
VID_HI = $D801
VID_DT = $D802
VID_ST = $D803

; --- zero page ---
CUR_LO = $10
CUR_HI = $11
SPX    = $12
SPY    = $13
DIR    = $14

    .segment "CODE"
    .org $8000

reset:
    SEI
    CLD
    LDX #$FF
    TXS

    ; 1) esperar VIDEO_READY
wr:
    LDA VID_ST
    AND #$10
    BEQ wr

    ; 2) inicializar: tiles, tilemap, atributos, sprites, bandas

    ; 3) bucle principal (1 iteracion = 1 frame)
main:
wvb:
    LDA VID_ST
    AND #$80
    BEQ wvb                ; entrar en VBLANK
    JSR update             ; mover objetos, escribir OAM, scroll
wvbe:
    LDA VID_ST
    AND #$80
    BNE wvbe               ; salir de VBLANK
    JMP main

; --- actualizacion por frame ---
update:
    ; mover jugador (leer joy/teclado), mover balas, colisiones,
    ; animar tiles, actualizar HUD, scroll
    RTS

    .org $BFFA
    .word $8000
    .word reset
    .word $8000
```

---

## Apéndice A — Chuletas de referencia

### A.1 Áreas de `$D801`

| `$D801` | Escribe en |
|---------|-----------|
| `$00` | tilemap |
| `$40` | atributos |
| `$80` | patrón fondo plano 0 |
| `$A0` | patrón fondo plano 1 |
| `$C0` | OAM |
| `$C8` | patrón sprite plano 0 |
| `$E8` | patrón sprite plano 1 |

(`$C8`/`$E8` = `$C0`/`$E0` con bit 3 = 1; la dirección alta del patrón va en bits 2:0.)

### A.2 Bits del atributo del fondo y FLAGS del sprite

**Atributo del fondo** (un byte por celda, área `01`):

```
bit7 PRIO | bit6 FLIP_Y | bit5 FLIP_X | bit4 SOLIDO | bit3 BANK1 (tiles 256-511) | bits2:0 PALETA (0-7)
```

**FLAGS del sprite** (byte +3 del OAM):

```
bit7 FLIP_Y | bit6 FLIP_X | bit5 PRIO | bit4 SCALE2X | bit3 PALETA(2) | bit2 X_bit8 | bits1:0 PALETA(1:0)
```

### A.3 Índice de color

```
indice = (paleta << 2) | color           (paleta 0-3, color 0-3 -> 0-15)
```

### A.4 Fórmulas útiles

```
celda      = y_tile*64 + x_tile          (tilemap/atributo)
$D800      = celda & $FF
$D801      = area | ((celda >> 8) & $07)
dir_patron = tile*8 + fila               (patrón de fondo)
dir_spr    = patron*8 + fila             (patrón de sprite)
byte_oam   = sprite*5 + campo            (campo 0..4)
```

### A.5 Registros sueltos

| Dir | R/W | Uso |
|-----|-----|-----|
| `$D803` | R | STATUS del vídeo: VBLANK(7), OVERFLOW(6), SOLID_HIT(5), VIDEO_READY(4), SPR_HIT(3) |
| `$D813/$D814/$D815` | W | Paleta (PTR / LO / HI); HI escribe y `PTR++` (satura en 31). Entrada 15 = `BG_COLOR` |
| `$D816` | W | **Setup de VRAM** (escribir cualquier valor lo dispara) |
| `$D817` | R | Estado del setup: BUSY(0), VIDEO_READY(4) |
| `$D81E` | W | IRQ_CTRL: VBLANK(0), LÍNEA(1) |
| `$D81F` | W | IRQ_LINE: línea lógica de la IRQ de línea |
| `$D820` | R/W | IRQ_STAT: pendientes; escribir 1 borra |
| `$D821-$D824` | R | SPR_COLL: máscara de colisión sprite↔sprite (sprites 0-31) |
| `$D826-$D827` | R | SPR_COLL2: lo mismo, sprites 32-47 (§6.6) |
| `$D900-$D9EF` | R/W | OAM sombra, 48 sprites × 5 bytes (§6.5, §6.6) |
| `$C050-$C05C` | R/W | Multiplicador/divisor (§2.7) |
| `$C060-$C067` | R/W | Bancos de PSRAM: ventana (`$C060/1`), puntero (`$C063-5`), datos (`$C066/7`) (§2.8) |
| `$E000-$EFFF` | R/W | Ventana de 4 KB a la PSRAM (§2.8) |
| `$D825` | W | FADE: nivel 0-15 (bits 3:0), a blanco (bit 4) (§4.6) |

---

## Apéndice B — Especificación para el emulador

Comportamiento **exacto** del vídeo a partir de la versión 3.0 de este manual. Si algo
del resto del manual pareciera contradecir este apéndice, manda el apéndice.

> **Validación:** el modelo de §B.4 y las reglas de `OVERFLOW` y `SOLID_HIT` de §B.5 se
> compararon con la simulación del VHDL en 4 escenas estáticas aleatorias (32 sprites,
> escalas, flips, `PRIO`, scroll, 3 bandas y hasta 12 sprites por línea):
> **0 diferencias** en 345.600 píxeles por escena. `OVERFLOW` se comprobó en mitad de
> cada línea. No cubre escrituras a mitad de frame; §B.2 y §B.3 salen de leer el VHDL.

### B.1 Qué cambia respecto a versiones anteriores

| Cambio | Antes | Ahora | Qué tocar en el emulador |
|---|---|---|---|
| Sprites por línea | 8 | **12** | Límite del evaluador |
| Solape de sprites | Ganaba el de menor índice aunque su píxel fuese transparente | Gana el **opaco** de menor índice | Seguir buscando si el píxel es color 0 |
| `OVERFLOW` (`$D803` bit 6) | Se activaba a los 8 | Se activa a los **12** | Umbral; momento exacto en §B.5 |
| Pulsadores `$C005` | No existían | bit0 = BTN_A, bit1 = BTN_B, **0 = pulsado** | Ver §2.6 |
| RAM | `$0000-$3FFF` (16 KB); `$4000-$7FFF` sin usar | **`$0000-$7FFF` (32 KB)** lectura/escritura | Ampliar la RAM; ver §B.7 |
| SPI `$C040-$C047` | IP de Gowin | Módulo propio, **mismo comportamiento** | Nada; detalle en §B.8 |
| IRQ de vídeo `$D81E-$D820` | No existía | VBLANK y línea, por nivel | Ver §B.9 (manual 3.3) |
| Colisión sprite↔sprite | No existía | `$D821-$D824` y `STATUS` bit 3 | Ver §B.9 (manual 3.3) |
| Multiplicador/divisor `$C050-$C05F` | No existía | 16×16 y 16/16, con o sin signo | Ver §B.9 (manual 3.3) |
| Fundido `$D825` | No existía | A negro o a blanco, 16 niveles | Ver §B.10 (manual 3.4) |
| Bancos de PSRAM `$C060-$C06F`, `$E000-$EFFF` | No existían (`$E000` leía basura) | 4 MB por ventana y puerto | Ver §B.11 (manual 3.5) |
| Sprites | 32 | **48** (los 32-47 en `$D9A0-$D9EF`, puerto 160-239, colisión `$D826-$D827`) | Ver §B.12 (manual 3.6) |
| Lectura de la VRAM y auto-incremento | `$D802` solo escritura | `$D802` se lee; `$D82E` paso, `$D82F` avanza | Ver §B.13 (manual 3.7) |
| Franjas en la tabla por línea | una línea por `LS_HI` | `LS_COUNT` (`$D828`): N líneas por `LS_HI` | Ver §B.14 (manual 3.8) |

**No cambian:** direcciones y formato de registros, OAM, patrones, tilemap, atributos,
paletas, scroll, bandas, `SOLID_HIT`, `SETUP`, fuente y tiempos de vídeo.

La salida HDMI (audio, sincronismos) tampoco cambia nada para el programa: los tiempos de
`VBLANK` y de línea son los mismos.

La optimización interna (OAM y line buffer en otro tipo de memoria) **no es visible**
para el programa: no hay nada que emular.

### B.2 Tiempos

| Magnitud | Valor |
|---|---|
| Reloj de píxel / CPU | 27 MHz / 3,375 MHz → **8 píxeles físicos por ciclo de CPU** |
| Línea | 858 píxeles físicos (720 visibles) = 107,25 ciclos de CPU |
| Frame | 525 líneas (480 visibles) = 450.450 píxeles = **56.306,25 ciclos de CPU** (59,94 Hz) |
| `VBLANK` | líneas físicas 480-524 = 4.826,25 ciclos de CPU |
| Píxel lógico | 2×2 físicos; márgenes izquierdo y derecho de 40 px físicos |
| Init / `SETUP` | 4.956 píxeles ≈ 184 µs ≈ **620 ciclos de CPU** |

### B.3 Memoria y estado inicial

- **Dirección de VRAM** = `($D801 & 7) << 8 | $D800`. `$D802` no la cambia; `$D82F` sí
  (§B.13).
- **OAM:** solo cuentan los 8 bits bajos de la dirección (`$C0`-`$C7` equivalen).
  Direcciones **≥ 240: se ignoran** (≥ 160 con el core de 32 sprites). El CPU no puede
  leer el OAM por el puerto; la VRAM sí desde la Fase 27 (§B.13).
- **OAM, bits ignorados:** `TILE` bits 7:6, `FLAGS` bit 3, `COLL_POINT` bits 7:6.
- **Patrones** (fondo 2048 palabras, sprite 512): escribir el plano 0 solo guarda el byte
  en un registro temporal; escribir el plano 1 graba la **palabra completa** en la
  dirección vigente en ese momento. Hay **un temporal para fondo y otro para sprite**.
- Mientras `BUSY=1` / `VIDEO_READY=0` se ignoran las escrituras a VRAM, OAM y patrones.
  Paleta y registros de scroll/bandas sí se aceptan.

| Estado | Al configurar la FPGA | Tras el botón de reset | Tras `SETUP` (`$D816`) |
|---|---|---|---|
| Tilemap | `$20` | `$20` | **0** |
| Atributos | 0 | 0 | 0 |
| Patrones de fondo 0-7 | arte de demo | arte de demo | **0** |
| Patrones de fondo `$20`-`$7F` | fuente | fuente | fuente |
| Resto de patrones de fondo (y todo el banco 1) | 0 | **se conservan** | **se conservan** |
| Patrones de sprite 0-2 | arte de demo | arte de demo | **0** |
| Patrones de sprite 3-255 | 0 | **se conservan** | **se conservan** |
| OAM, sprites 0-31 | 0 (32 sprites en 0,0) | **se conserva** | **se conserva** |
| OAM, sprites 32-47 | `Y = $FF` (ocultos) | `Y = $FF` | `Y = $FF` |
| Paletas y `FONT_COLOR` | por defecto | **se conservan** | **se conservan** |
| Scroll y bandas | 0 / `$FF` | 0 / `$FF` | se conservan |

### B.4 Modelo de referencia (JavaScript)

`spr[]` (256×8) y `pat[]` (512×8: el banco 1 empieza en 2048) son palabras de 16 bits:
plano 0 en el byte bajo, plano 1 en el alto.
`bgp[0..31]` = fondo y `spp[0..31]` = sprite (índice `paleta*4 + color`, paleta 0-7), en
RGB444. Con `PAL_PTR`: `bgp[i]` es la entrada `i` (i < 16) o `16 + i` (i ≥ 16), y
`spp[i]` es la `16 + i` (i < 16) o `32 + i` (i ≥ 16). `BG_COLOR = bgp[15]`.
`LSX[0..255]`, `LSY[0..255]` = tablas de scroll por línea y `LS_CTRL` = `$D819` (§8.3).
La OAM sombra (§6.5) no cambia el modelo: al empezar el VBLANK (`v = 480`, antes del
barrido de colisión) deja la OAM igual que 160 escrituras del CPU (240 si el programa
escribió en `$D9A0-$D9EF`, §B.12).

```js
// Evaluador: se ejecuta al empezar cada linea FISICA. y = linea logica 0..239.
function slots(y) {
  const r = [];
  for (let n = 0; n < 48 && r.length < 16; n++) {      // orden de OAM; los demas se pierden
    const o = oam.subarray(n*5, n*5+5), f = o[3], big = f >> 4 & 1;
    const dy = y - o[1];                               // sin envoltura vertical
    if (dy < 0 || dy >= (big ? 16 : 8)) continue;      // X NO influye: fuera de pantalla tambien cuenta
    let row = big ? dy >> 1 : dy;
    if (f & 0x80) row = 7 - row;                       // FLIP_Y
    r.push({ x: o[0] | (f & 4) << 6,                   // X de 9 bits
             big, fx: f >> 6 & 1, prio: f >> 5 & 1, pal: (f >> 1 & 4) | (f & 3),
             w: spr[o[2] * 8 + row] });
  }
  return r;
}

// Primer sprite OPACO que cubre x (0..319). Si el pixel es color 0, sigue buscando.
function sprPix(sl, x) {
  for (const s of sl) {
    let d = x - s.x;                                   // sin envoltura horizontal
    if (d < 0 || d >= (s.big ? 16 : 8)) continue;
    if (s.big) d >>= 1;
    if (s.fx) d = 7 - d;                               // FLIP_X
    const c = (s.w >> (15 - d) & 1) << 1 | (s.w >> (7 - d) & 1);
    if (c) return { color: spp[s.pal*4 + c], prio: s.prio };
  }
  return null;
}

// Frame completo, en pixeles fisicos (v = 0..479, h = 0..719).
let band = R0 == 0xFF ? 1 : 0;                         // R0=$D809  R1=$D80E
for (let v = 0; v < 480; v++) {
  const y = v >> 1, [bx, by] = [TOP, MID, BOT][band];   // TOP=$D80A.. MID=$D804.. BOT=$D80F..
  const scx = LS_CTRL & 1 ? LSX[y] : bx;             // tabla por linea ($D819-$D81C):
  const scy = LS_CTRL & 2 ? LSY[y] : by;             //   gana a la banda en su eje
  const sl = slots(y);
  for (let h = 0; h < 720; h++) {
    let c = bgp[15];                                   // BG_COLOR (y margenes)
    if (h >= 40 && h < 680) {
      const x = (h >> 1) - 20;
      const wx = (x + scx) & 2047, wy = (y + scy) & 2047;
      const cell = (wy >> 3 & 31) * 64 + (wx >> 3 & 63), a = attr[cell];
      const row = a & 0x40 ? 7 - (wy & 7) : wy & 7;    // FLIP_Y de la celda
      const w = pat[((a & 8) << 8 | tile[cell] * 8) + row], b = a & 0x20 ? 7 - (wx & 7) : wx & 7;  // FLIP_X
      const bc = (w >> (15 - b) & 1) << 1 | (w >> (7 - b) & 1);
      const s = sprPix(sl, x);
      if (bc && (a & 0x80)) c = bgp[(a & 7)*4 + bc];   // PRIO de celda: tapa al sprite
      else if (s && !s.prio) c = s.color;              // sprite delante
      else if (bc)      c = bgp[(a & 7)*4 + bc];
      else if (s)       c = s.color;                   // PRIO=1: en los huecos del fondo
    }
    pixel(v, h, c);
  }
  // Como mucho una transicion por linea fisica, al terminarla:
  if (band == 0 && R0 != 0xFF && y >= R0) band = 1;
  else if (band == 1 && R1 != 0xFF && y >= R1) band = 2;
}
```

Detalles que se suelen pasar por alto:

- **`PRIO`:** se aplica el del sprite **elegido**. Uno opaco de índice bajo con `PRIO=1`
  oculta a los de índice mayor aunque a él lo tape el fondo.
- **Un sprite sin ningún píxel opaco, o fuera de pantalla en X, ocupa hueco.**
- **Bandas:** la transición ocurre al acabar la **primera** línea física de la línea
  lógica `R`; la segunda línea física de `R` ya usa la banda nueva.
- **Cuándo se leen los datos:** posición, flags, fila y máscara de opacidad del sprite,
  al final de la línea física **anterior** (píxeles físicos 685-732, en el margen
  derecho; hasta el manual 3.5, en los primeros 34 píxeles de la propia línea). Los
  **colores** del patrón y las paletas, al dibujar. Para emular a nivel de línea basta
  con leerlo todo al empezarla.
- **Scroll:** el de la primera banda se captura al final del frame; el de las otras, en
  su transición.

### B.5 `STATUS` (`$D803`)

Leer **no limpia nada**. Bits 2:0 = 0.

| Bit | Regla exacta |
|---|---|
| 7 `VBLANK` | 1 en las líneas físicas 480-524 |
| 6 `OVERFLOW` | `lleno(v)` a mitad de la línea física `v`, con `lleno(v)` = 16 sprites o más en esa línea; en el margen derecho se suma `lleno(v+1)` |
| 5 `SOLID_HIT` | Se pone a 0 al empezar la línea 480, se recalcula en ~97 píxeles físicos como mucho (12 ciclos de CPU; ~65 con el core de 32 sprites) y se mantiene hasta el siguiente `VBLANK` |
| 4 `VIDEO_READY` | 0 durante init y `SETUP` |
| 3 `SPR_HIT` | Máscara `SPR_COLL` ≠ 0; cambia al empezar la línea 480 (§B.9) |

**`OVERFLOW` en detalle:**

- Se activa con **16 exactos**, aunque no se pierda ninguno.
- El evaluador llena el line buffer de la línea `v` al final de la línea física `v-1`
  (píxeles 685-732). Al empezar la línea `v` el bit pasa a `lleno(v)`, y en el margen
  derecho de `v` se pone también a 1 si la línea `v+1` llega a 16 (manual 3.6; hasta
  el 3.5 era `lleno(v) OR lleno(v-1)`, con el arrastre a la línea siguiente).
- El evaluador **no se detiene en `VBLANK`**: en las líneas 480-524 repite `y = 239`. Por
  tanto, leído en `VBLANK` indica **solo** si la línea 239 está llena (con el OAM de ese
  momento), no si hubo exceso en el frame.

**`SOLID_HIT`** (con el OAM y el scroll vigentes al empezar la línea 480):

```js
let hit = 0;
const [scx, scy] = [TOP, MID, BOT][band];              // ultima banda alcanzada
for (let n = 0; n < 48; n++) {                         // 0-31 sin filtrar por Y
  const o = oam.subarray(n*5, n*5+5), X = o[0] | (o[3] & 4) << 6;
  if (n >= 32 && o[1] >= 240) continue;                // 32-47 solo en pantalla
  let dx = o[4] & 7, dy = o[4] >> 3 & 7;
  if (o[3] & 0x10) { dx = dx == 7 ? 15 : dx*2; dy = dy == 7 ? 15 : dy*2; }
  const px = (((X + dx) & 511) + scx) & 2047;
  const py = (((o[1] + dy) & 255) + scy) & 2047;       // Y envuelve a 8 bits
  if (attr[(py >> 3 & 31)*64 + (px >> 3 & 63)] & 0x10) hit = 1;
}
```

### B.6 Casos de prueba

Salvo que se diga otra cosa: sprites 1× opacos, `PRIO=0`, y los no usados en `Y=248`.

| # | Escena | Resultado |
|---|---|---|
| 1 | Sprites 0-16 con la misma Y, sin solaparse | Se ven los índices 0-15; el 16 no |
| 2 | Ídem, con el sprite 0 a `Y=248` | Se ven del 1 al 16 (el 0 no ocupa hueco) |
| 3 | Ídem, con el sprite 0 en X=400 | Se ven del 1 al 15; el 0 ocupa hueco fuera de pantalla |
| 4 | Sprite 0 con píxel color 0 sobre sprite 1 opaco | Se ve el sprite 1 |
| 5 | Sprite 0 opaco `PRIO=1` sobre sprite 1 opaco `PRIO=0`, con fondo opaco | Se ve el **fondo** |
| 6 | Igual que 5, con fondo color 0 | Se ve el **sprite 0** |
| 7 | 15 sprites en una línea | `OVERFLOW` = 0 |
| 8 | 16 sprites en una línea | `OVERFLOW` = 1 a mitad de esas líneas (y en el margen derecho de la anterior); se dibujan todos |
| 9 | 16 sprites en y=100, ninguno en y=239; leer en `VBLANK` pasada la línea 480 | `OVERFLOW` = 0 |
| 10 | Sprite 2× en X=312 | Se ven 8 columnas; no reaparece por la izquierda |
| 11 | Sprite en X=511 | No se ve (no equivale a X=-1) |

**Programa de prueba:** [src/asm/demo_spr12.asm](../src/asm/demo_spr12.asm) (carga y
ejecución en `$0800`), verificado en la placa. Arriba deben verse `1`-`9`, `A`, `B`, `C`
a 2× y **no** la `D`; abajo, 12 sprites en movimiento sin cortes.

### B.7 RAM

| Dirección | Tamaño | Contenido |
|---|---|---|
| `$0000-$07FF` | 2 KB | RAM (página cero, pila y memoria libre) |
| `$0800-$7FFF` | 30 KB | RAM |

- Para el programa es **un solo bloque de 32 KB**: los mismos ciclos por instrucción en
  toda la zona, sin wait-states ni diferencias por dirección. Se puede ejecutar código en
  cualquier parte.
- El monitor (v3.0.0 y posteriores) usa `$0200-$07FF` (variables y, en `$0780-$07FF`, su pila;
  desde la v3.6.0, `$077E-$077F` es el vector de IRQ, §11.4; desde la v3.6.1 también
  pone el fundido a 0 al volver de un programa, desde la v3.7.0 los bancos de PSRAM
  al banco 8 y el puntero a 0, desde la v3.8.0 oculta los sprites 32-47, y desde la
  v3.9.0 usa `$0770-$0777` para las variables de vídeo de la ROM API): los
  programas disponen de `$0800-$7FFF` seguido. Es una convención del monitor, no del
  hardware. Hasta la v2.8.0 la pila estaba en `$3E00-$3FFF`.
- Al configurar la FPGA (o encender) vale **0**. El botón de reset **no la borra**.

### B.8 SPI (`$C040-$C047`)

Comprobado contra el modelo del IP de Gowin, sin diferencias.

| Dirección | Lectura | Escritura |
|---|---|---|
| `$C040` | RX; leerlo borra `RRDY` | — |
| `$C041` | último TX | TX: encola un byte y arranca |
| `$C042` | STATUS | se ignora |
| `$C043` | 4 bits guardados (bits 7:4 = 0) | guarda bits 3:0, **sin efecto** |
| `$C044` | máscara de CS (4 bits) | máscara de CS |
| `$C045` | bit0 = CS activo | bit0 = activa los CS de la máscara |
| `$C046-$C047` | 0 | se ignora |

STATUS: `E`(7) = `ROE` o `TOE` | `RRDY`(6) | `TRDY`(5) | `TMT`(4) | `TOE`(3) | `ROE`(2).

- Modo 0, MSB primero, SCK = 3,375 MHz: un byte son 8 ciclos de CPU de SCK; de la
  escritura de TX a `RRDY` pasan unos 11 ciclos de CPU.
- Cola de 1 byte: escribir TX con `TRDY = 0` reemplaza el byte en espera y pone `TOE`.
- Si llega un byte con `RRDY = 1`, se sobrescribe RX y se pone `ROE`.
- `ROE` y `TOE` **no se borran hasta el reset**. El SPI **nunca genera IRQ**.

### B.9 IRQ de vídeo, colisión sprite↔sprite y unidad matemática (manual 3.3)

**IRQ (`$D81E`-`$D820`)**

- `pend.0` se pone a 1 en el flanco de subida de `VBLANK` (línea física 480).
- `pend.1` se pone a 1 al empezar la línea física `v` si `v < 480`, `v` es par y
  `v / 2 = IRQ_LINE`.
- Escribir `$D820` hace `pend &= ~dato`. Si en el mismo ciclo se marca un bit y se borra,
  gana la marca.
- `IRQ = (pend & IRQ_CTRL & 3) != 0`, por nivel, y se suma (OR) a las demás fuentes de IRQ.
- Lectura de `$D820`: `pend` en los bits 1:0, bits 7:2 = 0. `$D81E` y `$D81F` no se leen.
- Reset: `IRQ_CTRL = 0`, `IRQ_LINE = $FF`, `pend = 0`.

**Colisión sprite↔sprite**

```js
// por cada pixel visible (x 0-319, y 0-239) del frame:
const op = slots.filter(s => opaco(s, x));   // huecos de la línea, en orden de índice
if (op.length >= 2) { acc |= 1n << BigInt(op[0].n); acc |= 1n << BigInt(op[1].n); }   // 48 bits
// al empezar la línea 480:
SPR_COLL = acc; SPR_HIT = acc != 0; acc = 0;
```

`slots` son los hasta 16 sprites aceptados por el evaluador en esa línea (§B.4): un
sprite descartado por el límite no cuenta. `SPR_COLL` tiene 48 bits: `$D821-$D824` =
bits 0-31 y `$D826-$D827` = bits 32-47 (§B.12). `PRIO` y el fondo no influyen. La máscara y
`SPR_HIT` se publican en el mismo instante en que sube `VBLANK` y no cambian hasta el
siguiente.

**Unidad matemática (`$C050`-`$C05F`)**

- El resultado se puede calcular en el momento de leer: ningún programa puede leerlo
  antes de que esté listo, y `BUSY` puede leerse siempre como 0.
- `SIGNED = 0`: `P = A * B` (32 bits), `Q = A / B`, `R = A % B`, sin signo.
- `SIGNED = 1`: A y B con signo; `P` = producto con signo de 32 bits; `Q` y `R` como en C
  (truncado hacia 0, el resto con el signo de A), en complemento a 2 de 16 bits.
- `B = 0` (con o sin signo): `Q = $FFFF`, `R = A` sin cambiar el signo, `DIV0 = 1`.
- `$C05C` se lee como `BUSY<<7 | DIV0<<6 | SIGNED`. Reset: todo a 0.

### B.10 Fundido (manual 3.4)

- `$D825` (W): `FADE = dato & $1F`. Reset: 0. No se lee (el bus queda libre).
- El nivel aplicado se toma de `FADE` **al empezar la línea 480** (el core recalcula una
  tabla de 16 entradas durante el VBLANK); en las líneas 0-479 se usa el último tomado.
- Para cada componente *c* de 4 bits del color final (tras el mux de prioridades, incluido
  el margen), con `k = 15 - (FADE & 15)`:

```js
const y = x => (x * k * 17 + 136) >> 8;          // = round(x*k/15), exacto en 0..15
c2 = (FADE & 0x10) ? 15 - y(15 - c) : y(c);
```

- El color sale 2 píxeles más tarde que antes, junto con las sincronías: la imagen no se
  mueve. La muestra de audio puede caer en la isla de datos de la línea siguiente (32 µs).

### B.11 Bancos de PSRAM (manual 3.5)

- Memoria física de 4 MB (`mem[0..$3FFFFF]`). Los físicos `$0800-$7FFF` **son** la RAM
  del CPU en `$0800-$7FFF` (el mismo almacenamiento); los físicos `$0000-$07FF` son
  aparte (la RAM del CPU en `$0000-$07FF` es otra memoria).
- Registros: `win` (10 bits, reset 8) y `ptr` (22 bits, reset 0). El reset de la placa
  no toca `mem`.
- Lectura/escritura en `$E000-$EFFF` → `mem[win * 4096 + (dir & $FFF)]`.
- `$C060`: `win[7:0]`. `$C061`: `win[9:8]` (lee `000000` y los 2 bits). `$C063`-`$C065`:
  `ptr` (en `$C065` solo cuentan los bits 5:0; lee `00` y los 6 bits).
- `$C066`: accede a `mem[ptr]` y después `ptr = (ptr + 1) & $3FFFFF`, en lectura y en
  escritura. `$C067`: accede a `mem[ptr]` sin cambiarlo.
- `$C062` y `$C068-$C06F` leen 0 y no hacen nada al escribirlos.
- Toda lectura del CPU en `$C066` cuenta, incluidas las lecturas fantasma del 6502.

### B.12 48 sprites (manual 3.6)

- OAM de 240 bytes (`sprite*5 + campo`, sprite 0-47). Por el puerto, las direcciones
  160-239 escriben los sprites 32-47; las ≥ 240 se ignoran.
- Sombra en `$D900-$D9EF` (lectura y escritura). `ext` = 1 tras cualquier escritura del
  CPU en `$D9A0-$D9EF`; el reset y la escritura de `$D816` lo ponen a 0. La copia del
  VBLANK lleva los bytes 0-239 si `ext` = 1, y 0-159 si no (los 160-239 de la OAM no
  cambian).
- El reset y el `SETUP` ponen `Y = $FF` en los sprites 32-47 al **empezar** (los 0-31 no
  cambian). Al configurar la FPGA la OAM de los 0-31 vale 0.
- Evaluador (§B.4): recorre los 48 en orden de índice, hasta 16 por línea.
- `SOLID_HIT` (§B.5): los sprites 0-31 cuentan siempre; los 32-47, solo con `Y < 240`.
- `$D826` = `SPR_COLL` bits 39:32, `$D827` = bits 47:40. `SPR_HIT` = 1 si algún bit de
  los 48 es 1. `$D825` sigue siendo solo `FADE` (no se lee).
- El monitor v3.8.0 escribe `Y = $FF` en los sprites 32-47 (OAM por el puerto y sombra)
  al arrancar y al volver de un programa; con eso `ext` queda a 1.

### B.13 Puerto de VRAM con lectura (manual 3.7)

- Estado: `dir` (11 bits, `($D801 & 7) << 8 | $D800`), `step` (8 bits, reset 1) y
  `fase` (1 bit). Escribir `$D800` o `$D801` pone `fase = 0`.
- `patron` = área `$80-$BF`, o área `$C0-$FF` con el bit 3 de `$D801` a 1.
- Leer `$D802`: tilemap/atributos → el byte de `dir`; patrones → el plano `pat_hi` de la
  palabra de `dir` (con el banco del bit 4 en el fondo); OAM → 0. No cambia nada.
- `$D82E` (W): `step = dato`.
- `$D82F`, escritura: si `patron`, escribe como `$D802` con `pat_hi = fase`; si `fase`
  era 1 hace `dir += step`; luego `fase ^= 1`. Si no es `patron`: escribe como `$D802`
  y `dir += step`. `dir` es de 11 bits (módulo 2048) y los bits 7:3 de `$D801` (área,
  plano, banco) no cambian.
- `$D82F`, lectura: igual, devolviendo el dato (plano `fase` en los patrones) antes de
  avanzar.
- Durante el setup (`BUSY`) las lecturas devuelven un valor sin definir (el emulador da 0)
  y la dirección avanza igual.
- Toda lectura del CPU en `$D82F` cuenta, incluidas las lecturas fantasma del 6502.

### B.14 Franjas en la tabla de scroll por línea (manual 3.8)

- `$D828` (W): `LS_COUNT = dato` (reset 1). `n = LS_COUNT`, o 256 si vale 0.
- Escribir `$D81C`: `tabla[LS_HI.7][LS_LINE + i] = valor` para `i = 0..n-1` mientras
  `LS_LINE + i <= 255`; después `LS_LINE = min(255, LS_LINE + n)`. Con `n = 1` es lo de
  siempre.
- El core lo copia a 1 línea por ciclo de 27 MHz, con una cola de 4 escrituras: para
  el CPU es instantáneo y se puede emular así. Una línea que se esté dibujando mientras
  se copia toma el valor viejo o el nuevo, igual que al escribir la tabla a mitad de
  imagen.

---

*Fin del manual.*
