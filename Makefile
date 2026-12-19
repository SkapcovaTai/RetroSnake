# Настольная сборка использует C99. pkg-config находит заголовки и библиотеку SDL2.
CC = cc
CFLAGS = -O2 -std=c99 -Wall -Wextra
SDL = $(shell pkg-config --cflags --libs sdl2)
# Для браузера Zig компилирует ядро на C в WebAssembly без системной библиотеки.
WASM_CC = zig cc -target wasm32-freestanding

# Цели выполняются даже при наличии файлов с именами native и web.
.PHONY: native web
# main.c подключает program.h через vm.h, поэтому сначала готовим байткод.
native: program.h
	$(CC) $(CFLAGS) main.c $(SDL) -o RetroSnake

# При изменении правил или транслятора заново создаём заголовок.
program.h: snake.vm asm.js
	node asm.js

# Браузер вызывает frame и читает память модуля. Затем pack.js собирает автономную страницу.
web: program.h
	mkdir -p dist
	$(WASM_CC) -std=c99 -O3 -nostdlib -Wl,--no-entry -Wl,--export=frame -Wl,--export-memory main.c -o dist/game.wasm
	node pack.js
