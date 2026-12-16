#include "patch.h"

#include <cuda_runtime.h>
#include <stddef.h>

#define cudaCheckError(call) do { \
    cudaError_t error__ = (call); \
    if (error__ != cudaSuccess) return (int)error__; \
} while (0)

extern "C" int patch_allocate_pinned(void **buffer, size_t bytes) {
    if (buffer == NULL || bytes == 0) return (int)cudaErrorInvalidValue;
    *buffer = NULL;
    return (int)cudaMallocHost(buffer, bytes);
}

extern "C" void patch_free_pinned(void *buffer) {
    if (buffer != NULL) (void)cudaFreeHost(buffer);
}

__global__ static void ndvi_kernel(const double *pixels, double *ndvi,
                                   size_t pixel_count) {
    size_t i = (size_t)blockIdx.x * blockDim.x + threadIdx.x;
    if (i < pixel_count) {
        double nir = pixels[i * 3];
        double red = pixels[i * 3 + 1];
        double denominator = nir + red;
        ndvi[i] = denominator == 0.0 ? 0.0 : (nir - red) / denominator;
    }
}

extern "C" int patch_compute_ndvi(const double *pinned_pixels,
                                  size_t pixel_count, double *host_ndvi) {
    if (pinned_pixels == NULL || host_ndvi == NULL || pixel_count == 0)
        return (int)cudaErrorInvalidValue;
    if (pixel_count > (size_t)-1 / (3 * sizeof(double)))
        return (int)cudaErrorInvalidValue;

    double *device_pixels = NULL;
    double *device_ndvi = NULL;
    size_t input_bytes = pixel_count * 3 * sizeof(double);
    size_t output_bytes = pixel_count * sizeof(double);
    cudaError_t status = cudaMalloc((void **)&device_pixels, input_bytes);
    if (status != cudaSuccess) return (int)status;
    status = cudaMalloc((void **)&device_ndvi, output_bytes);
    if (status != cudaSuccess) { cudaFree(device_pixels); return (int)status; }
    status = cudaMemcpy(device_pixels, pinned_pixels, input_bytes, cudaMemcpyHostToDevice);
    if (status != cudaSuccess) goto cleanup;

    {
        const int threads = 256;
        const int blocks = (int)((pixel_count + threads - 1) / threads);
        ndvi_kernel<<<blocks, threads>>>(device_pixels, device_ndvi, pixel_count);
    }
    status = cudaGetLastError();
    if (status != cudaSuccess) goto cleanup;
    status = cudaDeviceSynchronize();
    if (status != cudaSuccess) goto cleanup;
    status = cudaMemcpy(host_ndvi, device_ndvi, output_bytes, cudaMemcpyDeviceToHost);

cleanup:
    cudaFree(device_pixels);
    cudaFree(device_ndvi);
    return (int)status;
}
