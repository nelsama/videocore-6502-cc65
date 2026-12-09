# Prueba de los 48 sprites

Pantalla de prueba del core de 48 sprites (fpga-6502-16k Fase 26). Primero comprueba
por la UART que los sprites 32-47 no molestan a un programa de 32; después mueve 48
bolas.

## Compilar y ejecutar

```sh
make            # genera output/sprites48.bin
```

Cárgalo en `$0800` y ejecútalo con `R 0800`. Pulsa `q` por la UART para volver al
monitor.

## Qué comprueba

Cada prueba lee la colisión sprite↔sprite (`$D821`-`$D824` y `$D826`-`$D827`) tres
frames después del cambio y la compara con lo esperado:

| Prueba | Qué hace | Colisión esperada |
|---|---|---|
| 1 | Deja sprites visibles en la sombra de los 32-47 y hace `vc_clear_vram()` (SETUP). Pone el sprite 0 en (100,100) y hace commit | `00 00 00 00 \| 00 00`: el SETUP los ocultó y la copia es de 160 bytes |
| 2 | Escribe `VC_OAM_SHADOW[32].y` y hace commit: los 32-47 están en (100,100) | `01 00 00 00 \| 01 00`: la copia lleva 240 bytes (se marcan los dos de menor índice) |
| 3 | Sprite 1 en (200,100) por la sombra y sprite 41 en el mismo sitio **por el puerto** | `02 00 00 00 \| 00 02` |
| 4 | Los 48 en una rejilla de 12 × 4, con el 32 encima del 0 y el 47 encima del 46 | `01 00 00 00 \| 01 C0`, y `vc_spr_hit()` de 32, 46 y 47 |

Salida con el core de 48 sprites:

```
1. tras el SETUP, sombra 32-47 sin escribir: ocultos
    colision 00 00 00 00|00 00  OK
2. escrita la sombra 32-47: la copia lleva 240 bytes
    colision 01 00 00 00|01 00  OK
3. sprite 41 por el puerto (direcciones 160-239)
    colision 02 00 00 00|00 02  OK
4. los 48 en pantalla; 0-32 y 46-47 se tocan
    colision 01 00 00 00|01 C0  OK
    vc_spr_hit(32..47) OK
Todas las pruebas pasan.
```

Con el core de 32 sprites fallan las pruebas 2-4 (los sprites 32-47 no existen): sirve
también para saber qué core hay cargado.

## Qué debes ver

1. Durante las pruebas, la rejilla: 4 filas de bolas con dos huecos (el sitio del 32 y
   del 47, que están encima del 0 y del 46).
2. Después, 48 bolas rebotando por la pantalla.
