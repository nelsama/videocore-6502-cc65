# ============================================================================
# makefile - Biblioteca del Core de Video (vc)
# ============================================================================
# Construye la biblioteca estatica output/vc.lib a partir de src/*.s: un modulo
# por funcion (o grupo que comparte codigo), para que el linker descarte lo que
# cada juego no use.
#
# Los ejemplos viven en examples/ (cada uno con su propio makefile).
#
# Uso:
#   make          - compila la biblioteca
#   make test     - ejecuta los tests unitarios (sim65)
#   make clean    - limpia archivos generados
# ============================================================================

CC65_HOME ?= D:/cc65

CA65 = $(CC65_HOME)/bin/ca65.exe
AR   = $(CC65_HOME)/bin/ar65.exe

SRC_DIR     = src
BUILD_DIR   = build
OUTPUT_DIR  = output

LIB = $(OUTPUT_DIR)/vc.lib
LIB_ASM     = $(wildcard $(SRC_DIR)/*.s)
LIB_OBJECTS = $(patsubst $(SRC_DIR)/%.s,$(BUILD_DIR)/%.o,$(LIB_ASM))

ASFLAGS = -t none --cpu 6502 -I $(SRC_DIR)

# ============================================================================
# REGLAS
# ============================================================================

all: dirs $(LIB)
	@echo "========================================"
	@echo "Biblioteca generada: $(LIB)"
	@ls -l $(LIB) | awk '{print "Tamano (con simbolos): " $$5 " bytes"}'
	@echo "========================================"

dirs:
	@mkdir -p $(BUILD_DIR) $(OUTPUT_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.s $(SRC_DIR)/vc.inc $(SRC_DIR)/vc_zp.inc
	$(CA65) $(ASFLAGS) -o $@ $<

$(LIB): $(LIB_OBJECTS)
	@rm -f $@
	$(AR) a $@ $(LIB_OBJECTS)

# ============================================================================
# UTILIDADES
# ============================================================================

test: dirs
	@sh tests/run.sh

clean:
	rm -rf $(BUILD_DIR) $(OUTPUT_DIR)
	@echo "Limpieza completa"

help:
	@echo "Uso:"
	@echo "  make        - compila la biblioteca (output/vc.lib)"
	@echo "  make test   - ejecuta los tests unitarios (sim65)"
	@echo "  make clean  - limpia generados"
	@echo "  Para la demo: cd examples/demo && make"

.PHONY: all dirs test clean help
