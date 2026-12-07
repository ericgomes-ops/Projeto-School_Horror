#ifndef RECURSOS_H
#define RECURSOS_H

#include <stdbool.h>
#include <allegro5/allegro.h>
#include "config.h"

typedef struct
{
    ALLEGRO_BITMAP *personagem_masculino;
    ALLEGRO_BITMAP *personagem_feminino;
    ALLEGRO_BITMAP *monstro;
    ALLEGRO_BITMAP *background_dia;
    ALLEGRO_BITMAP *background_final_tarde;
    ALLEGRO_BITMAP *background_noite;
    ALLEGRO_BITMAP *background_terror;
    ALLEGRO_BITMAP *background_bloco_aula_dia;
    ALLEGRO_BITMAP *background_bloco_aula_noite;
    ALLEGRO_BITMAP *background_bloco_aula_terror;
    ALLEGRO_BITMAP *mapa;
    ALLEGRO_BITMAP *safe_zone;
    ALLEGRO_BITMAP *dialogo_masculino;
    ALLEGRO_BITMAP *dialogo_feminino;
    ALLEGRO_BITMAP *hud_personagem_masculino;
    ALLEGRO_BITMAP *hud_personagem_feminino;
    ALLEGRO_BITMAP *tiro_sprite;
    ALLEGRO_BITMAP *tela_carregamento_futebol;
    ALLEGRO_BITMAP *tela_carregamento_bloco_aula;
} Recursos;

bool recursos_carregar(Recursos *recursos);
void recursos_destruir(Recursos *recursos);

#endif
