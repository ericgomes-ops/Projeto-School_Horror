#include "estruturas.h"

#include <stdint.h>
#include <stdlib.h>

static bool capacidade_valida(size_t capacidade)
{
    return capacidade > 0 &&
           capacidade <= SIZE_MAX / sizeof(int);
}

bool pilha_inicializar(Pilha *pilha, size_t capacidade)
{
    if (!pilha)
        return false;

    pilha->elementos = NULL;
    pilha->quantidade = 0;
    pilha->capacidade = 0;
    if (!capacidade_valida(capacidade))
        return false;

    pilha->elementos = malloc(capacidade * sizeof(*pilha->elementos));
    if (!pilha->elementos)
        return false;

    pilha->capacidade = capacidade;
    return true;
}

void pilha_destruir(Pilha *pilha)
{
    if (!pilha)
        return;

    free(pilha->elementos);
    pilha->elementos = NULL;
    pilha->quantidade = 0;
    pilha->capacidade = 0;
}

bool pilha_empilhar(Pilha *pilha, int valor)
{
    if (!pilha || !pilha->elementos ||
        pilha->quantidade >= pilha->capacidade)
        return false;

    pilha->elementos[pilha->quantidade++] = valor;
    return true;
}

bool pilha_desempilhar(Pilha *pilha, int *valor)
{
    if (!pilha || !pilha->elementos ||
        pilha->quantidade == 0)
        return false;

    pilha->quantidade--;
    if (valor)
        *valor = pilha->elementos[pilha->quantidade];
    return true;
}

bool pilha_obter(const Pilha *pilha, size_t indice, int *valor)
{
    if (!pilha || !valor || !pilha->elementos ||
        indice >= pilha->quantidade)
        return false;

    *valor = pilha->elementos[pilha->quantidade - indice - 1];
    return true;
}

size_t pilha_tamanho(const Pilha *pilha)
{
    return pilha ? pilha->quantidade : 0;
}

bool fila_inicializar(Fila *fila, size_t capacidade)
{
    if (!fila)
        return false;

    fila->elementos = NULL;
    fila->inicio = 0;
    fila->quantidade = 0;
    fila->capacidade = 0;
    if (!capacidade_valida(capacidade))
        return false;

    fila->elementos = malloc(capacidade * sizeof(*fila->elementos));
    if (!fila->elementos)
        return false;

    fila->capacidade = capacidade;
    return true;
}

void fila_destruir(Fila *fila)
{
    if (!fila)
        return;

    free(fila->elementos);
    fila->elementos = NULL;
    fila->inicio = 0;
    fila->quantidade = 0;
    fila->capacidade = 0;
}

bool fila_enfileirar(Fila *fila, int valor)
{
    if (!fila || !fila->elementos ||
        fila->quantidade >= fila->capacidade)
        return false;

    size_t indice = fila->inicio + fila->quantidade;
    if (indice >= fila->capacidade)
        indice -= fila->capacidade;

    fila->elementos[indice] = valor;
    fila->quantidade++;
    return true;
}

bool fila_desenfileirar(Fila *fila, int *valor)
{
    if (!fila || !fila->elementos ||
        fila->quantidade == 0)
        return false;

    if (valor)
        *valor = fila->elementos[fila->inicio];

    fila->inicio++;
    if (fila->inicio == fila->capacidade)
        fila->inicio = 0;
    fila->quantidade--;
    return true;
}

bool fila_obter(const Fila *fila, size_t indice, int *valor)
{
    if (!fila || !valor || !fila->elementos ||
        indice >= fila->quantidade)
        return false;

    size_t posicao = fila->inicio + indice;
    if (posicao >= fila->capacidade)
        posicao -= fila->capacidade;

    *valor = fila->elementos[posicao];
    return true;
}

size_t fila_tamanho(const Fila *fila)
{
    return fila ? fila->quantidade : 0;
}
