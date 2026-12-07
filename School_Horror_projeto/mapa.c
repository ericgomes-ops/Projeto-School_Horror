#include "mapa.h"
#include <allegro5/allegro_primitives.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct
{
    const char *nome;
    float x;
    float y;
} PontoMapa;

typedef struct
{
    float x;
    float y;
    float largura;
    float altura;
    float escala;
} AreaMapa;

static const PontoMapa pontos_mapa[] =
{
    {"Portaria", 127.0f, 647.0f},
    {"Estacionamento", 293.0f, 577.0f},
    {"Bloco de Aula 1", 189.0f, 391.0f},
    {"Bloco B", 382.0f, 392.0f},
    {"Restaurante Universitario", 391.0f, 215.0f},
    {"Auditorio", 505.0f, 645.0f},
    {"Praca Central", 568.0f, 420.0f},
    {"Quadra Poliesportiva", 663.0f, 219.0f},
    {"Laboratorios", 675.0f, 633.0f},
    {"Bloco D", 770.0f, 370.0f},
    {"Biblioteca", 798.0f, 555.0f},
    {"Residencia Estudantil", 881.0f, 705.0f},
    {"Bloco E", 955.0f, 452.0f},
    {"Bloco C", 955.0f, 230.0f},
    {"Campo de Futebol", 1091.0f, 524.0f}
};

static bool obter_area_mapa(ALLEGRO_BITMAP *imagem,
                            int largura_tela,
                            int altura_tela,
                            AreaMapa *area)
{
    if (!imagem || !area)
        return false;

    float largura_imagem =
        (float)al_get_bitmap_width(imagem);
    float altura_imagem =
        (float)al_get_bitmap_height(imagem);
    float escala_x =
        (largura_tela - 40.0f) / largura_imagem;
    float escala_y =
        (altura_tela - 40.0f) / altura_imagem;

    area->escala = escala_x < escala_y ? escala_x : escala_y;
    if (area->escala <= 0.0f)
        return false;

    area->largura = largura_imagem * area->escala;
    area->altura = altura_imagem * area->escala;
    area->x = (largura_tela - area->largura) / 2.0f;
    area->y = (altura_tela - area->altura) / 2.0f;
    return true;
}

static float ponto_para_mundo(float ponto_x, float largura_mundo)
{
    const float mapa_x_inicio = 75.0f;
    const float mapa_x_fim = 1160.0f;
    float proporcao =
        (ponto_x - mapa_x_inicio) /
        (mapa_x_fim - mapa_x_inicio);

    if (proporcao < 0.0f)
        proporcao = 0.0f;
    if (proporcao > 1.0f)
        proporcao = 1.0f;

    return proporcao * largura_mundo;
}

bool mapa_obter_destino_por_nome(const char *nome,
                                 float largura_mundo,
                                 float *destino_x)
{
    if (!nome || !destino_x || largura_mundo <= 0.0f)
        return false;

    for (size_t i = 0;
         i < sizeof(pontos_mapa) / sizeof(pontos_mapa[0]);
         i++)
    {
        if (strcmp(nome, pontos_mapa[i].nome) == 0)
        {
            *destino_x =
                ponto_para_mundo(pontos_mapa[i].x, largura_mundo);
            return true;
        }
    }

    return false;
}

static size_t encontrar_ponto_atual(float jogador_x,
                                    float largura_mundo)
{
    size_t ponto_proximo = 0;
    float distancia_proxima = fabsf(
        jogador_x -
        ponto_para_mundo(pontos_mapa[0].x, largura_mundo)
    );

    for (size_t i = 1;
         i < sizeof(pontos_mapa) / sizeof(pontos_mapa[0]);
         i++)
    {
        float distancia = fabsf(
            jogador_x -
            ponto_para_mundo(pontos_mapa[i].x, largura_mundo)
        );

        if (distancia < distancia_proxima)
        {
            ponto_proximo = i;
            distancia_proxima = distancia;
        }
    }

    return ponto_proximo;
}

void mapa_desenhar(ALLEGRO_BITMAP *imagem,
                   ALLEGRO_FONT *font,
                   float jogador_x,
                   float largura_mundo,
                   int largura_tela,
                   int altura_tela)
{
    AreaMapa area;
    if (!obter_area_mapa(
            imagem, largura_tela, altura_tela, &area))
        return;

    al_draw_filled_rectangle(
        0, 0, largura_tela, altura_tela,
        al_map_rgba(0, 0, 0, 220)
    );
    al_draw_scaled_bitmap(
        imagem,
        0, 0,
        al_get_bitmap_width(imagem),
        al_get_bitmap_height(imagem),
        area.x, area.y,
        area.largura, area.altura,
        0
    );

    size_t ponto_atual =
        encontrar_ponto_atual(jogador_x, largura_mundo);

    for (size_t i = 0;
         i < sizeof(pontos_mapa) / sizeof(pontos_mapa[0]);
         i++)
    {
        float marcador_x = area.x + pontos_mapa[i].x * area.escala;
        float marcador_y = area.y + pontos_mapa[i].y * area.escala;
        ALLEGRO_COLOR cor = i == ponto_atual
            ? al_map_rgb(70, 255, 120)
            : al_map_rgb(255, 210, 70);

        al_draw_circle(marcador_x, marcador_y, 18.0f, cor, 3.0f);
    }

    al_draw_filled_rectangle(
        area.x + 20.0f,
        area.y + area.altura - 72.0f,
        area.x + area.largura - 20.0f,
        area.y + area.altura - 20.0f,
        al_map_rgba(0, 0, 0, 210)
    );
    al_draw_textf(
        font,
        al_map_rgb(255, 255, 255),
        area.x + 35.0f,
        area.y + area.altura - 63.0f,
        0,
        "Posicao aproximada: %s | corredor: %.0f / %.0f",
        pontos_mapa[ponto_atual].nome,
        jogador_x,
        largura_mundo
    );
    al_draw_text(
        font,
        al_map_rgb(255, 220, 120),
        area.x + 35.0f,
        area.y + area.altura - 36.0f,
        0,
        "Clique em um ponto amarelo para teleportar | M fecha o mapa"
    );
}

bool mapa_processar_clique(ALLEGRO_BITMAP *imagem,
                           int mouse_x,
                           int mouse_y,
                           int largura_tela,
                           int altura_tela,
                           float largura_mundo,
                           float *destino_x,
                           char *nome_destino,
                           size_t tamanho_nome)
{
    AreaMapa area;
    if (!destino_x ||
        !obter_area_mapa(
            imagem, largura_tela, altura_tela, &area))
        return false;

    float imagem_x = (mouse_x - area.x) / area.escala;
    float imagem_y = (mouse_y - area.y) / area.escala;
    float raio_clique = 30.0f;
    float raio_clique_quadrado = raio_clique * raio_clique;

    for (size_t i = 0;
         i < sizeof(pontos_mapa) / sizeof(pontos_mapa[0]);
         i++)
    {
        float distancia_x = imagem_x - pontos_mapa[i].x;
        float distancia_y = imagem_y - pontos_mapa[i].y;

        if (distancia_x * distancia_x +
                distancia_y * distancia_y <= raio_clique_quadrado)
        {
            *destino_x =
                ponto_para_mundo(pontos_mapa[i].x, largura_mundo);
            if (nome_destino && tamanho_nome > 0)
            {
                snprintf(
                    nome_destino,
                    tamanho_nome,
                    "%s",
                    pontos_mapa[i].nome
                );
            }
            return true;
        }
    }

    return false;
}
