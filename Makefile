all: obj/ build/ obj/main.c.o obj/vector.c.o obj/triangle.c.o obj/parser.c.o build/rasterizer 
OSMODE := l

obj/: 
ifeq (${OSMODE}, l)
	mkdir -p obj
else
	mkdir obj
endif

build/: 
ifeq (${OSMODE}, l)
	mkdir -p build
else
	mkdir build
endif

obj/main.c.o: src/main.c 
ifeq (${OSMODE}, l)
	${CC} src/main.c -c -o obj/main.c.o -Iinclude -O3 -g
else
	${CC} src/main.c -c -o obj/main.c.o -Iinclude -O3 -g
endif


obj/vector.c.o: src/vector.c 
ifeq (${OSMODE}, l)
	${CC} src/vector.c -c -o obj/vector.c.o -Iinclude -O3 -g
else
	${CC} src/vector.c -c -o obj/vector.c.o -Iinclude -O3 -g
endif


obj/triangle.c.o: src/triangle.c 
ifeq (${OSMODE}, l)
	${CC} src/triangle.c -c -o obj/triangle.c.o -Iinclude -O3 -g
else
	${CC} src/triangle.c -c -o obj/triangle.c.o -Iinclude -O3 -g
endif


obj/parser.c.o: src/parser.c 
ifeq (${OSMODE}, l)
	${CC} src/parser.c -c -o obj/parser.c.o -Iinclude -O3 -g
else
	${CC} src/parser.c -c -o obj/parser.c.o -Iinclude -O3 -g
endif


build/rasterizer: obj/main.c.o obj/vector.c.o obj/triangle.c.o obj/parser.c.o 
ifeq (${OSMODE}, l)
	${CC} obj/main.c.o obj/vector.c.o obj/triangle.c.o obj/parser.c.o -o build/rasterizer -lm -lSDL3 -g
else
	${CC} obj/main.c.o obj/vector.c.o obj/triangle.c.o obj/parser.c.o -o build/rasterizer -lm -lSDL3 -g
endif


clean:
	rm -r obj
	rm -r build
.PHONY: clean


gencommands:
	mkdir emmgtemp
ifeq (${OSMODE}, l)
	clang src/main.c  -Iinclude -O3 -g -MJ emmgtemp/0.json -fsyntax-only
else
	clang src/main.c  -Iinclude -O3 -g -MJ emmgtemp/0.json -fsyntax-only
endif
ifeq (${OSMODE}, l)
	clang src/vector.c  -Iinclude -O3 -g -MJ emmgtemp/1.json -fsyntax-only
else
	clang src/vector.c  -Iinclude -O3 -g -MJ emmgtemp/1.json -fsyntax-only
endif
ifeq (${OSMODE}, l)
	clang src/triangle.c  -Iinclude -O3 -g -MJ emmgtemp/2.json -fsyntax-only
else
	clang src/triangle.c  -Iinclude -O3 -g -MJ emmgtemp/2.json -fsyntax-only
endif
ifeq (${OSMODE}, l)
	clang src/parser.c  -Iinclude -O3 -g -MJ emmgtemp/3.json -fsyntax-only
else
	clang src/parser.c  -Iinclude -O3 -g -MJ emmgtemp/3.json -fsyntax-only
endif
# not cross platform here sad i think
	echo [ > emmgtemp/[
	echo ] > emmgtemp/]
	cat emmgtemp/[ emmgtemp/*.json emmgtemp/] > compile_commands.json
	rm -r emmgtemp
