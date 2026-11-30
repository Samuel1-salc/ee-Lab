# JSON multibanda para CUDA

O exemplo separa o parser JSON em C (`patch_parser.c`) do código CUDA
(`patch.cu`). O parser carrega o arquivo com `fread`, conta tokens com uma
primeira chamada `jsmn_parse(..., NULL, 0)`, aloca a tabela dinâmica de tokens,
extrai as dimensões e os pixels e solicita o buffer de destino pinned ao CUDA.
Os pixels são doubles intercalados por pixel na ordem `[nir, red, green]`.

`patch.cu` oferece uma API C (`patch.h`), aloca o buffer host com
`cudaMallocHost`, copia a matriz para a GPU e calcula NDVI como exemplo.
O programa de exemplo recebe o JSON como primeiro argumento.

`patches.cu` calcula a geometria CUDA usando blocos de `32x8` threads. A API
`calculate_patches()` verifica dimensões, overflow e os limites do dispositivo
ativo, sem alocar ou transferir pixels. `main.c` exibe essa configuração antes
do cálculo NDVI.

Comandos equivalentes para compilar e linkar manualmente, a partir deste
diretório:

```sh
gcc -O2 -Wall -Wextra -std=c11 -c main.c -o main.o
gcc -O2 -Wall -Wextra -std=c11 -c patch_parser.c -o patch_parser.o
nvcc -O2 -c patch.cu -o patch.o
nvcc -O2 -c patches.cu -o patches.o
nvcc main.o patch_parser.o patch.o patches.o -o patch_demo -lcudart
./patch_demo ../results/pixel_matrices/landsat_nir.json
```

Ou use `make` para compilar, `make test` para executar os testes de geometria e
`make clean` para remover os objetos e executáveis. Os casos geométricos que
consultam propriedades do dispositivo são ignorados quando não há GPU CUDA
disponível; as validações de parâmetros continuam sendo executadas. A biblioteca
CUDA Toolkit precisa estar disponível para o `nvcc`.
