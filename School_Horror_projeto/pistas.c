#include "pistas.h"
#include "config.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

static int comparar_pistas_por_ordem(const void *a, const void *b)
{
    const Pista *pista_a = *(const Pista *const *)a;
    const Pista *pista_b = *(const Pista *const *)b;

    if (pista_a->ordem_coleta < pista_b->ordem_coleta)
        return -1;
    if (pista_a->ordem_coleta > pista_b->ordem_coleta)
        return 1;
    if (pista_a->id < pista_b->id)
        return -1;
    if (pista_a->id > pista_b->id)
        return 1;
    return 0;
}

Pista *criar_pistas(int quantidade)
{
    if (quantidade < 2 ||
        (size_t)quantidade > (size_t)-1 / sizeof(Pista))
        return NULL;

    Pista *pistas = malloc((size_t)quantidade * sizeof(Pista));
    if (!pistas)
        return NULL;

    for (int i = 0; i < quantidade; i++)
    {
        // ID fixo usado para salvar, carregar e localizar cada pista.
        pistas[i].id = i + 1;
        snprintf(pistas[i].nome, sizeof(pistas[i].nome),
                 "Pista %d", i + 1);
        snprintf(pistas[i].descricao, sizeof(pistas[i].descricao),
                 "Uma pista encontrada na faculdade.");

        pistas[i].tipo = OBJETO_PISTA;
        pistas[i].posicao.x = 100.0f + i * 100.0f;
        pistas[i].posicao.y = 500.0f;
        pistas[i].coletada = false;
        pistas[i].ordem_coleta = 0;
    }

    pistas[0].tipo = OBJETO_ZONA_AMIGAVEL;
    pistas[0].posicao.x = SAFE_ZONE_X;
    pistas[1].tipo = OBJETO_SAIDA;

    return pistas;
}

void destruir_pistas(Pista *pistas)
{
    free(pistas);
}

int pistas_buscar_por_id(const Pista *pistas, int quantidade, int id)
{
    if (!pistas || quantidade <= 0)
        return -1;

    // BUSCA LINEAR: percorre a lista ate encontrar o ID procurado.
    for (int i = 0; i < quantidade; i++)
    {
        if (pistas[i].id == id)
            return i;
    }

    return -1;
}

bool pistas_salvar(const char *caminho,
                   const Pista *pistas,
                   int quantidade)
{
    if (!caminho || !pistas || quantidade < 0)
        return false;

    if ((size_t)quantidade > (size_t)-1 / sizeof(const Pista *))
        return false;

    const Pista **ordenadas = quantidade > 0
        ? malloc((size_t)quantidade * sizeof(*ordenadas))
        : NULL;
    if (quantidade > 0 && !ordenadas)
        return false;

    int quantidade_coletada = 0;
    for (int i = 0; i < quantidade; i++)
    {
        if (pistas[i].tipo == OBJETO_PISTA && pistas[i].coletada)
            ordenadas[quantidade_coletada++] = &pistas[i];
    }

    if (quantidade_coletada > 1)
    {
        qsort(ordenadas,
              (size_t)quantidade_coletada,
              sizeof(*ordenadas),
              comparar_pistas_por_ordem);
    }

    FILE *arquivo = fopen(caminho, "w");
    if (!arquivo)
    {
        free(ordenadas);
        return false;
    }

    // Grava os IDs na ordem de coleta para reconstruir a pilha e a fila.
    bool sucesso = true;
    for (int i = 0; i < quantidade_coletada; i++)
    {
        if (fprintf(arquivo, "%d\n", ordenadas[i]->id) < 0)
        {
            sucesso = false;
            break;
        }
    }

    free(ordenadas);

    if (fclose(arquivo) != 0)
        sucesso = false;

    return sucesso;
}

ResultadoCarregamentoPistas pistas_carregar(const char *caminho,
                                             Pista *pistas,
                                             int quantidade)
{
    if (!caminho || !pistas || quantidade < 0)
        return PISTAS_CARREGAMENTO_ERRO;

    FILE *arquivo = fopen(caminho, "r");
    if (!arquivo)
    {
        return errno == ENOENT
            ? PISTAS_CARREGAMENTO_ARQUIVO_AUSENTE
            : PISTAS_CARREGAMENTO_ERRO;
    }

    bool *coletadas = quantidade > 0
        ? calloc((size_t)quantidade, sizeof(*coletadas))
        : NULL;
    int *ordens = quantidade > 0
        ? calloc((size_t)quantidade, sizeof(*ordens))
        : NULL;
    if (quantidade > 0 && (!coletadas || !ordens))
    {
        free(coletadas);
        free(ordens);
        fclose(arquivo);
        return PISTAS_CARREGAMENTO_ERRO;
    }

    char linha[64];
    bool sucesso = true;
    int proxima_ordem = 1;
    // Le os IDs salvos e usa a busca linear para encontrar cada pista.
    while (fgets(linha, sizeof(linha), arquivo))
    {
        char *inicio = linha;
        while (isspace((unsigned char)*inicio))
            inicio++;

        if (*inicio == '\0')
            continue;

        errno = 0;
        char *fim;
        long id = strtol(inicio, &fim, 10);
        if (inicio == fim || errno == ERANGE ||
            id < 1 || id > INT_MAX)
        {
            sucesso = false;
            break;
        }

        while (isspace((unsigned char)*fim))
            fim++;
        if (*fim != '\0')
        {
            sucesso = false;
            break;
        }

        int indice = pistas_buscar_por_id(pistas, quantidade, (int)id);
        if (indice >= 0 &&
            pistas[indice].tipo == OBJETO_PISTA &&
            !coletadas[indice])
        {
            coletadas[indice] = true;
            ordens[indice] = proxima_ordem++;
        }
    }

    if (ferror(arquivo))
        sucesso = false;

    if (fclose(arquivo) != 0)
        sucesso = false;

    if (sucesso)
    {
        for (int i = 0; i < quantidade; i++)
        {
            if (pistas[i].tipo == OBJETO_PISTA)
            {
                pistas[i].coletada = coletadas[i];
                pistas[i].ordem_coleta = ordens[i];
            }
        }
    }

    free(coletadas);
    free(ordens);
    return sucesso
        ? PISTAS_CARREGAMENTO_OK
        : PISTAS_CARREGAMENTO_ERRO;
}
