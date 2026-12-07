#include "itens.h"
#include "config.h"

#include <stdio.h>
#include <math.h>
#include <allegro5/allegro_primitives.h>


static const Item catalogo_itens[BUILD_TOTAL_ITENS] = {
    { ITEM_HEADSET, "Headset", "Ajuda a perceber sons distantes.", "assets/itens/headset.png", NULL, 1, false },
    { ITEM_PAINT, "Paint", "Um item para personalizar o personagem.", "assets/itens/paint.png", NULL, 1, false },
    { ITEM_CHUTEIRA, "Chuteira", "Pode ajudar na movimentacao.", "assets/itens/chuteira.png", NULL, 1, false },
    { ITEM_LANTERNA, "Lanterna", "Ilumina os lugares escuros.", "assets/itens/lanterna.png", NULL, 1, false },
    { ITEM_KIT_MEDICO, "Kit medico", "Um kit de primeiros socorros.", "assets/itens/kit_medico.png", NULL, 1, false },
    { ITEM_AMULETO, "Amuleto", "Um objeto de protecao.", "assets/itens/amuleto.png", NULL, 1, false }
};

bool itens_inicializar(Item *itens, size_t capacidade)
{
    if (!itens || capacidade < BUILD_TOTAL_ITENS)
        return false;

    for (size_t i = 0; i < BUILD_TOTAL_ITENS; i++)
    {
        itens[i] = catalogo_itens[i];
        if (itens[i].caminho_imagem[0] != '\0')
        {
            FILE *arquivo = fopen(itens[i].caminho_imagem, "rb");
            if (arquivo)
            {
                fclose(arquivo);
                itens[i].imagem = al_load_bitmap(
                    itens[i].caminho_imagem
                );
            }
        }
    }

    return true;
}

void itens_destruir(Item *itens, size_t quantidade)
{
    if (!itens)
        return;

    for (size_t i = 0; i < quantidade; i++)
    {
        if (itens[i].imagem)
        {
            al_destroy_bitmap(itens[i].imagem);
            itens[i].imagem = NULL;
        }
    }
}

void item_desenhar_icone(const Item *item,
                         float x,
                         float y,
                         float largura_maxima,
                         float altura_maxima)
{
    if (!item || !item->imagem ||
        largura_maxima <= 0.0f || altura_maxima <= 0.0f)
        return;

    int largura_imagem = al_get_bitmap_width(item->imagem);
    int altura_imagem = al_get_bitmap_height(item->imagem);
    if (largura_imagem <= 0 || altura_imagem <= 0)
        return;

    float escala_x = largura_maxima / (float)largura_imagem;
    float escala_y = altura_maxima / (float)altura_imagem;
    float escala = escala_x < escala_y ? escala_x : escala_y;
    float largura = largura_imagem * escala;
    float altura = altura_imagem * escala;

    al_draw_scaled_bitmap(
        item->imagem,
        0, 0,
        largura_imagem, altura_imagem,
        x + (largura_maxima - largura) / 2.0f,
        y + (altura_maxima - altura) / 2.0f,
        largura, altura,
        0
    );
}

bool itens_alternar_equipamento(Item *itens,
                                size_t quantidade,
                                size_t indice,
                                int limite_equipados)
{
    if (!itens || indice >= quantidade || limite_equipados < 0)
        return false;

    if (itens[indice].equipado)
    {
        itens[indice].equipado = false;
        return true;
    }

    if (itens_contar_equipados(itens, quantidade) >= limite_equipados)
        return false;

    itens[indice].equipado = true;
    return true;
}

int itens_contar_equipados(const Item *itens, size_t quantidade)
{
    if (!itens)
        return 0;

    int equipados = 0;
    for (size_t i = 0; i < quantidade; i++)
    {
        if (itens[i].equipado)
            equipados++;
    }

    return equipados;
}
static Bola bolas[MAX_BOLAS];
static double ultimo_tiro = 0.0;
static const double COOLDOWN_TIRO = 0.5;
static const float VELOCIDADE_BOLA = 8.0f;  

void chuteira_inicializar(void)
{
    for (int i = 0; i < MAX_BOLAS; i++)
        bolas[i].ativa = false;
    ultimo_tiro = 0.0;
}

bool chuteira_atirar(const Item *itens,
                     size_t quantidade,
                     float x,
                     float y,
                     float alvo_x,
                     float alvo_y,
                     float escala_x)
{
    if (escala_x <= 0.0f)
        return false;

    bool equipado = false;
    for (size_t i = 0; itens && i < quantidade; i++)
    {
        if (itens[i].tipo == ITEM_CHUTEIRA && itens[i].equipado)
        {
            equipado = true;
            break;
        }
    }

    if (!equipado)
        return false;

    double agora = al_get_time();
    if (agora - ultimo_tiro < COOLDOWN_TIRO)
        return false;

    float dx = (alvo_x - x) * escala_x;
    float dy = alvo_y - y;
    float distancia = sqrtf(dx * dx + dy * dy);
    if (distancia == 0.0f)
        return false;

    for (int i = 0; i < MAX_BOLAS; i++)
    {
        if (!bolas[i].ativa)
        {
            bolas[i].x = x;
            bolas[i].y = y;
            bolas[i].vx =
                (dx / distancia) * VELOCIDADE_BOLA / escala_x;
            bolas[i].vy = (dy / distancia) * VELOCIDADE_BOLA;
            bolas[i].raio = TIRO_HIT_RADIUS;
            bolas[i].ativa = true;
            bolas[i].instante_criacao = agora;
            ultimo_tiro = agora;
            return true;
        }
    }

    return false;
}

void chuteira_atualizar(int largura_mundo, int altura_tela)
{
    for (int i = 0; i < MAX_BOLAS; i++)
    {
        if (bolas[i].ativa)
        {
            bolas[i].x += bolas[i].vx;
            bolas[i].y += bolas[i].vy;

            if (bolas[i].x < 0 || bolas[i].x > largura_mundo ||
                bolas[i].y < 0 || bolas[i].y > altura_tela)
            {
                bolas[i].ativa = false;
            }
        }
    }
}
void chuteira_desenhar(ALLEGRO_BITMAP *sprite,
                       float camera_x,
                       float escala_x)
{
    if (escala_x <= 0.0f)
        return;

    for (int i = 0; i < MAX_BOLAS; i++)
    {
        if (bolas[i].ativa)
        {
            float tela_x =
                bolas[i].x * escala_x - camera_x;

            if (sprite)
            {
                double decorrido =
                    al_get_time() - bolas[i].instante_criacao;
                int quadro = (int)(
                    decorrido / TIRO_SPRITE_FRAME_DURATION
                ) % TIRO_SPRITE_FRAMES;

                al_draw_tinted_scaled_rotated_bitmap_region(
                    sprite,
                    quadro * TIRO_SPRITE_FRAME_WIDTH,
                    0,
                    TIRO_SPRITE_FRAME_WIDTH,
                    TIRO_SPRITE_FRAME_HEIGHT,
                    al_map_rgba(255, 255, 255, 255),
                    TIRO_SPRITE_FRAME_WIDTH / 2.0f,
                    TIRO_SPRITE_FRAME_HEIGHT / 2.0f,
                    tela_x,
                    bolas[i].y,
                    TIRO_SPRITE_DRAW_WIDTH /
                        TIRO_SPRITE_FRAME_WIDTH,
                    TIRO_SPRITE_DRAW_HEIGHT /
                        TIRO_SPRITE_FRAME_HEIGHT,
                    atan2f(bolas[i].vy, bolas[i].vx),
                    0
                );
            }
            else
            {
                al_draw_filled_circle(
                    tela_x, bolas[i].y,
                    bolas[i].raio,
                    al_map_rgb(255, 0, 0)
                );
            }
        }
    }
}

bool chuteira_acertou(float mx, float my, float mw, float mh,
                      float camera_x, float escala_x)
{
    if (escala_x <= 0.0f)
        return false;

    for (int i = 0; i < MAX_BOLAS; i++)
    {
        if (bolas[i].ativa)
        {
            float bx = bolas[i].x * escala_x - camera_x;
            float by = bolas[i].y;
            float br = bolas[i].raio;

            if (bx + br > mx && bx - br < mx + mw &&
                by + br > my && by - br < my + mh)
            {
                bolas[i].ativa = false;
                return true;
            }
        }
    }
    return false;
}