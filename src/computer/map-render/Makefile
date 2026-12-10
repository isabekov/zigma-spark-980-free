# Host tool: render saved relo maps (MAP_<id>, *.map) to full-size PPM images.
# zigma_map_render.c includes the robot decoder (../../robot/src/zigma_maps.c), so the
# binary rebuilds whenever the decoder, its headers or vendored code change.
# convert_maps.sh calls this Makefile, then makes PNG/JPG copies.
#
#   make           - build build/zigma-map-render
#   make test      - build, then run tests/test_map_render.c against the binary
#   make clean     - remove build/

ROBOT := ../../robot
HOST_CC ?= cc
CFLAGS ?= -Os -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS += -I$(ROBOT)/vendor/cjson -DCJSON_NESTING_LIMIT=32 \
            -I$(ROBOT)/vendor/mbedtls/include -I$(ROBOT)/vendor/mbedtls \
            -DMBEDTLS_CONFIG_FILE=\"zigma_crypto_config.h\"
CJSON := $(ROBOT)/vendor/cjson/cJSON.c
CRYPTO := $(ROBOT)/vendor/mbedtls/library/sha256.c $(ROBOT)/vendor/mbedtls/library/platform_util.c
HEADERS := $(wildcard $(ROBOT)/src/*.h $(ROBOT)/vendor/cjson/*.h $(ROBOT)/vendor/mbedtls/*.h \
                      $(ROBOT)/vendor/mbedtls/include/mbedtls/*.h $(ROBOT)/vendor/mbedtls/library/*.h)

MAP_RENDER := build/zigma-map-render

.PHONY: all test clean
all: $(MAP_RENDER)

$(MAP_RENDER): zigma_map_render.c $(ROBOT)/src/zigma_maps.c $(HEADERS) $(CJSON) $(CRYPTO) Makefile
	mkdir -p $(@D)
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) zigma_map_render.c $(CJSON) $(CRYPTO) -lm -o $@

TEST := build/tests/test-map-render

test: $(MAP_RENDER)
	mkdir -p $(dir $(TEST))
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_map_render.c $(CJSON) $(CRYPTO) -lm -o $(TEST)
	$(TEST) $(MAP_RENDER)

clean:
	rm -rf build
