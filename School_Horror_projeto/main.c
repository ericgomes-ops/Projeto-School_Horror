#include <stdio.h>

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h>

#include "config.h"
#include "jogo.h"
#include "recursos.h"

static ALLEGRO_FONT *carregar_fonte(void)
{
    ALLEGRO_FONT *font =
        al_load_ttf_font(FONT_PATH, FONT_SIZE, 0);

    if (!font)
    {
        fprintf(stderr,
                "Nao foi possivel carregar a fonte '%s'.\n",
                FONT_PATH);

        font = al_create_builtin_font();
    }

    return font;
}

int main(void)
{
    if (!al_init() ||
        !al_install_keyboard() ||
        !al_init_font_addon() ||
        !al_init_ttf_addon() ||
        !al_init_image_addon() ||
        !al_init_primitives_addon() ||
        !al_install_mouse())
    {
        return 1;
    }

    al_set_new_display_flags(ALLEGRO_FULLSCREEN_WINDOW);
    al_set_new_display_option(ALLEGRO_VSYNC, 1, ALLEGRO_SUGGEST);

    ALLEGRO_DISPLAY *display =
        al_create_display(SCREEN_WIDTH, SCREEN_HEIGHT);

    ALLEGRO_EVENT_QUEUE *queue =
        al_create_event_queue();

    ALLEGRO_TIMER *timer =
        al_create_timer(1.0 / FPS);

    ALLEGRO_FONT *font = carregar_fonte();

    if (!display || !queue || !timer || !font)
    {
        al_destroy_font(font);
        al_destroy_timer(timer);
        al_destroy_event_queue(queue);
        al_destroy_display(display);
        return 1;
    }

    al_set_window_position(display, 200, 200);
    al_set_window_title(display, "School Horror");

    al_register_event_source(
        queue,
        al_get_display_event_source(display));

    al_register_event_source(
        queue,
        al_get_keyboard_event_source());

    al_register_event_source(
        queue,
        al_get_mouse_event_source());

    al_register_event_source(
        queue,
        al_get_timer_event_source(timer));

    Recursos recursos = {0};

    if (!recursos_carregar(&recursos))
    {
        recursos_destruir(&recursos);
        al_destroy_font(font);
        al_destroy_timer(timer);
        al_destroy_event_queue(queue);
        al_destroy_display(display);
        return 1;
    }

    Jogo *jogo =
        jogo_criar(display, queue, timer, font, &recursos);

    if (!jogo)
    {
        recursos_destruir(&recursos);
        al_destroy_font(font);
        al_destroy_timer(timer);
        al_destroy_event_queue(queue);
        al_destroy_display(display);
        return 1;
    }

    jogo_executar(jogo);
    jogo_destruir(jogo);

    recursos_destruir(&recursos);
    al_destroy_font(font);
    al_destroy_timer(timer);
    al_destroy_event_queue(queue);
    al_destroy_display(display);

    return 0;
}
