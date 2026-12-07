#ifndef ESTRUTURAS_H
#define ESTRUTURAS_H

#include <stdbool.h>
#include <stddef.h>

typedef struct
{
    int *elementos;
    size_t quantidade;
    size_t capacidade;
} Pilha;

typedef struct
{
    int *elementos;
    size_t inicio;
    size_t quantidade;
    size_t capacidade;
} Fila;

bool pilha_inicializar(Pilha *pilha, size_t capacidade);
void pilha_destruir(Pilha *pilha);
bool pilha_empilhar(Pilha *pilha, int valor);
bool pilha_desempilhar(Pilha *pilha, int *valor);
bool pilha_obter(const Pilha *pilha, size_t indice, int *valor);
size_t pilha_tamanho(const Pilha *pilha);

bool fila_inicializar(Fila *fila, size_t capacidade);
void fila_destruir(Fila *fila);
bool fila_enfileirar(Fila *fila, int valor);
bool fila_desenfileirar(Fila *fila, int *valor);
bool fila_obter(const Fila *fila, size_t indice, int *valor);
size_t fila_tamanho(const Fila *fila);

#endif
