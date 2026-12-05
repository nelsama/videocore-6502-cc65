# Tests unitarios de la biblioteca

Tests que validan el comportamiento de las rutinas escritas en ensamblador
(`src/*.s`) **sin hardware**, usando `sim65` (el simulador
de 6502 que viene con cc65).

## Por qué

La demo funcionando **no basta** como prueba: solo ejercita los caminos comunes.
Los tests cubren los **casos de borde** que un juego real puede encontrar pero
que la demo rara vez toca:

- X de sprite ≥ 256 (el **bit 8**), y el caso inverso (quitarlo).
- Bordes exactos en la colisión AABB (cajas adyacentes NO colisionan).
- Que `vc_sprite16_set` componga los 4 cuadrantes con las posiciones, tiles,
  flags y `COLL_POINT` correctos.
- Que `vc_oam_put(spr, field, data)` escriba **`data`** (no `spr`) — regresión del
  bug en que el campo `TILE` quedaba siempre a 0.
- Que `vc_sprite_disable()` deje el sprite **inerte también para la colisión**:
  `X = 0`, `Y = 248`, `FLAGS = 0` y `COLL = 0`. Sin `X = 0`, el `COLL_POINT` se
  queda en la columna donde murió el sprite y puede disparar `SOLID_HIT` con
  `scroll_y ≠ 0`.

## Ejecutar

```sh
sh tests/run.sh
```

Salida esperada: cada test imprime `OK` (devuelve 0) o `FAIL` (devuelve el número
del caso que falla).

## Cómo funcionan

- **`collide_test.s`** — carga cajas y llama a `vc_box_overlap`/`vc_box_contains`,
  comprobando 7 casos conocidos.
- **`sprite_test.s`** y **`sprite16_test.s`** — enlazan la biblioteca ensamblada con
  `-D TEST_HOOKS`, que **redirige los registros del puerto indirecto**
  (`$D800-$D818`) a RAM (`$F000+`) y hace que `oam_write` lo aporte el test. Así
  el test puede leer lo que la rutina escribió. `sprite_test.s` incluye además
  los casos que verifican que `vc_oam_put` escribe **el dato** y no el sprite.
- **`pat_base_test.s`** — verifica la dirección de patrón `tile*8+fila` para
  tiles 0, 31, 32, 64, 128 y 255 (cubre el cruce de los bits 8, 9 y 10).
- **`spr_load_test.s`** — comprueba que `vc_load_spr_pattern(spr, ...)` escribe en
  la dirección correcta del banco (`$C8`/`$E8`, `spr*8+fila`).
- **`humano_test.s`** — comprueba que `vc_sprite_set` escribe los 5 campos y que
  el campo `TILE` recibe el valor correcto (dirección `spr*5 + 2`).
- **`disable_test.s`** — enlaza la función de verdad, no un shim, y registra las escrituras OAM para verificar los 4 campos que
  `vc_sprite_disable()` debe dejar a cero (o a `248` en `Y`).
- **`f23_test.s`** — IRQ de vídeo, colisión sprite↔sprite y multiplicador/divisor.
  Con `TEST_HOOKS` los registros pasan a RAM (`$F01E-$F024`, `$F050-$F05C`) y el vector
  de IRQ a `$F07E`. Simula la IRQ (apila la vuelta y P y salta por el vector) y
  comprueba el contador de `vc_wait_frame`, la rutina de `vc_irq_line`, el paso de las
  IRQ ajenas al vector anterior, `vc_irq_remove`, `vc_spr_hit` y lo que `hw_*` escribe en
  la unidad y devuelve.
- **`f24_test.s`** — fundido: lo que `vc_fade` escribe en `$D825` (`$F025` con
  `TEST_HOOKS`) y en `vc_fade_level`, y que `vc_fade_in`/`vc_fade_out` vuelven sin esperar
  cuando ya están en su nivel final.

## Añadir un test nuevo

1. Escribe `tests/mi_test.s` con `_main` que devuelva 0 si pasa, o N (caso que
   falla) en `A`.
2. Añádelo a `tests/run.sh`.
3. Si prueba rutinas que escriben al puerto indirecto, `run.sh` ya ensambla con
   `-D TEST_HOOKS`; aporta tu propio `oam_write`/registro (debe terminar con `inc VC_FIELD`).
