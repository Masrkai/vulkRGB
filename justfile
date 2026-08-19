set shell := ["bash", "-c"]

CC := "gcc"
CFLAGS := "-std=c23 -Wall -Wextra -pedantic -Iinclude"
LDFLAGS := "-lglfw -lvulkan -ldl -lpthread -lm"

BIN := "build/vulkRGB"

# Default recipe
all: shaders bin

shaders:
    @mkdir -p build/shaders
    glslc shaders/triangle.vert -o build/shaders/triangle.vert.spv
    glslc shaders/triangle.frag -o build/shaders/triangle.frag.spv

bin: shaders
    @mkdir -p build
    {{CC}} {{CFLAGS}} -c src/main.c -o build/main.o
    {{CC}} {{CFLAGS}} -c src/instance.c -o build/instance.o
    {{CC}} {{CFLAGS}} -c src/device.c -o build/device.o
    {{CC}} {{CFLAGS}} -c src/swapchain.c -o build/swapchain.o
    {{CC}} {{CFLAGS}} -c src/pipeline.c -o build/pipeline.o
    {{CC}} {{CFLAGS}} -c src/triangle.c -o build/triangle.o
    {{CC}} {{CFLAGS}} -o {{BIN}} build/main.o build/instance.o build/device.o build/swapchain.o build/pipeline.o build/triangle.o {{LDFLAGS}}

run: all
    LD_LIBRARY_PATH=/run/opengl-driver/lib ./{{BIN}}

clean:
    rm -rf build