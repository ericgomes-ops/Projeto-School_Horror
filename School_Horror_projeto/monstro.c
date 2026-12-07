#include "monstro.h"
#include "config.h"

#include <allegro5/allegro_primitives.h>

void desenhar_monstro(ALLEGRO_BITMAP *monstro,
                      float mundo_x,
                      float ground_y,
                      float camera_x,
                      float background_scale,
                      int frame,
                      bool flip)
{
    int frame_column = frame % MONSTER_COLS;
    int frame_row = frame / MONSTER_COLS;
    int source_x = frame_column * MONSTER_FRAME_W;
    int source_y = frame_row * MONSTER_FRAME_H;
    int source_height = MONSTER_FRAME_H;

    float largura = MONSTER_FRAME_W * MONSTER_SCALE;
    float altura = source_height * MONSTER_HEIGHT_SCALE;
    float tela_x = mundo_x * background_scale - camera_x;

    float margem_inferior =
        (source_height - MONSTER_FEET_Y) * MONSTER_HEIGHT_SCALE;

    float tela_y = ground_y - altura + margem_inferior;

    al_draw_scaled_bitmap(
        monstro,
        source_x, source_y,
        MONSTER_FRAME_W, source_height,
        tela_x, tela_y,
        largura, altura,
        flip ? ALLEGRO_FLIP_HORIZONTAL : 0
    );
}

void desenhar_sombra_monstro(float mundo_x,
                             float ground_y,
                             float camera_x,
                             float background_scale)
{
    float tela_x = mundo_x * background_scale - camera_x;

    al_draw_filled_ellipse(
        tela_x,
        ground_y - 5.0f,
        65.0f,
        12.0f,
        al_map_rgba(0, 0, 0, 110)
    );
}
