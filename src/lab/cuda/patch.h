#ifndef PATCH_H
#define PATCH_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Parse the image JSON into a cudaMallocHost() buffer. Caller frees with patch_free_pinned(). */
int patch_load_json_pinned(const char *path, double **pixels,
                           size_t *width, size_t *height, size_t *channels);
void patch_free_pinned(void *buffer);
int patch_allocate_pinned(void **buffer, size_t bytes);

/* Copies interleaved [nir, red, green] doubles to the GPU and computes NDVI. */
int patch_compute_ndvi(const double *pinned_pixels, size_t pixel_count,
                       double *host_ndvi);

#ifdef __cplusplus
}
#endif
#endif
