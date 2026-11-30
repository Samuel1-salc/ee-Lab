# STEP 2 — Implementação do módulo de distribuição de patches CUDA

Atue como um engenheiro especialista em CUDA C++, C de alta performance e arquitetura de software modularizada.

Implemente um módulo independente responsável por calcular a distribuição espacial de uma imagem em patches CUDA, preparando a configuração de execução para o futuro kernel Sobel.

IMPORTANTE: O parser já está implementado e funcional. NÃO reescreva, modifique ou substitua sua lógica.

Antes de implementar, inspecione os arquivos existentes, especialmente:

- `parser.c`
- `patch.h`
- `jsmn.h`
- `main.c`, caso exista.
- Makefile ou comandos de compilação existentes.

Entenda as interfaces atuais e preserve a compatibilidade.

## 1. Contexto do parser existente

O parser disponibiliza a seguinte função:

```
int patch_load_json_pinned(
    const char *path,
    double **pixels,
    size_t *width,
    size_t *height,
    size_t *channels
);
```

Ela realiza:

- Leitura do JSON.
- Extração de width e height.
- Extração da quantidade de canais.
- Alocação de memória pinned.
- Conversão dos valores JSON para double.
- Armazenamento dos pixels em um array contíguo.

A entrada possui três canais:

- NIR.
- RED.
- GREEN.

O layout é:

```
Pixel 0: [NIR, RED, GREEN]
Pixel 1: [NIR, RED, GREEN]
Pixel 2: [NIR, RED, GREEN]
```

Os dados estão organizados em row-major e armazenados em memória pinned da CPU.

A função de liberação da memória existente é:

```
patch_free_pinned(pixels);
```

O parser inclui `patch.h`, que já contém a interface relacionada à alocação e liberação da memória pinned.

NÃO alterar essas funções.

NÃO substituir `patch.h`.

NÃO modificar `patch_load_json_pinned`.

## 2. Objetivo do novo módulo

Criar um módulo chamado `patches`, responsável exclusivamente pelo cálculo geométrico da distribuição de trabalho CUDA.

Arquivos:

```
patches.h
patches.cu
```

O módulo deverá receber:

- Largura da imagem.
- Altura da imagem.

E retornar:

- Dimensões do bloco CUDA.
- Quantidade de blocos horizontais.
- Quantidade de blocos verticais.
- Quantidade total de blocos.
- Quantidade total de pixels.

Não realizar parsing.

Não alocar memória para os pixels.

Não copiar dados para a GPU.

Não implementar Sobel ainda.

O objetivo é produzir uma configuração que será consumida pelo próximo módulo, `sobel.c#include "patch.h"
 #define JSMN_STATIC #include "jsmn.h"
 #include <errno.h> #include <stdio.h> #include <stdlib.h> #include <string.h>

static int token_equals(const char *json, const jsmntok_t *t, const char *s) {
    size_t n = strlen(s);
    return t->type == JSMN_STRING && t->end - t->start == n &&
           memcmp(json + t->start, s, n) == 0;
}

static size_t skip_tree(const jsmntok_t *tokens, size_t count, size_t i) {
    size_t end = tokens[i].end;
    ++i;
    while (i < count && tokens[i].start < end) ++i;
    return i;
}

static int find_member(const char *json, const jsmntok_t *tokens, size_t count,
                       const char *name, size_t *value_index) {
    if (count == 0 || tokens[0].type != JSMN_OBJECT) return -1;
    for (size_t i = 1; i + 1 < count && tokens[i].start < tokens[0].end;) {
        size_t value = i + 1;
        if (token_equals(json, &tokens[i], name)) { *value_index = value; return 0; }
        i = skip_tree(tokens, count, value);
    }
    return -1;
}

static int token_size(const char *json, const jsmntok_t *t, size_t *value) {
    char *end = NULL;
    errno = 0;
    unsigned long long n = strtoull(json + t->start, &end, 10);
    if (errno || end != json + t->end || n == 0 || n > (size_t)-1) return -1;
    *value = (size_t)n;
    return 0;
}

int patch_load_json_pinned(const char *path, double **pixels,
                           size_t *width, size_t *height, size_t *channels) {
    FILE *file = NULL; char *json = NULL; jsmntok_t *tokens = NULL;
    size_t token_count, file_size, wi = 0, hi = 0, ci = 0, pi = 0, values;
    int result = -1;
    if (!path || !pixels || !width || !height || !channels) return -1;
    *pixels = NULL; *width = *height = *channels = 0;
    file = fopen(path, "rb");
    if (!file || fseek(file, 0, SEEK_END) != 0) goto done;
    long file_length = ftell(file);
    if (file_length < 0 || fseek(file, 0, SEEK_SET) != 0) goto done;
    file_size = (size_t)file_length;
    json = (char *)malloc(file_size + 1);
    if (!json || fread(json, 1, file_size, file) != file_size) goto done;
    json[file_size] = '\0';

    jsmn_parser parser; jsmn_init(&parser);
    int counted = jsmn_parse(&parser, json, file_size, NULL, 0);
    if (counted <= 0) goto done;
    token_count = (size_t)counted;
    tokens = (jsmntok_t *)malloc(token_count * sizeof(*tokens));
    if (!tokens) goto done;
    jsmn_init(&parser);
    if (jsmn_parse(&parser, json, file_size, tokens, token_count) != counted) goto done;

    if (find_member(json,tokens,token_count,"width",&wi) ||
        find_member(json,tokens,token_count,"height",&hi) ||
        find_member(json,tokens,token_count,"channels",&ci) ||
        find_member(json,tokens,token_count,"pixels",&pi) ||
        token_size(json,&tokens[wi],width) || token_size(json,&tokens[hi],height) ||
        tokens[ci].type != JSMN_ARRAY || tokens[pi].type != JSMN_ARRAY) goto done;

    *channels = tokens[ci].size;
    if (*channels == 0 || *width > (size_t)-1 / *height ||
        *width * *height > (size_t)-1 / *channels) goto done;
    values = *width * *height * *channels;
    if (values > (size_t)-1 / sizeof(double) ||
        patch_allocate_pinned((void **)pixels, values * sizeof(double)) != 0) goto done;

    size_t written = 0;
    for (size_t i = pi + 1; i < token_count && tokens[i].start < tokens[pi].end; ++i) {
        if (tokens[i].type != JSMN_PRIMITIVE) continue;
        char *end = NULL;
        double value = strtod(json + tokens[i].start, &end);
        if (end != json + tokens[i].end || written >= values) goto done;
        (*pixels)[written++] = value;
    }
    if (written != values) goto done;
    result = 0;
done:
    free(tokens); free(json); if (file) fclose(file);
    if (result != 0 && *pixels) { patch_free_pinned(*pixels); *pixels = NULL; }
    return result;
}
u`.

## 3. Configuração global de threads

Criar um arquivo:

```
cuda_config.h
```

Definir as seguintes constantes:

```
#ifndef CUDA_CONFIG_H
#define CUDA_CONFIG_H

#define THREADS_X 32
#define THREADS_Y 8

#define THREADS_PER_BLOCK (THREADS_X * THREADS_Y)

#endif
```

Utilizar configuração inicial de 32×8 threads.

Isso representa:

- 32 threads na dimensão horizontal.
- 8 threads na dimensão vertical.
- 256 threads por bloco.
- 8 warps de 32 threads.

Essas constantes deverão ser compartilhadas futuramente pelo módulo Sobel.

Não criar variáveis globais mutáveis para armazenar as dimensões da imagem ou da grade.

As dimensões devem ser armazenadas em uma estrutura de configuração retornada pela função.

## 4. Estrutura de configuração

Implementar em `patches.h`:

```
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

int calculate_patches(
    size_t width,
    size_t height,
    PatchConfig *config
);

#ifdef __cplusplus
}
#endif

#endif
```

Essa estrutura representa a configuração geométrica da grade CUDA.

A função deverá retornar:

- 0 em caso de sucesso.
- Valor diferente de zero em caso de erro.

O header deve ser compatível com C puro e C++.

\#include "patch.h"

\#define JSMN_STATIC
\#include "jsmn.h"

\#include \<errno.h>
\#include \<stdio.h>
\#include \<stdlib.h>
\#include \<string.h>

static int token_equals(const char \*json, const jsmntok_t \*t, const char \*s) {
size_t n = strlen(s);
return t->type == JSMN_STRING && t->end - t->start == n &&
memcmp(json + t->start, s, n) == 0;
}

static size_t skip_tree(const jsmntok_t \*tokens, size_t count, size_t i) {
size_t end = tokens[i].end;
++i;
while (i < count && tokens[i].start < end) ++i;
return i;
}

static int find_member(const char \*json, const jsmntok_t \*tokens, size_t count,
const char \*name, size_t \*value_index) {
if (count == 0 || tokens[0].type != JSMN_OBJECT) return -1;
for (size_t i = 1; i + 1 < count && tokens[i].start < tokens[0].end;) {
size_t value = i + 1;
if (token_equals(json, &tokens[i], name)) { \*value_index = value; return 0; }
i = skip_tree(tokens, count, value);
}
return -1;
}

static int token_size(const char \*json, const jsmntok_t \*t, size_t \*value) {
char \*end = NULL;
errno = 0;
unsigned long long n = strtoull(json + t->start, &end, 10);
if (errno || end != json + t->end || n == 0 || n > (size_t)-1) return -1;
\*value = (size_t)n;
return 0;
}

int patch_load_json_pinned(const char \*path, double \*\*pixels,
size_t \*width, size_t \*height, size_t \*channels) {
FILE \*file = NULL; char \*json = NULL; jsmntok_t \*tokens = NULL;
size_t token_count, file_size, wi = 0, hi = 0, ci = 0, pi = 0, values;
int result = -1;
if (!path || !pixels || !width || !height || !channels) return -1;
\*pixels = NULL; \*width = \*height = \*channels = 0;
file = fopen(path, "rb");
if (!file || fseek(file, 0, SEEK_END) != 0) goto done;
long file_length = ftell(file);
if (file_length < 0 || fseek(file, 0, SEEK_SET) != 0) goto done;
file_size = (size_t)file_length;
json = (char \*)malloc(file_size + 1);
if (!json || fread(json, 1, file_size, file) != file_size) goto done;
json[file_size] = '\0';

```
jsmn_parser parser; jsmn_init(&parser);
int counted = jsmn_parse(&parser, json, file_size, NULL, 0);
if (counted <= 0) goto done;
token_count = (size_t)counted;
tokens = (jsmntok_t *)malloc(token_count * sizeof(*tokens));
if (!tokens) goto done;
jsmn_init(&parser);
if (jsmn_parse(&parser, json, file_size, tokens, token_count) != counted) goto done;

if (find_member(json,tokens,token_count,"width",&wi) ||
    find_member(json,tokens,token_count,"height",&hi) ||
    find_member(json,tokens,token_count,"channels",&ci) ||
    find_member(json,tokens,token_count,"pixels",&pi) ||
    token_size(json,&tokens[wi],width) || token_size(json,&tokens[hi],height) ||
    tokens[ci].type != JSMN_ARRAY || tokens[pi].type != JSMN_ARRAY) goto done;

*channels = tokens[ci].size;
if (*channels == 0 || *width > (size_t)-1 / *height ||
    *width * *height > (size_t)-1 / *channels) goto done;
values = *width * *height * *channels;
if (values > (size_t)-1 / sizeof(double) ||
    patch_allocate_pinned((void **)pixels, values * sizeof(double)) != 0) goto done;

size_t written = 0;
for (size_t i = pi + 1; i < token_count && tokens[i].start < tokens[pi].end; ++i) {
    if (tokens[i].type != JSMN_PRIMITIVE) continue;
    char *end = NULL;
    double value = strtod(json + tokens[i].start, &end);
    if (end != json + tokens[i].end || written >= values) goto done;
    (*pixels)[written++] = value;
}
if (written != values) goto done;
result = 0;
```

done:
free(tokens); free(json); if (file) fclose(file);
if (result != 0 && \*pixels) { patch_free_pinned(\*pixels); \*pixels = NULL; }
return result;
}

Não expor `dim3` no header público.

## 5. Cálculo automático dos patches

Utilizar divisão inteira com arredondamento para cima.

Quantidade horizontal:

```
GRID_X = ceil(width / THREADS_X)
```

Quantidade vertical:

```
GRID_Y = ceil(height / THREADS_Y)
```

Quantidade total:

```
TOTAL_BLOCKS = GRID_X * GRID_Y
```

Exemplo real:

```
width  = 2305
height = 1847
```

Cálculo horizontal:

```
GRID_X = ceil(2305 / 32)
GRID_X = 73
```

Cálculo vertical:

```
GRID_Y = ceil(1847 / 8)
GRID_Y = 231
```

Total:

```
TOTAL_BLOCKS = 73 * 231
TOTAL_BLOCKS = 16863
```

A grade resultante deverá ser:

```
dim3 grid(73, 231);
dim3 block(32, 8);
```

Total de threads lançadas:

```
16863 * 256 = 4316928
```

O número de pixels reais é:

```
2305 * 1847 = 4257335
```

As threads excedentes nas extremidades serão descartadas futuramente pelo kernel Sobel mediante verificação dos limites da imagem.

## 6. Segurança e validação

Implementar validações rigorosas.

Verificar:

- `width` diferente de zero.
- `height` diferente de zero.
- `config` diferente de NULL.
- Overflow em `width * height`.
- Overflow no cálculo da quantidade total de blocos.
- Limites máximos de dimensões de grid suportados pela GPU.

Para evitar overflow na divisão com arredondamento para cima, preferir:

```
width / THREADS_X + (width % THREADS_X != 0)
```

E:

```
height / THREADS_Y + (height % THREADS_Y != 0)
```

Não utilizar diretamente:

```
(width + THREADS_X - 1) / THREADS_X
```

sem verificar previamente o risco de overflow.

Consultar os limites do dispositivo com:

```
cudaGetDevice()
cudaGetDeviceProperties()
```

Verificar se `grid_x` e `grid_y` podem ser representados pelo tipo utilizado no lançamento CUDA e se respeitam os limites de grid da GPU.

Não assumir que o dispositivo será sempre uma RTX 3050.

Caso não seja possível obter as propriedades da GPU, retornar erro e apresentar diagnóstico.

## 7. Implementação de patches.cu

Implementar a função:

```
extern "C" int calculate_patches(
    size_t width,
    size_t height,
    PatchConfig *config
);
```

Responsabilidades:

1. Validar os parâmetros.
2. Consultar o dispositivo CUDA ativo.
3. Obter suas propriedades.
4. Calcular `block_x` e `block_y`.
5. Calcular `grid_x` e `grid_y`.
6. Calcular `total_pixels`.
7. Calcular `total_blocks`.
8. Validar os limites de execução.
9. Preencher a estrutura PatchConfig.
10. Retornar sucesso ou erro.

Não executar nenhum kernel nesta etapa.

Não alocar memória na GPU.

Não transferir dados.

Não criar patches físicos em memória.

Os patches representam somente regiões lógicas de execução.

## 8. Integração futura com Sobel

A estrutura retornada deverá permitir que o próximo módulo faça:

```
dim3 block(
    config.block_x,
    config.block_y
);

dim3 grid(
    config.grid_x,
    config.grid_y
);

sobelKernel<<<grid, block>>>(...);
```

Dentro do futuro kernel:

```
int x = blockIdx.x * blockDim.x + threadIdx.x;
int y = blockIdx.y * blockDim.y + threadIdx.y;
```

Cada thread será responsável por um pixel.

A verificação:

```
if (x >= width || y >= height) {
    return;
}
```

Deverá impedir acessos fora dos limites da imagem.

Não implementar o kernel Sobel agora.

## 9. Testes

Criar testes para `calculate_patches`.

Utilizar pelo menos os seguintes cenários:

### Teste 1 — Imagem real

```
width = 2305
height = 1847
```

Resultado esperado:

```
block_x = 32
block_y = 8
grid_x = 73
grid_y = 231
total_blocks = 16863
total_pixels = 4257335
```

### Teste 2 — Dimensões múltiplas

```
width = 1024
height = 768
```

Resultado esperado:

```
grid_x = 32
grid_y = 96
total_blocks = 3072
```

### Teste 3 — Dimensões pequenas

```
width = 1
height = 1
```

Resultado esperado:

```
grid_x = 1
grid_y = 1
total_blocks = 1
```

### Teste 4 — Dimensões não múltiplas

```
width = 100
height = 100
```

Resultado esperado:

```
grid_x = 4
grid_y = 13
total_blocks = 52
```

### Teste 5 — Parâmetros inválidos

Testar:

- Width igual a zero.
- Height igual a zero.
- Ponteiro config igual a NULL.
- Dimensões que provoquem overflow.

O módulo deverá rejeitar entradas inválidas sem causar comportamento indefinido.

## 10. Integração com main.c

Se `main.c` existir, integrar o módulo sem modificar o parser.

Fluxo esperado:

```
main.c
   |
   |-- patch_load_json_pinned()
   |       |
   |       |-- pixels (double*)
   |       |-- width
   |       |-- height
   |       |-- channels
   |
   |-- calculate_patches()
   |       |
   |       |-- PatchConfig
   |       |-- grid_x
   |       |-- grid_y
   |       |-- block_x
   |       |-- block_y
   |
   |-- Exibir configuração
   |
   |-- patch_free_pinned(pixels)
```

Não liberar o buffer dentro de `calculate_patches`.

A responsabilidade pela liberação continua sendo do chamador.

Se não existir um main adequado, criar apenas um teste independente para o módulo, sem alterar o parser.

## 11. Compilação

Manter a separação entre C e CUDA.

Compilar os arquivos C com GCC.

Compilar `patches.cu` com NVCC.

Realizar a linkagem final com NVCC para resolver o runtime CUDA.

Preservar o sistema de compilação existente, caso já esteja configurado.

Não adicionar dependências externas desnecessárias.

## 12. Relatório final

Ao concluir, apresentar:

1. Arquivos criados.
2. Arquivos modificados.
3. Confirmação de que o parser permaneceu intacto.
4. Explicação do cálculo dos patches.
5. Configuração final da grade.
6. Resultado dos testes.
7. Comandos de compilação.
8. Comando de execução.
9. Exemplo de integração com o futuro Sobel.

IMPORTANTE: não implementar Shared Memory, não implementar Sobel e não implementar transferência de pixels para a VRAM.

O objetivo deste Step é exclusivamente preparar uma distribuição geométrica correta, validada e modularizada para a futura execução CUDA.
