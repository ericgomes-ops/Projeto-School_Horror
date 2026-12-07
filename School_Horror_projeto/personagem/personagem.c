#include "personagem.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

Personagem criar_personagem(const char *nome)
{
    Personagem personagem = {0};

    snprintf(personagem.nome,
             sizeof(personagem.nome),
             "%s",
             nome);

    personagem.atributos.vida = VIDA_MAXIMA;
    personagem.atributos.sanidade = SANIDADE_MAXIMA;
    personagem.atributos.fome = FOME_MAXIMA;
    personagem.estado = EMOCIONAL_ESTAVEL;

    return personagem;
}

bool armazenar_nome_personagem(Personagem *personagem,
                               const char *nome)
{
    if (!personagem || !nome)
        return false;

    while (isspace((unsigned char)*nome))
        nome++;

    size_t tamanho = strlen(nome);
    while (tamanho > 0 &&
           isspace((unsigned char)nome[tamanho - 1]))
        tamanho--;

    if (tamanho == 0 || tamanho >= sizeof(personagem->nome))
        return false;

    memcpy(personagem->nome, nome, tamanho);
    personagem->nome[tamanho] = '\0';
    return true;
}

void receber_dano(Personagem *personagem, int dano)
{
    if (dano > 0)
        personagem->atributos.vida -= dano;

    if (personagem->atributos.vida < 0)
        personagem->atributos.vida = 0;
}

void curar_personagem(Personagem *personagem, int cura)
{
    if (cura > 0)
        personagem->atributos.vida += cura;

    if (personagem->atributos.vida > VIDA_MAXIMA)
        personagem->atributos.vida = VIDA_MAXIMA;
}

void perder_sanidade(Personagem *personagem, int perda)
{
    if (perda > 0)
        personagem->atributos.sanidade -= perda;

    if (personagem->atributos.sanidade < 0)
        personagem->atributos.sanidade = 0;
}

void recuperar_sanidade(Personagem *personagem, int recuperacao)
{
    if (recuperacao > 0)
        personagem->atributos.sanidade += recuperacao;

    if (personagem->atributos.sanidade > SANIDADE_MAXIMA)
        personagem->atributos.sanidade = SANIDADE_MAXIMA;
}

void diminuir_fome(Personagem *personagem, int perda)
{
    if (perda > 0)
        personagem->atributos.fome -= perda;

    if (personagem->atributos.fome < 0)
        personagem->atributos.fome = 0;
}

void preparar_nome_completo(const char *nome,
                            char *destino,
                            size_t tamanho)
{
    snprintf(destino, tamanho, "Jogador: %s", nome);
}

size_t tamanho_nome(const Personagem *personagem)
{
    return strlen(personagem->nome);
}

bool nomes_iguais(const Personagem *a, const Personagem *b)
{
    return strcmp(a->nome, b->nome) == 0;
}

void atualizar_estado_emocional(Personagem *personagem)
{
    if (personagem->atributos.sanidade > 70)
        personagem->estado = EMOCIONAL_ESTAVEL;
    else if (personagem->atributos.sanidade > 40)
        personagem->estado = EMOCIONAL_INQUIETO;
    else if (personagem->atributos.sanidade > 0)
        personagem->estado = EMOCIONAL_CRITICO;
    else
        personagem->estado = EMOCIONAL_COLAPSO;
}

const char *nome_estado(EstadoEmocional estado)
{
    switch (estado)
    {
        case EMOCIONAL_ESTAVEL:
            return "Estavel";
        case EMOCIONAL_INQUIETO:
            return "Inquieto";
        case EMOCIONAL_CRITICO:
            return "Critico";
        case EMOCIONAL_COLAPSO:
            return "Colapso";
        default:
            return "Desconhecido";
    }
}
