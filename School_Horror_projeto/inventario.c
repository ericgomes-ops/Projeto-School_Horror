#include "inventario.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <allegro5/allegro_primitives.h>

static int comparar_pistas_por_nome(const void *a, const void *b)
{
    const Pista *pista_a = *(const Pista *const *)a;
    const Pista *pista_b = *(const Pista *const *)b;
    return strcmp(pista_a->nome, pista_b->nome);
}

void inventario_desenhar(const Item *itens,
                         int quantidade_itens,
                         ALLEGRO_FONT *font,
                         int largura_tela,
                         int altura_tela)
{
    al_clear_to_color(al_map_rgba(0, 0, 0, 220));

    float painel_largura = largura_tela * 0.72f;
    float painel_altura = altura_tela * 0.78f;
    float painel_x = (largura_tela - painel_largura) / 2.0f;
    float painel_y = (altura_tela - painel_altura) / 2.0f;

    al_draw_filled_rounded_rectangle(
        painel_x, painel_y,
        painel_x + painel_largura, painel_y + painel_altura,
        12.0f, 12.0f,
        al_map_rgb(28, 25, 31)
    );
    al_draw_rounded_rectangle(
        painel_x, painel_y,
        painel_x + painel_largura, painel_y + painel_altura,
        12.0f, 12.0f,
        al_map_rgb(190, 160, 110), 3.0f
    );

    al_draw_text(
        font,
        al_map_rgb(245, 220, 175),
        largura_tela / 2.0f,
        painel_y + 28.0f,
        ALLEGRO_ALIGN_CENTRE,
        "INVENTARIO"
    );

    int itens_equipados = 0;
    float texto_y = painel_y + 90.0f;
    float limite_y = painel_y + painel_altura - 70.0f;

    for (int i = 0; itens && i < quantidade_itens; i++)
    {
        if (!itens[i].equipado)
            continue;

        itens_equipados++;
        if (texto_y + 88.0f > limite_y)
            continue;

        float texto_x = painel_x + 36.0f;
        if (itens[i].imagem)
        {
            item_desenhar_icone(
                &itens[i],
                painel_x + 36.0f,
                texto_y,
                88.0f,
                88.0f
            );
            texto_x = painel_x + 140.0f;
        }

        al_draw_textf(
            font,
            al_map_rgb(255, 230, 160),
            texto_x,
            texto_y + 14.0f,
            0,
            "%s",
            itens[i].nome
        );
        al_draw_textf(
            font,
            al_map_rgb(220, 220, 220),
            texto_x,
            texto_y + 44.0f,
            0,
            "%s",
            itens[i].descricao
        );
        texto_y += 104.0f;
    }

    if (itens_equipados == 0)
    {
        al_draw_text(
            font,
            al_map_rgb(220, 220, 220),
            largura_tela / 2.0f,
            painel_y + 150.0f,
            ALLEGRO_ALIGN_CENTRE,
            "Nenhum item equipado."
        );
    }

    al_draw_text(
        font,
        al_map_rgb(190, 190, 190),
        largura_tela / 2.0f,
        painel_y + painel_altura - 76.0f,
        ALLEGRO_ALIGN_CENTRE,
        "Use B na zona segura para alterar os itens equipados"
    );
    al_draw_text(
        font,
        al_map_rgb(190, 190, 190),
        largura_tela / 2.0f,
        painel_y + painel_altura - 48.0f,
        ALLEGRO_ALIGN_CENTRE,
        "Pressione I para fechar"
    );
}

void pistas_desenhar(const Pista *pistas,
                     int quantidade_pistas,
                     ALLEGRO_FONT *font,
                     int largura_tela,
                     int altura_tela)
{
    al_clear_to_color(al_map_rgba(0, 0, 0, 220));

    float painel_largura = largura_tela * 0.72f;
    float painel_altura = altura_tela * 0.78f;
    float painel_x = (largura_tela - painel_largura) / 2.0f;
    float painel_y = (altura_tela - painel_altura) / 2.0f;

    al_draw_filled_rounded_rectangle(
        painel_x, painel_y,
        painel_x + painel_largura, painel_y + painel_altura,
        12.0f, 12.0f,
        al_map_rgb(28, 25, 31)
    );
    al_draw_rounded_rectangle(
        painel_x, painel_y,
        painel_x + painel_largura, painel_y + painel_altura,
        12.0f, 12.0f,
        al_map_rgb(190, 160, 110), 3.0f
    );

    al_draw_text(
        font,
        al_map_rgb(245, 220, 175),
        largura_tela / 2.0f,
        painel_y + 28.0f,
        ALLEGRO_ALIGN_CENTRE,
        "PISTAS ENCONTRADAS"
    );

    int pistas_encontradas = 0;
    float texto_y = painel_y + 90.0f;
    float limite_y = painel_y + painel_altura - 70.0f;
    const Pista **pistas_ordenadas = NULL;

    if (pistas && quantidade_pistas > 0)
    {
        pistas_ordenadas =
            malloc((size_t)quantidade_pistas * sizeof(*pistas_ordenadas));
        if (!pistas_ordenadas)
        {
            fprintf(stderr,
                    "Nao foi possivel ordenar a lista de pistas.\n");
            return;
        }

        for (int i = 0; i < quantidade_pistas; i++)
        {
            if (pistas[i].coletada &&
                pistas[i].tipo == OBJETO_PISTA)
            {
                pistas_ordenadas[pistas_encontradas++] = &pistas[i];
            }
        }

        // ORDENACAO: ordena apenas ponteiros temporarios, preservando a lista do jogo.
        qsort(pistas_ordenadas,
              (size_t)pistas_encontradas,
              sizeof(*pistas_ordenadas),
              comparar_pistas_por_nome);
    }

    for (int i = 0; i < pistas_encontradas; i++)
    {
        if (texto_y + 42.0f > limite_y)
            continue;

        al_draw_textf(
            font,
            al_map_rgb(255, 230, 160),
            painel_x + 36.0f,
            texto_y,
            0,
            "%s",
            pistas_ordenadas[i]->nome
        );
        al_draw_textf(
            font,
            al_map_rgb(220, 220, 220),
            painel_x + 36.0f,
            texto_y + 28.0f,
            0,
            "%s",
            pistas_ordenadas[i]->descricao
        );
        texto_y += 64.0f;
    }

    if (pistas_encontradas == 0)
    {
        al_draw_text(
            font,
            al_map_rgb(220, 220, 220),
            largura_tela / 2.0f,
            painel_y + 150.0f,
            ALLEGRO_ALIGN_CENTRE,
            "Nenhuma pista coletada ainda."
        );
    }

    free(pistas_ordenadas);

    al_draw_text(
        font,
        al_map_rgb(190, 190, 190),
        largura_tela / 2.0f,
        painel_y + painel_altura - 48.0f,
        ALLEGRO_ALIGN_CENTRE,
        "P fecha | V: ecos (pilha) | Q: fila de investigacao"
    );
}

static void desenhar_pistas_em_estrutura(const Pista *pistas,
                                        int quantidade_pistas,
                                        const Pilha *pilha,
                                        const Fila *fila,
                                        ALLEGRO_FONT *font,
                                        int largura_tela,
                                        int altura_tela,
                                        bool usar_pilha)
{
    al_clear_to_color(al_map_rgba(0, 0, 0, 220));

    float painel_largura = largura_tela * 0.72f;
    float painel_altura = altura_tela * 0.78f;
    float painel_x = (largura_tela - painel_largura) / 2.0f;
    float painel_y = (altura_tela - painel_altura) / 2.0f;

    al_draw_filled_rounded_rectangle(
        painel_x, painel_y,
        painel_x + painel_largura, painel_y + painel_altura,
        12.0f, 12.0f,
        al_map_rgb(28, 25, 31)
    );
    al_draw_rounded_rectangle(
        painel_x, painel_y,
        painel_x + painel_largura, painel_y + painel_altura,
        12.0f, 12.0f,
        al_map_rgb(190, 160, 110), 3.0f
    );

    al_draw_text(
        font,
        al_map_rgb(245, 220, 175),
        largura_tela / 2.0f,
        painel_y + 28.0f,
        ALLEGRO_ALIGN_CENTRE,
        usar_pilha
            ? "ECO DAS PISTAS - PILHA (LIFO)"
            : "FILA DE INVESTIGACAO (FIFO)"
    );

    size_t quantidade = usar_pilha
        ? pilha_tamanho(pilha)
        : fila_tamanho(fila);
    float texto_y = painel_y + 90.0f;
    float limite_y = painel_y + painel_altura - 105.0f;
    size_t exibidas = 0;

    for (size_t i = 0; i < quantidade; i++)
    {
        int id;
        bool encontrada = usar_pilha
            ? pilha_obter(pilha, i, &id)
            : fila_obter(fila, i, &id);
        if (!encontrada)
            break;

        int indice = pistas_buscar_por_id(
            pistas,
            quantidade_pistas,
            id
        );
        if (indice < 0 || !pistas[indice].coletada)
            continue;

        if (texto_y + 42.0f > limite_y)
            break;

        al_draw_textf(
            font,
            al_map_rgb(255, 230, 160),
            painel_x + 36.0f,
            texto_y,
            0,
            "%zu. %s",
            i + 1,
            pistas[indice].nome
        );
        al_draw_text(
            font,
            al_map_rgb(220, 220, 220),
            painel_x + 36.0f,
            texto_y + 28.0f,
            0,
            pistas[indice].descricao
        );
        texto_y += 64.0f;
        exibidas++;
    }

    if (quantidade == 0)
    {
        al_draw_text(
            font,
            al_map_rgb(220, 220, 220),
            largura_tela / 2.0f,
            painel_y + 150.0f,
            ALLEGRO_ALIGN_CENTRE,
            usar_pilha
                ? "Nenhum eco de pista para lembrar."
                : "Nenhuma pista aguardando investigacao."
        );
    }
    else if (exibidas < quantidade)
    {
        al_draw_textf(
            font,
            al_map_rgb(190, 190, 190),
            painel_x + 36.0f,
            limite_y,
            0,
            "... e mais %zu pista(s)",
            quantidade - exibidas
        );
    }

    al_draw_text(
        font,
        al_map_rgb(190, 190, 190),
        largura_tela / 2.0f,
        painel_y + painel_altura - 72.0f,
        ALLEGRO_ALIGN_CENTRE,
        usar_pilha
            ? "ENTER: esquecer o eco mais recente | V: fechar"
            : "ENTER: investigar a pista mais antiga | Q: fechar"
    );
}

void pilha_pistas_desenhar(const Pista *pistas,
                           int quantidade_pistas,
                           const Pilha *pilha,
                           ALLEGRO_FONT *font,
                           int largura_tela,
                           int altura_tela)
{
    desenhar_pistas_em_estrutura(
        pistas,
        quantidade_pistas,
        pilha,
        NULL,
        font,
        largura_tela,
        altura_tela,
        true
    );
}

void fila_pistas_desenhar(const Pista *pistas,
                          int quantidade_pistas,
                          const Fila *fila,
                          ALLEGRO_FONT *font,
                          int largura_tela,
                          int altura_tela)
{
    desenhar_pistas_em_estrutura(
        pistas,
        quantidade_pistas,
        NULL,
        fila,
        font,
        largura_tela,
        altura_tela,
        false
    );
}