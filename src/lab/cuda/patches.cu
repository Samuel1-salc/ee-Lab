#include "patches.h"

#include "cuda_config.h"

#include <cuda_runtime.h>

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int report_cuda_error(const char *operation, cudaError_t error) {
    fprintf(stderr, "calculate_patches: %s: %s\n", operation,
            cudaGetErrorString(error));
    return (int)error;
}

extern "C" int calculate_patches(size_t width, size_t height,
                                  PatchConfig *config) {
    if (config == NULL) {
        fprintf(stderr, "calculate_patches: config must not be NULL\n");
        return (int)cudaErrorInvalidValue;
    }
    memset(config, 0, sizeof(*config));

    if (width == 0 || height == 0) {
        fprintf(stderr, "calculate_patches: width and height must be nonzero\n");
        return (int)cudaErrorInvalidValue;
    }
    if (width > (size_t)-1 / height) {
        fprintf(stderr, "calculate_patches: image pixel count overflows size_t\n");
        return (int)cudaErrorInvalidValue;
    }

    const size_t grid_x = width / THREADS_X + (width % THREADS_X != 0);
    const size_t grid_y = height / THREADS_Y + (height % THREADS_Y != 0);
    if (grid_x > INT_MAX || grid_y > INT_MAX) {
        fprintf(stderr, "calculate_patches: grid dimensions exceed int range\n");
        return (int)cudaErrorInvalidValue;
    }
    if (grid_x > (size_t)-1 / grid_y) {
        fprintf(stderr, "calculate_patches: total block count overflows size_t\n");
        return (int)cudaErrorInvalidValue;
    }

    int device = 0;
    cudaError_t status = cudaGetDevice(&device);
    if (status != cudaSuccess) return report_cuda_error("cudaGetDevice failed", status);

    cudaDeviceProp properties;
    status = cudaGetDeviceProperties(&properties, device);
    if (status != cudaSuccess)
        return report_cuda_error("cudaGetDeviceProperties failed", status);

    if (THREADS_X > properties.maxThreadsDim[0] ||
        THREADS_Y > properties.maxThreadsDim[1] ||
        THREADS_PER_BLOCK > properties.maxThreadsPerBlock) {
        fprintf(stderr,
                "calculate_patches: configured block %dx%d exceeds device limits\n",
                THREADS_X, THREADS_Y);
        return (int)cudaErrorInvalidConfiguration;
    }
    if (grid_x > (size_t)properties.maxGridSize[0] ||
        grid_y > (size_t)properties.maxGridSize[1]) {
        fprintf(stderr,
                "calculate_patches: grid %zux%zu exceeds device limits %dx%d\n",
                grid_x, grid_y, properties.maxGridSize[0],
                properties.maxGridSize[1]);
        return (int)cudaErrorInvalidConfiguration;
    }

    config->grid_x = (int)grid_x;
    config->grid_y = (int)grid_y;
    config->block_x = THREADS_X;
    config->block_y = THREADS_Y;
    config->total_blocks = grid_x * grid_y;
    config->total_pixels = width * height;
    return 0;
}
