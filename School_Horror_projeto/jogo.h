#ifndef JOGO_H
#define JOGO_H

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include "recursos.h"

typedef struct Jogo Jogo;

Jogo *jogo_criar(ALLEGRO_DISPLAY *display,
                 ALLEGRO_EVENT_QUEUE *queue,
                 ALLEGRO_TIMER *timer,
                 ALLEGRO_FONT *font,
                 Recursos *recursos);

void jogo_executar(Jogo *jogo);
void jogo_destruir(Jogo *jogo);

#endif
