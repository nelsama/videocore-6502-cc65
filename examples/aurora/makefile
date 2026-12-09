# ============================================================================
# examples/aurora/makefile - AURORA, demo para el computador 6502 de la Tang Nano 9K
# ============================================================================
# Genera output/aurora.bin (carga en $0800 con el monitor) y AURORA.OVL (la
# escena 6, que se ejecuta desde la PSRAM: va en la SD junto a la demo).
#
# Uso:
#   make          - compila la demo
#   make data     - regenera data.c/data.h (necesita Python y FONT=ruta/font_c64.h)
#   make cubo     - regenera CUBO.DAT, los fotogramas del cubo con texturas
#                   (va en la SD junto a AURORA.BIN; ~1 min de Python)
#   make twister  - regenera TWIST.DAT, las rebanadas del twister
#   make clean    - limpia generados
#   make map      - mapa de memoria
# ============================================================================

CC65_HOME ?= D:/cc65
CC   = $(CC65_HOME)/bin/cl65.exe
CA65 = $(CC65_HOME)/bin/ca65.exe
LD   = $(CC65_HOME)/bin/ld65.exe
PYTHON ?= python
FONT ?= ../../../../EmuladorFpga6502/src/video/font_c64.h

ROOT = ../..
BUILD_DIR  = build
OUTPUT_DIR = output
LD_CONFIG = aurora.cfg
LIB       = $(ROOT)/output/vc.lib
# Video desde la ROM (monitor v3.9.0): el puente vcrom.lib del monitor va
# PRIMERO, asi las funciones vc_* saltan a la ROM y no se copian en el binario.
# vc.lib queda detras solo para lo que no es de video (si hiciera falta).
MONITOR  ?= ../../../../monitor_6502_TN-9k_16k
VCROM     = $(MONITOR)/romvideo/output/vcrom.lib

PROGRAM_NAME = aurora
PROGRAM  = $(OUTPUT_DIR)/$(PROGRAM_NAME).bin
MAP_FILE = $(OUTPUT_DIR)/$(PROGRAM_NAME).map

C_SRC   = main.c music.c data.c fx_intro.c fx_stars.c fx_bars.c fx_plasma.c fx_swarm.c fx_cube.c fx_twist.c fx_end.c
ASM_SRC = startup.s mux.s stars.s cube.s twist.s
OVL      = AURORA.OVL
OBJECTS = $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SRC)) $(patsubst %.s,$(BUILD_DIR)/%.o,$(ASM_SRC))
HEADERS = common.h music.h data.h $(ROOT)/src/video.h $(ROOT)/src/mathhw.h $(ROOT)/src/psram.h include/romapi.h

CFLAGS  = -t none -Oirs --cpu 6502 -I $(ROOT)/src -I include
ASFLAGS = -t none --cpu 6502
LDFLAGS = -C $(LD_CONFIG) -m $(MAP_FILE)

all: dirs $(PROGRAM) $(OVL)
	@echo "========================================"
	@echo "Demo generada: $(PROGRAM)"
	@ls -l $(PROGRAM) | awk '{print "Tamano: " $$5 " bytes"}'
	@echo "========================================"

dirs:
	@mkdir -p $(BUILD_DIR) $(OUTPUT_DIR)

$(BUILD_DIR)/%.o: %.c $(HEADERS)
	$(CC) -c $(CFLAGS) -o $@ $<

$(BUILD_DIR)/%.o: %.s
	$(CA65) $(ASFLAGS) -o $@ $<

$(PROGRAM): $(OBJECTS) $(VCROM) $(LIB) $(LD_CONFIG)
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS) $(VCROM) $(LIB) $(CC65_HOME)/lib/none.lib

# 4 KB de codigo de la escena 6 ($E000) y detras sus datos
$(OVL): $(PROGRAM) TWIST.DAT
	cat $(PROGRAM).ovl TWIST.DAT > $@

data:
	$(PYTHON) tools/gen.py $(FONT)

cubo:
	$(PYTHON) tools/gen_cubo.py $(FONT) CUBO.DAT

twister:
	$(PYTHON) tools/gen_twister.py TWIST.DAT

map:
	@cat $(MAP_FILE)

clean:
	rm -rf $(BUILD_DIR) $(OUTPUT_DIR)

.PHONY: all dirs data cubo twister map clean
