#ifndef DIALOGO_H
#define DIALOGO_H

#include <stdbool.h>
#include <stddef.h>

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

typedef struct
{
    const char *personagem;
    const char *texto;
    bool fala_do_jogador;
} DialogoFala;

typedef struct
{
    const DialogoFala *falas;
    size_t quantidade;
    size_t indice_atual;
    float animacao;
    float tempo_texto;
    float tempo_expressao;
    bool ativo;
    ALLEGRO_BITMAP *imagem;
} Dialogo;

void dialogo_iniciar(Dialogo *dialogo,
                     const DialogoFala *falas,
                     size_t quantidade);
void dialogo_avancar(Dialogo *dialogo);
void dialogo_atualizar(Dialogo *dialogo, float delta_tempo);
bool dialogo_esta_ativo(const Dialogo *dialogo);
void dialogo_desenhar(const Dialogo *dialogo,
                      ALLEGRO_FONT *fonte,
                      int largura_tela,
                      int altura_tela);

#endif
