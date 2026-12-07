#ifndef INVENTARIO_H
#define INVENTARIO_H

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include "estruturas.h"
#include "itens.h"
#include "pistas.h"

void inventario_desenhar(const Item *itens,
                         int quantidade_itens,
                         ALLEGRO_FONT *font,
                         int largura_tela,
                         int altura_tela);

void pistas_desenhar(const Pista *pistas,
                     int quantidade_pistas,
                     ALLEGRO_FONT *font,
                     int largura_tela,
                     int altura_tela);

void pilha_pistas_desenhar(const Pista *pistas,
                           int quantidade_pistas,
                           const Pilha *pilha,
                           ALLEGRO_FONT *font,
                           int largura_tela,
                           int altura_tela);

void fila_pistas_desenhar(const Pista *pistas,
                          int quantidade_pistas,
                          const Fila *fila,
                          ALLEGRO_FONT *font,
                          int largura_tela,
                          int altura_tela);

#endif
