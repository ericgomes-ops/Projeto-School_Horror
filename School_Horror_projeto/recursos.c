#include "recursos.h"

#include "config.h"
#include <stdio.h>
#include <allegro5/allegro_primitives.h>

static ALLEGRO_BITMAP *carregar_bitmap_ou_placeholder(
    const char *caminho,
    int largura,
    int altura,
    ALLEGRO_COLOR cor)
{
    ALLEGRO_BITMAP *bitmap = al_load_bitmap(caminho);

    if (bitmap)
        return bitmap;

    fprintf(stderr,
            "Falha ao carregar '%s'; usando imagem substituta.\n",
            caminho);

    bitmap = al_create_bitmap(largura, altura);
    if (!bitmap)
        return NULL;

    ALLEGRO_BITMAP *anterior = al_get_target_bitmap();
    al_set_target_bitmap(bitmap);
    al_clear_to_color(cor);
    al_set_target_bitmap(anterior);

    return bitmap;
}

bool recursos_carregar(Recursos *recursos)
{
    recursos->personagem_feminino = carregar_bitmap_ou_placeholder(
        "assets/personagemF.png", 1882, 836,
        al_map_rgb(0, 200, 255));
    recursos->personagem_masculino = carregar_bitmap_ou_placeholder(
        "assets/personagemM.png", 2172, 724,
        al_map_rgb(0, 200, 255));

    recursos->monstro = carregar_bitmap_ou_placeholder(
        "assets/monstro_spritesheet_16_frames.png",
        MONSTER_COLS * MONSTER_FRAME_W,
        MONSTER_ROWS * MONSTER_FRAME_H,
        al_map_rgb(180, 0, 180));

    recursos->background_dia = carregar_bitmap_ou_placeholder(
        "assets/Campo_de_Futebol_Dia.png", 2048, 768,
        al_map_rgb(40, 100, 50));
    recursos->background_final_tarde = carregar_bitmap_ou_placeholder(
        "assets/Campo_de_Futebol_Final_Tarde.png", 2048, 768,
        al_map_rgb(120, 70, 50));
    recursos->background_noite = carregar_bitmap_ou_placeholder(
        "assets/Campo_de_Futebol.png", 2048, 768,
        al_map_rgb(20, 30, 60));
    recursos->background_terror = carregar_bitmap_ou_placeholder(
        "assets/Campo_de_Futebol_Terror.png", 2048, 768,
        al_map_rgb(40, 40, 60));
    recursos->background_bloco_aula_dia = carregar_bitmap_ou_placeholder(
        "assets/bloco_de_aula_dia.png", 2138, 736,
        al_map_rgb(80, 90, 120));
    recursos->background_bloco_aula_noite =
        carregar_bitmap_ou_placeholder(
            "assets/bloco_de_aula_noite.png", 2138, 736,
            al_map_rgb(15, 25, 55));
    recursos->background_bloco_aula_terror =
        carregar_bitmap_ou_placeholder(
            "assets/bloco_de_aula_Terror.png", 2172, 724,
            al_map_rgb(45, 10, 10));

    recursos->mapa = carregar_bitmap_ou_placeholder(
        "assets/Mapa.png", 1536, 1024,
        al_map_rgb(24, 38, 50));

    recursos->safe_zone = carregar_bitmap_ou_placeholder(
        "assets/safe_zone.png", 1671, 941,
        al_map_rgb(24, 38, 35));

    recursos->dialogo_masculino = carregar_bitmap_ou_placeholder(
        "assets/dialogoM.png", 2172, 724,
        al_map_rgb(30, 30, 45));

    recursos->dialogo_feminino = carregar_bitmap_ou_placeholder(
        "assets/dialogoF.png", 2172, 724,
        al_map_rgb(30, 30, 45));
    recursos->hud_personagem_masculino = carregar_bitmap_ou_placeholder(
        "assets/hud_personagemM.png", 1536, 1024,
        al_map_rgb(30, 30, 45));
    recursos->hud_personagem_feminino = carregar_bitmap_ou_placeholder(
        "assets/hud_personagemF.png", 1536, 1024,
        al_map_rgb(30, 30, 45));
    recursos->tiro_sprite = carregar_bitmap_ou_placeholder(
        "assets/itens/tiro_animacao.png",
        TIRO_SPRITE_FRAMES * TIRO_SPRITE_FRAME_WIDTH,
        TIRO_SPRITE_FRAME_HEIGHT,
        al_map_rgb(100, 30, 30));
    recursos->tela_carregamento_futebol =
        carregar_bitmap_ou_placeholder(
            "assets/Tela de Carregar_Futebol.png",
            1672,
            941,
            al_map_rgb(15, 25, 55));
    recursos->tela_carregamento_bloco_aula =
        carregar_bitmap_ou_placeholder(
            "assets/Bloco_Aula_carregamento.png",
            1672,
            941,
            al_map_rgb(40, 45, 70));


        
        return recursos->personagem_masculino &&
            recursos->personagem_feminino &&
           recursos->monstro &&
           recursos->background_dia &&
           recursos->background_final_tarde &&
           recursos->background_noite &&
           recursos->background_terror &&
           recursos->background_bloco_aula_dia &&
           recursos->background_bloco_aula_noite &&
           recursos->background_bloco_aula_terror &&
           recursos->mapa &&
           recursos->safe_zone &&
           recursos->dialogo_masculino &&
           recursos->dialogo_feminino &&
           recursos->hud_personagem_masculino &&
           recursos->hud_personagem_feminino &&
           recursos->tiro_sprite &&
           recursos->tela_carregamento_futebol &&
           recursos->tela_carregamento_bloco_aula;
}

void recursos_destruir(Recursos *recursos)
{
    al_destroy_bitmap(recursos->personagem_masculino);
    al_destroy_bitmap(recursos->personagem_feminino);
    al_destroy_bitmap(recursos->monstro);
    al_destroy_bitmap(recursos->background_dia);
    al_destroy_bitmap(recursos->background_final_tarde);
    al_destroy_bitmap(recursos->background_noite);
    al_destroy_bitmap(recursos->background_terror);
    al_destroy_bitmap(recursos->background_bloco_aula_dia);
    al_destroy_bitmap(recursos->background_bloco_aula_noite);
    al_destroy_bitmap(recursos->background_bloco_aula_terror);
    al_destroy_bitmap(recursos->mapa);
    al_destroy_bitmap(recursos->safe_zone);
    al_destroy_bitmap(recursos->dialogo_masculino);
    al_destroy_bitmap(recursos->dialogo_feminino);
    al_destroy_bitmap(recursos->hud_personagem_masculino);
    al_destroy_bitmap(recursos->hud_personagem_feminino);
    al_destroy_bitmap(recursos->tiro_sprite);
    al_destroy_bitmap(recursos->tela_carregamento_futebol);
    al_destroy_bitmap(recursos->tela_carregamento_bloco_aula);

    recursos->personagem_masculino = NULL;
    recursos->personagem_feminino = NULL;
    recursos->monstro = NULL;
    recursos->background_dia = NULL;
    recursos->background_final_tarde = NULL;
    recursos->background_noite = NULL;
    recursos->background_terror = NULL;
    recursos->background_bloco_aula_dia = NULL;
    recursos->background_bloco_aula_noite = NULL;
    recursos->background_bloco_aula_terror = NULL;
    recursos->mapa = NULL;
    recursos->safe_zone = NULL;
    recursos->dialogo_masculino = NULL;
    recursos->dialogo_feminino = NULL;
    recursos->hud_personagem_masculino = NULL;
    recursos->hud_personagem_feminino = NULL;
    recursos->tiro_sprite = NULL;
    recursos->tela_carregamento_futebol = NULL;
    recursos->tela_carregamento_bloco_aula = NULL;
}
