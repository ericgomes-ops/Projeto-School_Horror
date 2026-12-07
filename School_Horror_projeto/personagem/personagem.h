#ifndef PERSONAGEM_H
#define PERSONAGEM_H

#include <stdbool.h>
#include <stddef.h>

#define VIDA_MAXIMA 100
#define SANIDADE_MAXIMA 100
#define FOME_MAXIMA 50
#define TAMANHO_NOME 50

typedef enum
{
    EMOCIONAL_ESTAVEL,
    EMOCIONAL_INQUIETO,
    EMOCIONAL_CRITICO,
    EMOCIONAL_COLAPSO
} EstadoEmocional;

typedef struct
{
    float x;
    float y;
} Posicao;

typedef struct
{
    int vida;
    int sanidade;
    int fome;
} Atributos;

typedef struct
{
    char nome[TAMANHO_NOME];
    Atributos atributos;
    Posicao posicao;
    EstadoEmocional estado;
} Personagem;

Personagem criar_personagem(const char *nome);
bool armazenar_nome_personagem(Personagem *personagem,
                               const char *nome);

void receber_dano(Personagem *personagem, int dano);
void curar_personagem(Personagem *personagem, int cura);

void perder_sanidade(Personagem *personagem, int perda);
void recuperar_sanidade(Personagem *personagem, int recuperacao);

void diminuir_fome(Personagem *personagem, int perda);

void preparar_nome_completo(const char *nome,
                            char *destino,
                            size_t tamanho);

size_t tamanho_nome(const Personagem *personagem);
bool nomes_iguais(const Personagem *a, const Personagem *b);

void atualizar_estado_emocional(Personagem *personagem);
const char *nome_estado(EstadoEmocional estado);

#endif
