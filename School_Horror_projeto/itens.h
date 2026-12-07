#ifndef ITENS_H
#define ITENS_H

#include <stdbool.h>
#include <stddef.h>
#include <allegro5/allegro.h>

#define MAX_BOLAS 32

typedef enum
{
	ITEM_HEADSET,
	ITEM_PAINT,
	ITEM_CHUTEIRA,
	ITEM_LANTERNA,
	ITEM_KIT_MEDICO,
	ITEM_AMULETO
} ItemType;

typedef struct
{
	ItemType tipo;
	const char *nome;
	const char *descricao;
	const char *caminho_imagem;
	ALLEGRO_BITMAP *imagem;
	int quantidade;
	bool equipado;
} Item;

typedef struct
{
	float x, y;
	float vx, vy;
	float raio;
	bool ativa;
	double instante_criacao;
} Bola;

bool itens_inicializar(Item *itens, size_t capacidade);
void itens_destruir(Item *itens, size_t quantidade);
void item_desenhar_icone(const Item *item,
                         float x,
                         float y,
                         float largura_maxima,
                         float altura_maxima);
bool itens_alternar_equipamento(Item *itens,
								size_t quantidade,
								size_t indice,
								int limite_equipados);
int itens_contar_equipados(const Item *itens, size_t quantidade);

/* ---- chuteira (bolas) ---- */
void chuteira_inicializar(void);
bool chuteira_atirar(const Item *itens, size_t quantidade,
					 float x, float y, float alvo_x, float alvo_y,
					 float escala_x);
void chuteira_atualizar(int largura_mundo, int altura_tela);
void chuteira_desenhar(ALLEGRO_BITMAP *sprite,
                       float camera_x,
                       float escala_x);
bool chuteira_acertou(float mx, float my, float mw, float mh,
					  float camera_x, float escala_x);

#endif