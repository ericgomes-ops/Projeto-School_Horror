#ifndef MENU_H
#define MENU_H

#include <stdbool.h>
#include <stddef.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

typedef enum
{
    PERSONAGEM_MASCULINO,
    PERSONAGEM_FEMININO
} GeneroPersonagem;

bool menu_exibir(ALLEGRO_EVENT_QUEUE *queue,
                 ALLEGRO_FONT *font);
bool menu_selecionar_genero(ALLEGRO_EVENT_QUEUE *queue,
                            ALLEGRO_BITMAP *dialogo_masculino,
                            ALLEGRO_BITMAP *dialogo_feminino,
                            ALLEGRO_FONT *font,
                            GeneroPersonagem *genero);
bool menu_informar_nome(ALLEGRO_EVENT_QUEUE *queue,
                        ALLEGRO_FONT *font,
                        char *nome,
                        size_t tamanho_nome);

#endif
