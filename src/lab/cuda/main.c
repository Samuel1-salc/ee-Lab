#include "patch.h"
#include "patches.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    double *pixels = NULL;
    double *ndvi = NULL;
    size_t width, height, channels;
    if (argc != 2) {
        fprintf(stderr, "Uso: %s imagem.json\n", argv[0]);
        return 2;
    }
    int status = patch_load_json_pinned(argv[1], &pixels, &width, &height, &channels);
    if (status != 0) {
        fprintf(stderr, "Falha ao carregar JSON para memória pinned (código %d).\n", status);
        return 1;
    }
    if (channels != 3) {
        fprintf(stderr, "Esperadas 3 bandas NIR, RED e GREEN; JSON contém %zu.\n", channels);
        patch_free_pinned(pixels);
        return 1;
    }
    PatchConfig patch_config;
    status = calculate_patches(width, height, &patch_config);
    if (status != 0) {
        fprintf(stderr, "Falha ao calcular a grade CUDA (código %d).\n", status);
        patch_free_pinned(pixels);
        return 1;
    }
    printf("Grade CUDA: grid=(%d,%d), bloco=(%d,%d), blocos=%zu, pixels=%zu\n",
           patch_config.grid_x, patch_config.grid_y, patch_config.block_x,
           patch_config.block_y, patch_config.total_blocks,
           patch_config.total_pixels);

    size_t pixel_count = width * height;
    ndvi = (double *)malloc(pixel_count * sizeof(*ndvi));
    if (ndvi == NULL) {
        patch_free_pinned(pixels);
        return 1;
    }
    status = patch_compute_ndvi(pixels, pixel_count, ndvi);
    patch_free_pinned(pixels);
    if (status != 0) {
        fprintf(stderr, "Falha no cálculo CUDA do NDVI (código %d).\n", status);
        free(ndvi);
        return 1;
    }
    printf("Imagem %zux%zu (%zu canais), NDVI do primeiro pixel: %.8f\n",
           width, height, channels, ndvi[0]);
    free(ndvi);
    return 0;
}
