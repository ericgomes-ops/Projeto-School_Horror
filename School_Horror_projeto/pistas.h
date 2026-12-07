#ifndef PISTAS_H
#define PISTAS_H

#include <stdbool.h>
#include "personagem/personagem.h"

typedef enum
{
    OBJETO_PISTA,
    OBJETO_ZONA_AMIGAVEL,
    OBJETO_SAIDA
} TipoObjeto;

typedef struct
{
    int id;
    char nome[50];
    char descricao[100];
    TipoObjeto tipo;
    Posicao posicao;
    bool coletada;
    int ordem_coleta;
} Pista;

typedef enum
{
    PISTAS_CARREGAMENTO_OK,
    PISTAS_CARREGAMENTO_ARQUIVO_AUSENTE,
    PISTAS_CARREGAMENTO_ERRO
} ResultadoCarregamentoPistas;

Pista *criar_pistas(int quantidade);
void destruir_pistas(Pista *pistas);
int pistas_buscar_por_id(const Pista *pistas, int quantidade, int id);
bool pistas_salvar(const char *caminho,
                   const Pista *pistas,
                   int quantidade);
ResultadoCarregamentoPistas pistas_carregar(const char *caminho,
                                             Pista *pistas,
                                             int quantidade);

#endif
