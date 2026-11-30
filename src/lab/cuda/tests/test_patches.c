#include "patches.h"

#include <cuda_runtime_api.h>

#include <stdint.h>
#include <stdio.h>

static int check_config(size_t width, size_t height, int expected_grid_x,
                        int expected_grid_y, size_t expected_blocks,
                        size_t expected_pixels) {
    PatchConfig config;
    int status = calculate_patches(width, height, &config);
    if (status != 0) {
        fprintf(stderr, "FAIL %zux%zu: calculate_patches returned %d\n",
                width, height, status);
        return 1;
    }
    if (config.block_x != 32 || config.block_y != 8 ||
        config.grid_x != expected_grid_x || config.grid_y != expected_grid_y ||
        config.total_blocks != expected_blocks ||
        config.total_pixels != expected_pixels) {
        fprintf(stderr,
                "FAIL %zux%zu: got grid %dx%d block %dx%d, %zu blocks, %zu pixels\n",
                width, height, config.grid_x, config.grid_y, config.block_x,
                config.block_y, config.total_blocks, config.total_pixels);
        return 1;
    }
    printf("PASS %zux%zu\n", width, height);
    return 0;
}

static int expect_invalid(size_t width, size_t height, PatchConfig *config) {
    if (calculate_patches(width, height, config) == 0) {
        fprintf(stderr, "FAIL expected invalid dimensions %zux%zu to fail\n",
                width, height);
        return 1;
    }
    return 0;
}

int main(void) {
    int failures = 0;
    PatchConfig config;

    failures += expect_invalid(0, 1, &config);
    failures += expect_invalid(1, 0, &config);
    if (calculate_patches(1, 1, NULL) == 0) {
        fprintf(stderr, "FAIL expected NULL config to fail\n");
        ++failures;
    }
    failures += expect_invalid(SIZE_MAX, 2, &config);

    int device_count = 0;
    cudaError_t device_status = cudaGetDeviceCount(&device_count);
    if (device_status != cudaSuccess || device_count == 0) {
        printf("SKIP geometry cases: no usable CUDA device (%s)\n",
               cudaGetErrorString(device_status));
    } else {
        failures += check_config(2305, 1847, 73, 231, 16863, 4257335);
        failures += check_config(1024, 768, 32, 96, 3072, 786432);
        failures += check_config(1, 1, 1, 1, 1, 1);
        failures += check_config(100, 100, 4, 13, 52, 10000);
    }

    if (failures != 0) {
        fprintf(stderr, "%d patch test(s) failed\n", failures);
        return 1;
    }
    puts("Patch tests completed");
    return 0;
}
