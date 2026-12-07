#ifndef MAPA_H
#define MAPA_H

#include <stdbool.h>
#include <stddef.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

void mapa_desenhar(ALLEGRO_BITMAP *imagem,
                   ALLEGRO_FONT *font,
                   float jogador_x,
                   float largura_mundo,
                   int largura_tela,
                   int altura_tela);
bool mapa_obter_destino_por_nome(const char *nome,
                                 float largura_mundo,
                                 float *destino_x);
bool mapa_processar_clique(ALLEGRO_BITMAP *imagem,
                           int mouse_x,
                           int mouse_y,
                           int largura_tela,
                           int altura_tela,
                           float largura_mundo,
                           float *destino_x,
                           char *nome_destino,
                           size_t tamanho_nome);

#endif
