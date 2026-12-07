#ifndef MONSTRO_H
#define MONSTRO_H

#include <stdbool.h>
#include <allegro5/allegro.h>
#include "personagem/personagem.h"

typedef struct
{
    char nome[50];
    int vida;
    Posicao posicao;
} Inimigo;

void desenhar_monstro(ALLEGRO_BITMAP *monstro,
                      float mundo_x,
                      float ground_y,
                      float camera_x,
                      float background_scale,
                      int frame,
                      bool flip);

void desenhar_sombra_monstro(float mundo_x,
                             float ground_y,
                             float camera_x,
                             float background_scale);

#endif
