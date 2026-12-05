# Prueba del fundido por hardware (`$D825`)

Pantalla de prueba del fundido a negro y a blanco del core (Fase 24). Se comprueba a
ojo.

## Compilar y ejecutar

```sh
make            # genera output/fade.bin
```

Cárgalo en `$0800` y ejecútalo con `R 0800`. Pulsa `q` por la UART para salir: la
imagen se funde a negro con `vc_fade_out(2)` y vuelve al monitor.

## Qué debes ver

Franjas de colores (las 8 paletas, de arriba abajo), el título y 16 bolas que rebotan.
En bucle, y anunciado por la UART:

| Fase | Duración | Qué se ve |
|---|---|---|
| normal | 1,5 s | La imagen tal cual |
| fundido a negro | 0,5 s | Todo se oscurece de forma pareja (fondo, texto, bolas y márgenes) hasta negro |
| negro | 0,7 s | Pantalla negra; la UART sigue |
| vuelta | 0,5 s | Vuelven los colores |
| normal | 1 s | |
| fundido a blanco | 0,25 s | Todo se aclara hasta blanco |
| blanco | 0,7 s | Pantalla blanca |
| vuelta | 0,25 s | Vuelven los colores |

Las bolas **no se paran** durante el fundido: el programa llama a `vc_fade(n)` una
vez por frame y sigue moviendo los sprites. En un core sin fundido la imagen no
cambia nunca.

## API que usa

`vc_fade`, `vc_fade_out`, `vc_fade_level`, `VC_FADE_WHITE` y `VC_FADE_MAX`.
