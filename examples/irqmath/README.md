# Prueba de IRQ de vídeo, colisión sprite↔sprite y multiplicador/divisor

Programa de prueba de las funciones de la Fase 23 del core. Escribe los resultados por
la UART. Necesita el **monitor v3.6.0** o posterior (vector de IRQ en `$077E`).

## Compilar y ejecutar

```sh
make            # genera output/irqmath.bin
```

Cárgalo en `$0800` (por ejemplo con `XRECV 0800`) y ejecútalo con `R 0800`. Pulsa `q`
por la UART para volver al monitor.

## Qué debe salir

```
Prueba Fase 23 (libreria)
1) hw_mul/div 2000x6, errores: 0
2) vc_spr_hit 0..9: 1100010001  OK (1100010001)
3) vc_wait_frame x120: frames=120 lineas=121  OK
4) bucle de ~25 ms: vc_wait_frame da hasta 2  OK
5) 500 mul+div: cc65 29 frames, hardware 8 frames
FIN (q = salir)
```

| Prueba | Qué comprueba |
|---|---|
| 1 | `hw_mul16`, `hw_muls16`, `hw_div16`, `hw_mod16`, `hw_divs16` y `hw_mods16` dan lo mismo que `*`, `/` y `%` de cc65 con 2000 pares aleatorios |
| 2 | Sprites 0 y 1 solapados, 5 y 9 solapados, 2 solo: `vc_spr_hit` marca 0, 1, 5 y 9, y `VC_STATUS_SPR_HIT` está a 1 |
| 3 | `vc_wait_frame` cuenta 120 VBLANK y la rutina de `vc_irq_line(100, ...)` corre una vez por frame (121 incluye el frame de arranque) |
| 4 | Con un bucle de ~25 ms (un frame y medio), `vc_wait_frame` devuelve 2: no se pierde ningún VBLANK |
| 5 | Tiempo de 500 productos y divisiones; incluye el bucle y el generador aleatorio, así que la ganancia de la operación sola es mayor |

Si el bitstream no tiene el multiplicador/divisor (por ejemplo, porque `src/math_unit.vhd`
no entró en la compilación: Gowin sólo avisa con `EX4760`), sale primero
`0) FALLO: el multiplicador/divisor ($C050) no responde` y todos los números se imprimen
como 0, porque la rutina que los escribe divide con `hw_div16`. En un core sin la Fase 23
la prueba 2 sale `0000000000` y la 3 se queda esperando (no llega ninguna IRQ).

## API que usa

`mathhw.h` (`hw_*`), `vc_spr_hit`, `vc_status`, `vc_irq_install`, `vc_irq_line`,
`vc_wait_frame`, `vc_frames` y `vc_irq_remove`. La rutina de línea (`hook.s`) está en
ensamblador porque se ejecuta dentro de la IRQ.
