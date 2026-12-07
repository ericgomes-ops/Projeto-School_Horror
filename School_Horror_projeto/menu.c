#include "menu.h"
#include "config.h"

#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h>
#include <string.h>

static void desenhar_menu(ALLEGRO_FONT *font,
                          ALLEGRO_FONT *titulo_font,
                          int opcao_menu)
{
    int largura_tela = al_get_display_width(al_get_current_display());
    al_clear_to_color(al_map_rgb(8, 10, 14));

    al_draw_filled_rectangle(
        largura_tela / 2.0f - 180,
        495,
        largura_tela / 2.0f + 180,
        499,
        al_map_rgb(150, 35, 35)
    );

    al_draw_text(
        titulo_font,
        al_map_rgb(220, 55, 55),
        largura_tela / 2.0f,
        260,
        ALLEGRO_ALIGN_CENTRE,
        "SCHOOL HORROR"
    );

    al_draw_text(
        font,
        al_map_rgb(190, 190, 190),
        largura_tela / 2.0f,
        350,
        ALLEGRO_ALIGN_CENTRE,
        "A noite ainda nao terminou..."
    );

    al_draw_text(
        font,
        opcao_menu == 0
            ? al_map_rgb(255, 230, 190)
            : al_map_rgb(130, 130, 130),
        largura_tela / 2.0f,
        535,
        ALLEGRO_ALIGN_CENTRE,
        opcao_menu == 0
            ? ">  NOVO JOGO  <"
            : "NOVO JOGO"
    );

    al_draw_text(
        font,
        opcao_menu == 1
            ? al_map_rgb(255, 230, 190)
            : al_map_rgb(130, 130, 130),
        largura_tela / 2.0f,
        585,
        ALLEGRO_ALIGN_CENTRE,
        opcao_menu == 1
            ? ">  SAIR  <"
            : "SAIR"
    );

    al_draw_text(
        font,
        al_map_rgb(150, 150, 150),
        largura_tela / 2.0f,
        700,
        ALLEGRO_ALIGN_CENTRE,
        "Use as setas para escolher e Enter para confirmar"
    );

    al_flip_display();
}

bool menu_exibir(ALLEGRO_EVENT_QUEUE *queue,
                 ALLEGRO_FONT *font)
{
    ALLEGRO_FONT *titulo_font =
        al_load_ttf_font(FONT_PATH, 64, 0);

    if (!titulo_font)
        titulo_font = font;

    int opcao_menu = 0;
    bool executando = true;
    bool iniciar_jogo = false;
    desenhar_menu(
        font,
        titulo_font,
        opcao_menu
    );

    while (executando && !iniciar_jogo)
    {
        ALLEGRO_EVENT event;
        al_wait_for_event(queue, &event);

        if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE ||
            (event.type == ALLEGRO_EVENT_KEY_DOWN &&
             event.keyboard.keycode == ALLEGRO_KEY_ESCAPE))
        {
            executando = false;
        }
        else if (event.type == ALLEGRO_EVENT_KEY_DOWN)
        {
            if (event.keyboard.keycode == ALLEGRO_KEY_UP ||
                event.keyboard.keycode == ALLEGRO_KEY_W)
            {
                opcao_menu = (opcao_menu + 1) % 2;
                desenhar_menu(font, titulo_font, opcao_menu);
            }

            if (event.keyboard.keycode == ALLEGRO_KEY_DOWN ||
                event.keyboard.keycode == ALLEGRO_KEY_S)
            {
                opcao_menu = (opcao_menu + 1) % 2;
                desenhar_menu(font, titulo_font, opcao_menu);
            }

            if (event.keyboard.keycode == ALLEGRO_KEY_ENTER ||
                event.keyboard.keycode == ALLEGRO_KEY_SPACE)
            {
                if (opcao_menu == 0)
                    iniciar_jogo = true;
                else
                    executando = false;
            }
        }

    }

    if (titulo_font != font)
        al_destroy_font(titulo_font);

    return iniciar_jogo;
}

static void desenhar_retrato_genero(ALLEGRO_BITMAP *imagem,
                                    float centro_x,
                                    float topo_y)
{
    if (!imagem)
        return;

    int quadro_largura = al_get_bitmap_width(imagem) / 6;
    int quadro_altura = al_get_bitmap_height(imagem) / 2;

    al_draw_scaled_bitmap(
        imagem,
        0, 0,
        quadro_largura, quadro_altura,
        centro_x - 110.0f,
        topo_y,
        220.0f, 220.0f,
        0
    );
}

static void desenhar_opcao_genero(ALLEGRO_BITMAP *imagem,
                                  ALLEGRO_FONT *font,
                                  float centro_x,
                                  int altura_tela,
                                  const char *rotulo,
                                  bool selecionada)
{
    float largura_cartao = 280.0f;
    float topo_cartao = altura_tela * 0.36f;
    ALLEGRO_COLOR cor_borda = selecionada
        ? al_map_rgb(220, 55, 55)
        : al_map_rgb(100, 100, 100);
    ALLEGRO_COLOR cor_texto = selecionada
        ? al_map_rgb(255, 230, 190)
        : al_map_rgb(150, 150, 150);

    al_draw_filled_rounded_rectangle(
        centro_x - largura_cartao / 2.0f,
        topo_cartao - 12.0f,
        centro_x + largura_cartao / 2.0f,
        topo_cartao + 300.0f,
        12.0f, 12.0f,
        selecionada
            ? al_map_rgba(70, 20, 20, 190)
            : al_map_rgba(10, 10, 10, 150)
    );
    al_draw_rounded_rectangle(
        centro_x - largura_cartao / 2.0f,
        topo_cartao - 12.0f,
        centro_x + largura_cartao / 2.0f,
        topo_cartao + 300.0f,
        12.0f, 12.0f,
        cor_borda,
        selecionada ? 3.0f : 1.5f
    );

    desenhar_retrato_genero(imagem, centro_x, topo_cartao);

    al_draw_textf(
        font,
        cor_texto,
        centro_x,
        topo_cartao + 238.0f,
        ALLEGRO_ALIGN_CENTRE,
        selecionada ? ">  %s  <" : "%s",
        rotulo
    );
}

static void desenhar_selecao_genero(ALLEGRO_BITMAP *dialogo_masculino,
                                   ALLEGRO_BITMAP *dialogo_feminino,
                                   ALLEGRO_FONT *font,
                                   ALLEGRO_FONT *titulo_font,
                                   int opcao)
{
    int largura_tela = al_get_display_width(al_get_current_display());
    int altura_tela = al_get_display_height(al_get_current_display());

    al_clear_to_color(al_map_rgb(8, 10, 14));

    al_draw_text(
        titulo_font,
        al_map_rgb(220, 55, 55),
        largura_tela / 2.0f,
        230,
        ALLEGRO_ALIGN_CENTRE,
        "ESCOLHA SEU PERSONAGEM"
    );
    desenhar_opcao_genero(
        dialogo_masculino,
        font,
        largura_tela * 0.35f,
        altura_tela,
        "MASCULINO",
        opcao == 0
    );
    desenhar_opcao_genero(
        dialogo_feminino,
        font,
        largura_tela * 0.65f,
        altura_tela,
        "FEMININO",
        opcao == 1
    );
    al_draw_text(
        font,
        al_map_rgb(150, 150, 150),
        largura_tela / 2.0f,
        700,
        ALLEGRO_ALIGN_CENTRE,
        "Use as setas para escolher, Enter para confirmar e ESC para voltar"
    );

    al_flip_display();
}

bool menu_selecionar_genero(ALLEGRO_EVENT_QUEUE *queue,
                            ALLEGRO_BITMAP *dialogo_masculino,
                            ALLEGRO_BITMAP *dialogo_feminino,
                            ALLEGRO_FONT *font,
                            GeneroPersonagem *genero)
{
    if (!queue ||
        !dialogo_masculino || !dialogo_feminino ||
        !font || !genero)
        return false;

    ALLEGRO_FONT *titulo_font =
        al_load_ttf_font(FONT_PATH, 48, 0);
    if (!titulo_font)
        titulo_font = font;

    int opcao = 0;
    bool executando = true;
    bool confirmado = false;
    desenhar_selecao_genero(
        dialogo_masculino,
        dialogo_feminino,
        font,
        titulo_font,
        opcao
    );

    while (executando && !confirmado)
    {
        ALLEGRO_EVENT event;
        al_wait_for_event(queue, &event);

        if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE)
        {
            executando = false;
        }
        else if (event.type == ALLEGRO_EVENT_KEY_DOWN)
        {
            if (event.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
            {
                executando = false;
            }
            else if (event.keyboard.keycode == ALLEGRO_KEY_UP ||
                     event.keyboard.keycode == ALLEGRO_KEY_W ||
                     event.keyboard.keycode == ALLEGRO_KEY_DOWN ||
                     event.keyboard.keycode == ALLEGRO_KEY_S)
            {
                opcao = (opcao + 1) % 2;
            }
            else if (event.keyboard.keycode == ALLEGRO_KEY_ENTER ||
                     event.keyboard.keycode == ALLEGRO_KEY_SPACE)
            {
                *genero = opcao == 0
                    ? PERSONAGEM_MASCULINO
                    : PERSONAGEM_FEMININO;
                confirmado = true;
            }
        }

        if (executando && !confirmado &&
            event.type == ALLEGRO_EVENT_KEY_DOWN &&
            (event.keyboard.keycode == ALLEGRO_KEY_UP ||
             event.keyboard.keycode == ALLEGRO_KEY_W ||
             event.keyboard.keycode == ALLEGRO_KEY_DOWN ||
             event.keyboard.keycode == ALLEGRO_KEY_S))
            desenhar_selecao_genero(
                dialogo_masculino,
                dialogo_feminino,
                font,
                titulo_font,
                opcao
            );
    }

    if (titulo_font != font)
        al_destroy_font(titulo_font);

    return confirmado;
}

static size_t codificar_utf8(int caractere, char *saida)
{
    if (caractere <= 0x7F)
    {
        saida[0] = (char)caractere;
        return 1;
    }
    if (caractere <= 0x7FF)
    {
        saida[0] = (char)(0xC0 | (caractere >> 6));
        saida[1] = (char)(0x80 | (caractere & 0x3F));
        return 2;
    }
    if (caractere <= 0xFFFF &&
        !(caractere >= 0xD800 && caractere <= 0xDFFF))
    {
        saida[0] = (char)(0xE0 | (caractere >> 12));
        saida[1] = (char)(0x80 | ((caractere >> 6) & 0x3F));
        saida[2] = (char)(0x80 | (caractere & 0x3F));
        return 3;
    }
    if (caractere <= 0x10FFFF)
    {
        saida[0] = (char)(0xF0 | (caractere >> 18));
        saida[1] = (char)(0x80 | ((caractere >> 12) & 0x3F));
        saida[2] = (char)(0x80 | ((caractere >> 6) & 0x3F));
        saida[3] = (char)(0x80 | (caractere & 0x3F));
        return 4;
    }

    return 0;
}

static void remover_ultimo_caractere_utf8(char *texto)
{
    size_t tamanho = strlen(texto);
    if (tamanho == 0)
        return;

    tamanho--;
    while (tamanho > 0 &&
           (((unsigned char)texto[tamanho] & 0xC0) == 0x80))
        tamanho--;

    texto[tamanho] = '\0';
}

static void desenhar_entrada_nome(ALLEGRO_FONT *font,
                                 ALLEGRO_FONT *titulo_font,
                                 const char *nome)
{
    int largura_tela = al_get_display_width(al_get_current_display());
    int altura_tela = al_get_display_height(al_get_current_display());

    al_clear_to_color(al_map_rgb(15, 18, 25));
    al_draw_filled_rectangle(
        0, 0, largura_tela, altura_tela,
        al_map_rgba(0, 0, 0, 150)
    );
    al_draw_text(
        titulo_font,
        al_map_rgb(220, 55, 55),
        largura_tela / 2.0f,
        altura_tela * 0.32f,
        ALLEGRO_ALIGN_CENTRE,
        "QUAL E O SEU NOME?"
    );
    al_draw_filled_rounded_rectangle(
        largura_tela * 0.25f,
        altura_tela * 0.46f,
        largura_tela * 0.75f,
        altura_tela * 0.56f,
        12, 12,
        al_map_rgba(25, 28, 35, 230)
    );
    al_draw_textf(
        font,
        al_map_rgb(255, 255, 255),
        largura_tela / 2.0f,
        altura_tela * 0.49f,
        ALLEGRO_ALIGN_CENTRE,
        "%s_",
        nome
    );
    al_draw_text(
        font,
        al_map_rgb(170, 170, 170),
        largura_tela / 2.0f,
        altura_tela * 0.68f,
        ALLEGRO_ALIGN_CENTRE,
        "Digite seu nome e pressione Enter"
    );
    al_flip_display();
}

bool menu_informar_nome(ALLEGRO_EVENT_QUEUE *queue,
                        ALLEGRO_FONT *font,
                        char *nome,
                        size_t tamanho_nome)
{
    if (!queue || !font || !nome || tamanho_nome < 2)
        return false;

    ALLEGRO_FONT *titulo_font =
        al_load_ttf_font(FONT_PATH, 48, 0);
    if (!titulo_font)
        titulo_font = font;

    nome[0] = '\0';
    bool executando = true;
    bool confirmado = false;

    desenhar_entrada_nome(font, titulo_font, nome);

    while (executando && !confirmado)
    {
        ALLEGRO_EVENT event;
        al_wait_for_event(queue, &event);

        if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE)
        {
            executando = false;
        }
        else if (event.type == ALLEGRO_EVENT_KEY_CHAR)
        {
            if (event.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
            {
                executando = false;
            }
            else if (event.keyboard.keycode == ALLEGRO_KEY_BACKSPACE)
            {
                remover_ultimo_caractere_utf8(nome);
            }
            else if (event.keyboard.keycode == ALLEGRO_KEY_ENTER)
            {
                confirmado = nome[0] != '\0';
            }
            else if (event.keyboard.unichar >= 0x20 &&
                     event.keyboard.unichar != 0x7F)
            {
                char caractere[4];
                size_t bytes = codificar_utf8(
                    event.keyboard.unichar, caractere
                );
                size_t tamanho_atual = strlen(nome);

                if (bytes > 0 &&
                    tamanho_atual + bytes < tamanho_nome)
                {
                    memcpy(nome + tamanho_atual, caractere, bytes);
                    nome[tamanho_atual + bytes] = '\0';
                }
            }
        }

        if (executando && !confirmado)
            desenhar_entrada_nome(font, titulo_font, nome);
    }

    if (titulo_font != font)
        al_destroy_font(titulo_font);

    return confirmado;
}
