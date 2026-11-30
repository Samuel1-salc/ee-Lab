# Repository Guidelines

## Project Structure & Module Organization

This directory contains a small C/CUDA example that reads multiband pixel data from JSON and computes NDVI. `main.c` is the command-line entry point, `patch_parser.c` and `jsmn.h` handle JSON parsing, and `patch.cu` with `patch.h` exposes the CUDA operation. `makefile` builds the example; `README.md` documents the data format and usage. `extract.ipynb` is an exploratory notebook. `patchs.cu`, `patchs.cuh`, `patch.cu`, and related files are experimental variants; keep reusable parser and CUDA interfaces in their dedicated source/header files. There is no dedicated test directory or automated test suite.

## Build, Test, and Development Commands

- `make` builds `patch_demo` from the C and CUDA sources.
- `./patch_demo ../results/pixel_matrices/landsat_nir.json` runs the example on an input JSON file.
- `make clean` removes object files and the executable.

The build requires a C compiler and CUDA Toolkit with `nvcc` and CUDA runtime libraries available. Override `CC`, `NVCC`, `CFLAGS`, or `CUDAFLAGS` on the `make` command line when needed. After code changes, rebuild with `make` and run the example against a representative input; inspect notebook changes interactively in Jupyter.

## Coding Style & Naming Conventions

Use four-space indentation, descriptive `snake_case` names for C functions and variables, and `PascalCase` only for types if needed. Keep C code compatible with C11 and compile cleanly with the existing `-Wall -Wextra` flags. Use `.cuh`/`.cu` for CUDA-specific declarations and implementation, and `.h` for interfaces shared with C. Keep CUDA calculations on the device and avoid copying full datasets to the host for inspection.

## Testing Guidelines

No test framework or coverage target is configured. For parser changes, try valid input and malformed or truncated JSON. For CUDA changes, run the sample and check dimensions and NDVI output against a small known input. Do not commit generated binaries, object files, notebook checkpoints, or caches.

## Commit & Pull Request Guidelines

Recent history uses short, informal commit subjects, usually lowercase. Write a concise imperative summary, such as `fix json dimension parsing`. Pull requests should explain the behavior changed, list affected C/CUDA files, provide build and run results, and identify any required input data or CUDA Toolkit assumptions. Include sample output when it helps explain a result.
