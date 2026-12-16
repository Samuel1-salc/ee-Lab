CC ?= gcc
NVCC ?= nvcc
CFLAGS ?= -O2 -Wall -Wextra -std=c11
CUDAFLAGS ?= -O2

TARGET := patch_demo
OBJECTS := main.o patch_parser.o patch.o patches.o
TEST_TARGET := tests/test_patches

.PHONY: all clean test

all: $(TARGET)

main.o: main.c patch.h patches.h
	$(CC) $(CFLAGS) -c $< -o $@

patch_parser.o: patch_parser.c patch.h jsmn.h
	$(CC) $(CFLAGS) -c $< -o $@

patch.o: patch.cu patch.h
	$(NVCC) $(CUDAFLAGS) -c $< -o $@

patches.o: patches.cu patches.h cuda_config.h
	$(NVCC) $(CUDAFLAGS) -c $< -o $@

$(TARGET): $(OBJECTS)
	$(NVCC) $^ -o $@ -lcudart

$(TEST_TARGET): tests/test_patches.c patches.o patches.h
	$(NVCC) $(CUDAFLAGS) -I. tests/test_patches.c patches.o -o $@ -lcudart

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(OBJECTS) $(TARGET) $(TEST_TARGET)
