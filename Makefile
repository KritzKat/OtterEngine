.PHONY: clean, build

src:= src/main.c

build: src	
	gcc $(src) -lSDL3 -o build/program