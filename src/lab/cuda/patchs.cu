#include<stdio.h>
#include<stdbool.h>

//extração da imagem
//parser para intitular o json
//extracted para extrair em patchs 256x256
//apos em sobel.cu usar em um loop o extracted para ir separando o vetor em patchs para calcular em partes


#define ALTURA 256
#define LARGURA 256
#define N (ALTURA*LARGURA)

__host__
void *parser(double *vector){}

__global__
double extracted (int *pixels_vector){}