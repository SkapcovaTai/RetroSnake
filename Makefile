CC = cc
CFLAGS = -O2 -std=c99 -Wall -Wextra
SDL = $(shell pkg-config --cflags --libs sdl2)
WASM_CC = zig cc -target wasm32-freestanding

.PHONY: native web
native: program.h
	$(CC) $(CFLAGS) main.c $(SDL) -o RetroSnake

program.h: snake.vm asm.js
	node asm.js

web: program.h
	mkdir -p dist
	$(WASM_CC) -std=c99 -O3 -nostdlib -Wl,--no-entry -Wl,--export=frame -Wl,--export-memory main.c -o dist/game.wasm
	node pack.js
