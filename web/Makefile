SNAKE = $(addprefix ../snake/,snake.cpp robots.cpp)

all: build/index.html build/arcade/index.html

build/index.html: $(SNAKE) $(wildcard ../snake/*.h) ../snake/shell.html ../snake/over.js ../snake/world.rw
	mkdir -p build
	emcc -O2 -std=c++17 -sMINIFY_HTML=0 -Wall -I../snake $(SNAKE) -o $@ \
		-sASYNCIFY -sASYNCIFY_STACK_SIZE=16384 -sEXIT_RUNTIME=1 \
		--embed-file ../snake/world.rw@world.rw --shell-file ../snake/shell.html --pre-js ../snake/over.js

build/arcade/index.html: arcade.cpp arcade.html arcade-page.js $(wildcard ../src/*.hpp)
	mkdir -p build/arcade
	emcc -O2 -std=c++17 -Wall -I../src arcade.cpp -o build/arcade/arcade.js \
		-sALLOW_MEMORY_GROWTH -sEXPORTED_FUNCTIONS=_malloc,_free -sEXPORTED_RUNTIME_METHODS=UTF8ToString
	cp arcade.html build/arcade/index.html
	cp arcade-page.js build/arcade/

serve: all
	python3 -m http.server 8000 --bind 127.0.0.1 --directory build

clean:
	rm -rf build
