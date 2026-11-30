#ifndef PATCHES_H
#define PATCHES_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int grid_x;
    int grid_y;

    int block_x;
    int block_y;

    size_t total_blocks;
    size_t total_pixels;
} PatchConfig;

int calculate_patches(size_t width, size_t height, PatchConfig *config);

#ifdef __cplusplus
}
#endif

#endif
