CXX ?= g++
HEADERS = $(wildcard src/*.hpp)

test: tests/test.cpp tests/snake.cpp snake/robots.cpp $(HEADERS)
	mkdir -p build
	$(CXX) -std=c++17 -Wall -Wextra -g -O1 -fsanitize=address,undefined -Isrc $< -o build/test
	build/test
	$(CXX) -std=c++17 -Wall -g -fsanitize=address,undefined -Itests/stub -Isnake tests/snake.cpp snake/robots.cpp -o build/snake-test
	cd snake && ../build/snake-test

bench: tests/bench.cpp $(HEADERS)
	mkdir -p build
	$(CXX) -std=c++17 -Wall -Wextra -O2 -Isrc $< -o build/bench
	build/bench

web:
	$(MAKE) -C web

# The book, with the games under play/.
site: web
	mdbook build
	mkdir -p book/play
	cp -r web/build/. book/play/

clean:
	rm -rf build book
	$(MAKE) -C web clean

.PHONY: test bench web site clean
