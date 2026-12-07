#include "dialogo.h"

#include <allegro5/allegro_primitives.h>
#include <string.h>

#define DIALOGO_COLUNAS 6
#define DIALOGO_LINHAS 2
#define DIALOGO_VELOCIDADE_TEXTO 34.0f
#define DIALOGO_VELOCIDADE_ANIMACAO 4.0f
#define DIALOGO_VELOCIDADE_EXPRESSAO 3.0f

void dialogo_iniciar(Dialogo *dialogo,
                     const DialogoFala *falas,
                     size_t quantidade)
{
    if (!dialogo || !falas || quantidade == 0)
        return;

    dialogo->falas = falas;
    dialogo->quantidade = quantidade;
    dialogo->indice_atual = 0;
    dialogo->animacao = 0.0f;
    dialogo->tempo_texto = 0.0f;
    dialogo->tempo_expressao = 0.0f;
    dialogo->ativo = true;
}

void dialogo_avancar(Dialogo *dialogo)
{
    if (!dialogo || !dialogo->ativo)
        return;

    const char *texto =
        dialogo->falas[dialogo->indice_atual].texto;

    size_t caracteres_visiveis =
        (size_t)(dialogo->tempo_texto *
                 DIALOGO_VELOCIDADE_TEXTO);

    size_t total_caracteres = strlen(texto);

    if (caracteres_visiveis < total_caracteres)
    {
        dialogo->tempo_texto =
            total_caracteres /
            DIALOGO_VELOCIDADE_TEXTO;
        return;
    }

    dialogo->indice_atual++;
    dialogo->tempo_texto = 0.0f;
    dialogo->tempo_expressao = 0.0f;

    if (dialogo->indice_atual >= dialogo->quantidade)
        dialogo->ativo = false;
}

void dialogo_atualizar(Dialogo *dialogo, float delta_tempo)
{
    if (!dialogo || !dialogo->ativo)
        return;

    dialogo->animacao +=
        delta_tempo * DIALOGO_VELOCIDADE_ANIMACAO;

    if (dialogo->animacao > 1.0f)
        dialogo->animacao = 1.0f;

    dialogo->tempo_texto += delta_tempo;
    dialogo->tempo_expressao += delta_tempo;
}

bool dialogo_esta_ativo(const Dialogo *dialogo)
{
    return dialogo && dialogo->ativo;
}

void dialogo_desenhar(const Dialogo *dialogo,
                      ALLEGRO_FONT *fonte,
                      int largura_tela,
                      int altura_tela)
{
    if (!dialogo_esta_ativo(dialogo) ||
        !dialogo->imagem ||
        !fonte)
        return;

    float largura = largura_tela * 0.92f;
    float altura = altura_tela * 0.38f;
    float x = (largura_tela - largura) / 2.0f;
    float y = altura_tela - altura * dialogo->animacao;

    ALLEGRO_COLOR cor_fundo =
        al_map_rgba_f(
            0.0f, 0.0f, 0.0f,
            0.88f * dialogo->animacao
        );

    al_draw_filled_rounded_rectangle(
        x, y,
        x + largura, y + altura,
        14, 14,
        cor_fundo
    );

    al_draw_rounded_rectangle(
        x, y,
        x + largura, y + altura,
        14, 14,
        al_map_rgba_f(
            0.9f, 0.78f, 0.48f,
            dialogo->animacao
        ),
        2.0f
    );

    if (dialogo->animacao < 0.9f)
        return;

    const DialogoFala *fala =
        &dialogo->falas[dialogo->indice_atual];

    int largura_imagem =
        al_get_bitmap_width(dialogo->imagem);
    int altura_imagem =
        al_get_bitmap_height(dialogo->imagem);

    int largura_quadro =
        largura_imagem / DIALOGO_COLUNAS;
    int altura_quadro =
        altura_imagem / DIALOGO_LINHAS;

    int coluna =
        (int)(dialogo->tempo_expressao *
              DIALOGO_VELOCIDADE_EXPRESSAO) %
        DIALOGO_COLUNAS;

    int linha = fala->fala_do_jogador ? 0 : 1;

    float recorte_largura = largura_quadro * 0.68f;
    float recorte_altura = altura_quadro * 0.68f;

    float recorte_x =
        coluna * largura_quadro +
        (largura_quadro - recorte_largura) / 2.0f;

    float recorte_y =
        linha * altura_quadro +
        (altura_quadro - recorte_altura) / 2.0f;

    float retrato_altura = altura * 0.96f;
    float retrato_largura =
        retrato_altura *
        recorte_largura /
        recorte_altura;

    float retrato_x = x + 20.0f;
    float retrato_y =
        y + (altura - retrato_altura) / 2.0f;

    al_draw_tinted_scaled_bitmap(
        dialogo->imagem,
        al_map_rgba_f(
            1.0f, 1.0f, 1.0f,
            dialogo->animacao
        ),
        recorte_x, recorte_y,
        recorte_largura, recorte_altura,
        retrato_x, retrato_y,
        retrato_largura, retrato_altura,
        0
    );

    size_t caracteres_visiveis =
        (size_t)(dialogo->tempo_texto *
                 DIALOGO_VELOCIDADE_TEXTO);

    size_t total_caracteres =
        strlen(fala->texto);

    char trecho[512];

    if (caracteres_visiveis > total_caracteres)
        caracteres_visiveis = total_caracteres;

    if (caracteres_visiveis >= sizeof(trecho))
        caracteres_visiveis = sizeof(trecho) - 1;

    memcpy(trecho, fala->texto, caracteres_visiveis);
    trecho[caracteres_visiveis] = '\0';

    ALLEGRO_COLOR cor_nome =
        fala->fala_do_jogador
        ? al_map_rgb(255, 230, 150)
        : al_map_rgb(170, 225, 255);

    float texto_x =
        x + retrato_largura + 48.0f;

    float largura_texto =
        x + largura - texto_x - 36.0f;

    al_draw_text(
        fonte,
        cor_nome,
        texto_x,
        y + 42,
        0,
        fala->personagem
    );

    al_draw_multiline_text(
        fonte,
        al_map_rgb(255, 255, 255),
        texto_x,
        y + 92,
        largura_texto,
        30,
        0,
        trecho
    );

    al_draw_text(
        fonte,
        al_map_rgb(210, 210, 210),
        x + largura - 48,
        y + altura - 36,
        ALLEGRO_ALIGN_RIGHT,
        "E: continuar"
    );
}
