.PHONY: clean, build

src:= src/main.c
vertex_shader_in:=src/shaders/vertex.glsl
vertex_shader_out:=src/shaders/vertex.spv

frag_shader_in:= src/shaders/fragment.glsl
frag_shader_out:= src/shaders/fragment.spv

build: src
	glslc -fshader-stage=vertex $(vertex_shader_in) -o $(vertex_shader_out)
	glslc -fshader-stage=fragment $(frag_shader_in) -o $(frag_shader_out)
	gcc $(src) -lSDL3 -o build/program -g

build_shaders:
	glslc -fshader-stage=vertex $(vertex_shader_in) -o $(vertex_shader_out)
	glslc -fshader-stage=fragment $(frag_shader_in) -o $(frag_shader_out)