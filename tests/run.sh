#!/bin/sh
# ============================================================================
# tests/run.sh - Ejecuta los tests unitarios de la biblioteca
# ============================================================================
# Usa sim65 (simulador de 6502 de cc65). No necesita hardware.
# Cada test devuelve 0 si pasa; >0 indica el caso que falla.
#
# La biblioteca se ensambla con TEST_HOOKS: los registros pasan a RAM ($F000+)
# y cada test aporta su propia oam_write.
#
# Uso:  sh tests/run.sh
# ============================================================================

set -e
CC65_HOME="${CC65_HOME:-D:/cc65}"
CA65="$CC65_HOME/bin/ca65.exe"
CL65="$CC65_HOME/bin/cl65.exe"
AR65="$CC65_HOME/bin/ar65.exe"
SIM65="$CC65_HOME/bin/sim65.exe"

SIM=build/sim
rm -rf "$SIM"
mkdir -p "$SIM"
fail=0

run() {
    name="$1"; src="$2"
    printf '%-26s' "$name"
    "$CA65" -t sim6502 --cpu 6502 -I src -D TEST_HOOKS -o "$SIM/$src.o" "tests/$src.s"
    "$CL65" -t sim6502 -o "$SIM/$src.prg" "$SIM/$src.o" "$SIM/vc.lib"
    if "$SIM65" "$SIM/$src.prg" >/dev/null 2>&1; then
        echo "OK"
    else
        echo "FAIL (exit=$?)"
        fail=1
    fi
}

echo "== Tests de la biblioteca vc (sim65) =="

for f in src/*.s; do
    "$CA65" -t sim6502 --cpu 6502 -I src -D TEST_HOOKS \
        -o "$SIM/$(basename "$f" .s).o" "$f"
done
"$AR65" a "$SIM/vc.lib" "$SIM"/*.o

run "collisions (AABB)"         collide_test
run "sprite move/set"           sprite_test
run "sprite 16x16"              sprite16_test
run "dir de patron (tile>=32)"  pat_base_test
run "sprite_set escribe TILE"   humano_test
run "carga de patron de sprite" spr_load_test
run "paletas programables"      pal_test
run "paletas 4-7 (8+8)"         pal_bank_test
run "512 tiles / 256 sprites"   tile_bank_test
run "tabla linea + OAM sombra"  ls_dma_test
run "sprite_disable apaga todo" disable_test
run "color de la fuente"        fontcolor_test
run "IRQ, colision, mul/div"    f23_test
run "fundido"                   f24_test
run "puerto de VRAM (lectura)"  vram_port_test
run "franjas de la tabla (run)" ls_run_test

echo "======================================="
if [ "$fail" = "0" ]; then
    echo "Todos los tests pasan."
else
    echo "HAY TESTS QUE FALLAN."
fi
exit "$fail"
