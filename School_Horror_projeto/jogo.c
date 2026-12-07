#include "jogo.h"
#include "config.h"
#include "mapa.h"
#include "monstro.h"
#include "pistas.h"
#include "inventario.h"
#include "estruturas.h"
#include "itens.h"
#include "personagem/dialogo.h"
#include "personagem/personagem.h"
#include "menu.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <allegro5/allegro_primitives.h>

#define TEMPO_CARREGAMENTO_TELEPORTE 1.5

typedef enum
{
    CENARIO_DORMITORIO,
    CENARIO_DIA,
    CENARIO_FINAL_TARDE,
    CENARIO_NOITE,
    CENARIO_TERROR,
    CENARIO_BLOCO_AULA_DIA,
    CENARIO_BLOCO_AULA_NOITE,
    CENARIO_BLOCO_AULA_TERROR
} Cenario;

struct Jogo
{
    ALLEGRO_DISPLAY *display;
    ALLEGRO_EVENT_QUEUE *queue;
    ALLEGRO_TIMER *timer;
    ALLEGRO_FONT *font;
    Recursos *recursos;
    ALLEGRO_BITMAP *imagem_personagem;

    Personagem jogador;
    Inimigo inimigo;
    Pista *pistas;
    int quantidade_pistas;
    Pilha ecos_pistas;
    Fila fila_investigacao;
    DialogoFala conversa_abertura[6];
    DialogoFala conversa_zona_segura[4];
    DialogoFala conversa_interacao[2];

    Dialogo dialogo;

    int frame_width;
    int frame_height;
    int frame_count;
    int character_columns;
    float character_scale;

    int background_width;
    int background_height;
    ALLEGRO_BITMAP *background_atual;
    ALLEGRO_BITMAP *background_cache;
    float background_source_x;
    float background_source_y;
    float background_source_width;
    float background_source_height;
    float background_scale;
    float background_draw_width;
    float background_draw_height;
    float background_offset_y;
    int tela_largura;
    int tela_altura;

    int animation_frame;
    int animation_tick;

    float character_x;
    float character_y;
    float camera_x;
    float vertical_speed;

    int monster_frame;
    int monster_tick;
    int monster_direction;
    bool monster_facing_left;

    bool move_left;
    bool move_right;
    bool facing_left;
    bool crouching;
    bool running;
    bool perto_zona_segura;
    bool prologo_ativo;
    bool dialogo_fundo_safe_zone;
    bool mapa_aberto;
    bool mapa_renderizado;
    bool inventario_aberto;
    bool inventario_renderizado;
    bool pistas_abertas;
    bool pistas_renderizadas;
    bool ecos_abertos;
    bool ecos_renderizados;
    bool fila_aberta;
    bool fila_renderizada;
    bool build_aberta;
    bool build_renderizada;
    bool tela_carregamento;
    bool carregamento_inicial;
    double inicio_carregamento;
    float destino_teleporte_x;
    char destino_teleporte_nome[64];
    double inicio_relogio;
    double ultima_perda_sanidade_monstro;
    double ultimo_dano_colapso;
    Cenario cenario_atual;
    bool cenario_definido;
    bool no_bloco_aula;
    bool no_dormitorio;
    bool tem_chave_dormitorio;
    long periodo_ultimo_retorno_dormitorio;
    Item itens_build[BUILD_TOTAL_ITENS];
    GeneroPersonagem genero;
};

static long obter_tempo_total_jogo(const Jogo *jogo)
{
    double decorrido = al_get_time() - jogo->inicio_relogio;
    if (decorrido < 0.0)
        decorrido = 0.0;

    return (long)(RELOGIO_HORA_INICIAL_JOGO * 3600.0 +
                  decorrido * (86400.0 / RELOGIO_DURACAO_DIA_REAL));
}

static long obter_indice_periodo_jogo(const Jogo *jogo,
                                      int *periodo_atual)
{
    long tempo_total = obter_tempo_total_jogo(jogo);
    long dia = tempo_total / 86400L;
    int hora = (int)((tempo_total / 3600L) % 24L);

    if (hora >= CENARIO_HORA_INICIO_NOITE)
    {
        if (periodo_atual)
            *periodo_atual = 2;
        return dia * 3L + 2L;
    }

    if (hora >= CENARIO_HORA_INICIO_FIM_TARDE)
    {
        if (periodo_atual)
            *periodo_atual = 1;
        return dia * 3L + 1L;
    }

    if (hora >= CENARIO_HORA_INICIO_DIA)
    {
        if (periodo_atual)
            *periodo_atual = 0;
        return dia * 3L;
    }

    if (periodo_atual)
        *periodo_atual = 2;
    return (dia - 1L) * 3L + 2L;
}

static bool destino_e_bloco_aula(const char *destino)
{
    return destino && strncmp(destino, "Bloco", 5) == 0;
}

static bool alterar_cenario(Jogo *jogo, Cenario cenario)
{
    ALLEGRO_BITMAP *imagem;
    switch (cenario)
    {
        case CENARIO_DORMITORIO:
            imagem = jogo->recursos->safe_zone;
            break;
        case CENARIO_DIA:
            imagem = jogo->recursos->background_dia;
            break;
        case CENARIO_FINAL_TARDE:
            imagem = jogo->recursos->background_final_tarde;
            break;
        case CENARIO_NOITE:
            imagem = jogo->recursos->background_noite;
            break;
        case CENARIO_TERROR:
            imagem = jogo->recursos->background_terror;
            break;
        case CENARIO_BLOCO_AULA_DIA:
            imagem = jogo->recursos->background_bloco_aula_dia;
            break;
        case CENARIO_BLOCO_AULA_NOITE:
            imagem = jogo->recursos->background_bloco_aula_noite;
            break;
        case CENARIO_BLOCO_AULA_TERROR:
            imagem = jogo->recursos->background_bloco_aula_terror;
            break;
        default:
            return false;
    }

    if (jogo->cenario_definido &&
        cenario == jogo->cenario_atual)
        return true;

    int largura_imagem = al_get_bitmap_width(imagem);
    int altura_imagem = al_get_bitmap_height(imagem);
    bool cenario_bloco_aula =
        cenario == CENARIO_BLOCO_AULA_DIA ||
        cenario == CENARIO_BLOCO_AULA_NOITE ||
        cenario == CENARIO_BLOCO_AULA_TERROR;
    int largura_nova = cenario_bloco_aula
        ? BLOCO_AULA_CENARIO_LARGURA
        : largura_imagem;
    int altura_nova = cenario_bloco_aula
        ? BLOCO_AULA_CENARIO_ALTURA
        : altura_imagem;

    int largura_anterior = jogo->background_width;
    float proporcao_jogador = largura_anterior > 0
        ? jogo->character_x / largura_anterior
        : 0.0f;

    jogo->background_atual = imagem;
    jogo->background_width = largura_nova;
    jogo->background_height = altura_nova;
    float escala_largura =
        (float)jogo->tela_largura / jogo->background_width;
    float escala_altura =
        (float)jogo->tela_altura / jogo->background_height;
    jogo->background_scale =
        escala_largura > escala_altura
            ? escala_largura
            : escala_altura;
    jogo->background_draw_width =
        jogo->background_width * jogo->background_scale;
    jogo->background_draw_height =
        jogo->background_height * jogo->background_scale;
    jogo->background_offset_y =
        (jogo->tela_altura - jogo->background_draw_height) / 2.0f;

    if (largura_anterior > 0)
    {
        jogo->character_x =
            proporcao_jogador * jogo->background_width;
        jogo->jogador.posicao.x = jogo->character_x;

        if (jogo->character_x < jogo->frame_width / 2.0f)
            jogo->character_x = jogo->frame_width / 2.0f;
        if (jogo->character_x >
            jogo->background_width - jogo->frame_width / 2.0f)
        {
            jogo->character_x =
                jogo->background_width - jogo->frame_width / 2.0f;
        }
        jogo->jogador.posicao.x = jogo->character_x;

        jogo->camera_x =
            jogo->character_x * jogo->background_scale -
            jogo->tela_largura / 2.0f;
        if (jogo->camera_x < 0.0f)
            jogo->camera_x = 0.0f;
        if (jogo->camera_x >
            jogo->background_draw_width - jogo->tela_largura)
        {
            jogo->camera_x =
                jogo->background_draw_width - jogo->tela_largura;
        }
    }

    int cache_width =
        (int)(jogo->background_draw_width + 0.5f);
    int cache_height =
        (int)(jogo->background_draw_height + 0.5f);
    float escala_imagem_x =
        (float)largura_nova / largura_imagem;
    float escala_imagem_y =
        (float)altura_nova / altura_imagem;
    float escala_imagem =
        escala_imagem_x > escala_imagem_y
            ? escala_imagem_x
            : escala_imagem_y;
    jogo->background_source_width =
        largura_nova / escala_imagem;
    jogo->background_source_height =
        altura_nova / escala_imagem;
    jogo->background_source_x =
        (largura_imagem - jogo->background_source_width) / 2.0f;
    jogo->background_source_y =
        (altura_imagem - jogo->background_source_height) / 2.0f;

    ALLEGRO_BITMAP *novo_cache = al_create_bitmap(
        cache_width,
        cache_height
    );

    if (novo_cache)
    {
        ALLEGRO_BITMAP *target_anterior = al_get_target_bitmap();
        al_set_target_bitmap(novo_cache);
        al_draw_scaled_bitmap(
            imagem,
            jogo->background_source_x,
            jogo->background_source_y,
            jogo->background_source_width,
            jogo->background_source_height,
            0, 0,
            jogo->background_draw_width,
            jogo->background_draw_height,
            0
        );
        al_set_target_bitmap(target_anterior);
    }

    if (jogo->background_cache)
        al_destroy_bitmap(jogo->background_cache);
    jogo->background_cache = novo_cache;
    jogo->cenario_atual = cenario;
    jogo->cenario_definido = true;
    return true;
}

static void atualizar_cenario(Jogo *jogo)
{
    long tempo_total = obter_tempo_total_jogo(jogo);
    int hora = (int)((tempo_total / 3600L) % 24L);
    Cenario cenario;

    if (jogo->no_dormitorio)
    {
        cenario = CENARIO_DORMITORIO;
    }
    else if (jogo->no_bloco_aula)
    {
        if (jogo->jogador.atributos.sanidade <
            CENARIO_SANIDADE_TERROR)
        {
            cenario = CENARIO_BLOCO_AULA_TERROR;
        }
        else if (hora >= CENARIO_HORA_INICIO_NOITE ||
                 hora < CENARIO_HORA_INICIO_DIA)
        {
            cenario = CENARIO_BLOCO_AULA_NOITE;
        }
        else
        {
            cenario = CENARIO_BLOCO_AULA_DIA;
        }
    }
    else if (jogo->jogador.atributos.sanidade <
        CENARIO_SANIDADE_TERROR)
    {
        cenario = CENARIO_TERROR;
    }
    else if (hora >= CENARIO_HORA_INICIO_FIM_TARDE &&
             hora < CENARIO_HORA_INICIO_NOITE)
    {
        cenario = CENARIO_FINAL_TARDE;
    }
    else if (hora >= CENARIO_HORA_INICIO_NOITE ||
             hora < CENARIO_HORA_INICIO_DIA)
    {
        cenario = CENARIO_NOITE;
    }
    else
    {
        cenario = CENARIO_DIA;
    }

    alterar_cenario(jogo, cenario);
}

static void preparar_conversa_zona_segura(Jogo *jogo)
{
    jogo->conversa_zona_segura[0] = (DialogoFala){
        jogo->jogador.nome,
        "Finalmente encontrei um lugar seguro.",
        true
    };
    jogo->conversa_zona_segura[1] = (DialogoFala){
        "Colega",
        "Fique aqui por um momento. O monstro nao entra nesta area.",
        false
    };
    jogo->conversa_zona_segura[2] = (DialogoFala){
        jogo->jogador.nome,
        "Voce sabe como posso sair daqui?",
        true
    };
    jogo->conversa_zona_segura[3] = (DialogoFala){
        "Colega",
        "Procure pistas pelo corredor. Posso ajudar quando voltar.",
        false
    };
}

static void preparar_conversa_abertura(Jogo *jogo)
{
    jogo->conversa_abertura[0] = (DialogoFala){
        "Colega de quarto",
        "Voce esta ansioso para o primeiro dia de aula?",
        false
    };
    jogo->conversa_abertura[1] = (DialogoFala){
        jogo->jogador.nome,
        "Estou! Quero conhecer as salas e comecar as aulas.",
        true
    };
    jogo->conversa_abertura[2] = (DialogoFala){
        "Colega de quarto",
        "Eu tambem. Vamos juntos ate o bloco?",
        false
    };
    jogo->conversa_abertura[3] = (DialogoFala){
        jogo->jogador.nome,
        "Vamos. Mas desde que acordei, sinto que algo vai acontecer.",
        true
    };
    jogo->conversa_abertura[4] = (DialogoFala){
        "Colega de quarto",
        "Deve ser so nervosismo. Vai dar tudo certo.",
        false
    };
    jogo->conversa_abertura[5] = (DialogoFala){
        jogo->jogador.nome,
        "Espero que voce tenha razao.",
        true
    };
}

static void iniciar_dialogo_interacao(
    Jogo *jogo,
    const char *personagem_1,
    const char *texto_1,
    bool fala_do_jogador_1,
    const char *personagem_2,
    const char *texto_2,
    bool fala_do_jogador_2,
    size_t quantidade)
{
    jogo->conversa_interacao[0] = (DialogoFala){
        personagem_1,
        texto_1,
        fala_do_jogador_1
    };

    if (quantidade > 1)
    {
        jogo->conversa_interacao[1] = (DialogoFala){
            personagem_2,
            texto_2,
            fala_do_jogador_2
        };
    }

    dialogo_iniciar(
        &jogo->dialogo,
        jogo->conversa_interacao,
        quantidade
    );
    jogo->dialogo_fundo_safe_zone = false;
    jogo->move_left = false;
    jogo->move_right = false;
    jogo->vertical_speed = 0.0f;
}

static void iniciar_dialogo_porta_trancada(Jogo *jogo)
{
    iniciar_dialogo_interacao(
        jogo,
        jogo->jogador.nome,
        "A porta esta trancada. Ainda nao tenho a chave do dormitorio.",
        true,
        "Colega de quarto",
        "Encontre a chave no corredor para poder entrar.",
        false,
        2
    );
}

static void iniciar_dialogo_retorno_bloqueado(Jogo *jogo)
{
    iniciar_dialogo_interacao(
        jogo,
        "Colega de quarto",
        "Voce ja voltou neste periodo. As aulas ainda estao acontecendo.",
        false,
        jogo->jogador.nome,
        "Entendi. Vou voltar para o bloco.",
        true,
        2
    );
}

static void iniciar_dialogo_retorno_dormitorio(Jogo *jogo)
{
    int periodo_atual;
    obter_indice_periodo_jogo(jogo, &periodo_atual);

    if (periodo_atual == 2)
    {
        iniciar_dialogo_interacao(
            jogo,
            "Colega de quarto",
            "Voce voltou tarde. Aconteceu alguma coisa na faculdade?",
            false,
            jogo->jogador.nome,
            "Eu so precisava descansar um pouco.",
            true,
            2
        );
        return;
    }

    iniciar_dialogo_interacao(
        jogo,
        "Colega de quarto",
        "Voce ja voltou? As aulas ainda nao terminaram. Esta matando aula?",
        false,
        jogo->jogador.nome,
        "Eu precisava descansar um pouco. Ja vou voltar.",
        true,
        2
    );
}

static void iniciar_dialogo_chave_encontrada(Jogo *jogo)
{
    iniciar_dialogo_interacao(
        jogo,
        jogo->jogador.nome,
        "Encontrei a chave do dormitorio. Agora posso abrir a porta.",
        true,
        NULL,
        NULL,
        false,
        1
    );
}

static bool jogador_perto_chave_dormitorio(const Jogo *jogo)
{
    float distancia =
        jogo->character_x - CHAVE_DORMITORIO_X;
    if (distancia < 0.0f)
        distancia = -distancia;

    return jogo->no_bloco_aula &&
           !jogo->tem_chave_dormitorio &&
           distancia <= CHAVE_DORMITORIO_RAIO;
}

static void iniciar_teleporte_bloco_aula(Jogo *jogo)
{
    const char *destino = "Bloco de Aula 1";

    if (!mapa_obter_destino_por_nome(
            destino,
            (float)jogo->background_width,
            &jogo->destino_teleporte_x))
    {
        fprintf(stderr,
                "Nao foi possivel encontrar o destino '%s' no mapa.\n",
                destino);
        jogo->running = false;
        return;
    }

    snprintf(
        jogo->destino_teleporte_nome,
        sizeof(jogo->destino_teleporte_nome),
        "%s",
        destino
    );
    jogo->prologo_ativo = false;
    jogo->inicio_carregamento = al_get_time();
    jogo->tela_carregamento = true;
}

static void alternar_item_build_na_zona_segura(Jogo *jogo, int indice)
{
    if (!jogo->perto_zona_segura ||
        indice < 0 ||
        indice >= BUILD_TOTAL_ITENS)
    {
        return;
    }

    itens_alternar_equipamento(
        jogo->itens_build,
        BUILD_TOTAL_ITENS,
        (size_t)indice,
        BUILD_MAX_ITENS
    );
    jogo->build_renderizada = false;
}

static bool jogo_criar_recursos_internos(Jogo *jogo)
{
    chuteira_inicializar();

    jogo->imagem_personagem = jogo->recursos->personagem_masculino;
    jogo->character_columns = CHARACTER_COLUMNS;
    jogo->character_scale = CHARACTER_SCALE;
    jogo->frame_count =
        jogo->character_columns * CHARACTER_ROWS;

    jogo->frame_width =
        al_get_bitmap_width(jogo->imagem_personagem) /
        jogo->character_columns;

    jogo->frame_height =
        al_get_bitmap_height(jogo->imagem_personagem) /
        CHARACTER_ROWS;

    jogo->tela_largura =
        al_get_display_width(jogo->display);
    jogo->tela_altura =
        al_get_display_height(jogo->display);

    jogo->no_dormitorio = true;
    if (!alterar_cenario(jogo, CENARIO_DORMITORIO))
        return false;

    jogo->jogador = criar_personagem("");

    snprintf(jogo->inimigo.nome,
             sizeof(jogo->inimigo.nome),
             "Manifestacao");

    jogo->inimigo.vida = MONSTER_MAX_HEALTH;
    jogo->inimigo.posicao.x =
        jogo->background_width / 2.0f + 300.0f;
    jogo->inimigo.posicao.y = 730.0f;

    jogo->quantidade_pistas = MAX_PISTAS;
    jogo->pistas = criar_pistas(jogo->quantidade_pistas);

    if (!jogo->pistas)
        return false;

    ResultadoCarregamentoPistas resultado_carregamento =
        pistas_carregar(PISTAS_ARQUIVO,
                        jogo->pistas,
                        jogo->quantidade_pistas);
    if (resultado_carregamento == PISTAS_CARREGAMENTO_ERRO)
    {
        fprintf(stderr,
                "Nao foi possivel carregar as pistas de '%s'. "
                "O jogo iniciara sem o progresso anterior.\n",
                PISTAS_ARQUIVO);
    }

    if (!pilha_inicializar(
            &jogo->ecos_pistas,
            (size_t)jogo->quantidade_pistas) ||
        !fila_inicializar(
            &jogo->fila_investigacao,
            (size_t)jogo->quantidade_pistas))
    {
        fprintf(stderr,
                "Nao foi possivel criar as estruturas da investigacao.\n");
        return false;
    }

    for (int ordem = 1; ordem <= jogo->quantidade_pistas; ordem++)
    {
        for (int i = 0; i < jogo->quantidade_pistas; i++)
        {
            const Pista *pista = &jogo->pistas[i];
            if (pista->tipo != OBJETO_PISTA ||
                !pista->coletada ||
                pista->ordem_coleta != ordem)
            {
                continue;
            }

            if (!pilha_empilhar(&jogo->ecos_pistas, pista->id) ||
                !fila_enfileirar(&jogo->fila_investigacao, pista->id))
            {
                fprintf(stderr,
                        "Nao foi possivel restaurar as pistas da investigacao.\n");
                return false;
            }
        }
    }

    if (!itens_inicializar(jogo->itens_build, BUILD_TOTAL_ITENS))
        return false;

    jogo->character_x =
        jogo->background_width / 2.0f;

    jogo->character_y =
        (float)al_get_display_height(jogo->display) * 0.91f -
        jogo->frame_height;

    jogo->camera_x =
        jogo->character_x * jogo->background_scale -
        jogo->tela_largura / 2.0f;

    jogo->inicio_relogio = al_get_time();

    return true;
}

Jogo *jogo_criar(ALLEGRO_DISPLAY *display,
                 ALLEGRO_EVENT_QUEUE *queue,
                 ALLEGRO_TIMER *timer,
                 ALLEGRO_FONT *font,
                 Recursos *recursos)
{
    Jogo *jogo = calloc(1, sizeof(Jogo));

    if (!jogo)
        return NULL;

    jogo->display = display;
    jogo->queue = queue;
    jogo->timer = timer;
    jogo->font = font;
    jogo->recursos = recursos;
    jogo->running = true;
    jogo->monster_direction = 1;
    jogo->periodo_ultimo_retorno_dormitorio = -1;

    if (!jogo_criar_recursos_internos(jogo))
    {
        jogo_destruir(jogo);
        return NULL;
    }

    return jogo;
}

static void atirar_para_frente(Jogo *jogo);

static void processar_tecla_down(Jogo *jogo, int tecla)
{
    if (jogo->tela_carregamento)
        return;

    if (tecla == ALLEGRO_KEY_ENTER && jogo->ecos_abertos)
    {
        int id;
        if (pilha_desempilhar(&jogo->ecos_pistas, &id))
            jogo->ecos_renderizados = false;
        return;
    }

    if (tecla == ALLEGRO_KEY_ENTER && jogo->fila_aberta)
    {
        int id;
        if (fila_desenfileirar(&jogo->fila_investigacao, &id))
            jogo->fila_renderizada = false;
        return;
    }

    if (tecla == ALLEGRO_KEY_M)
    {
        if (!dialogo_esta_ativo(&jogo->dialogo) &&
            !jogo->inventario_aberto &&
            !jogo->pistas_abertas &&
            !jogo->ecos_abertos &&
            !jogo->fila_aberta &&
            !jogo->build_aberta)
        {
            jogo->mapa_aberto = !jogo->mapa_aberto;
            jogo->mapa_renderizado = false;
            jogo->move_left = false;
            jogo->move_right = false;
            jogo->crouching = false;
            jogo->vertical_speed = 0.0f;
        }
        return;
    }

    if (tecla == ALLEGRO_KEY_I)
    {
        if (!dialogo_esta_ativo(&jogo->dialogo) &&
            !jogo->mapa_aberto &&
            !jogo->pistas_abertas &&
            !jogo->ecos_abertos &&
            !jogo->fila_aberta &&
            !jogo->build_aberta)
        {
            jogo->inventario_aberto = !jogo->inventario_aberto;
            jogo->inventario_renderizado = false;
            jogo->move_left = false;
            jogo->move_right = false;
            jogo->crouching = false;
            jogo->vertical_speed = 0.0f;
        }
        return;
    }

    // P abre a lista separada das pistas encontradas.
    if (tecla == ALLEGRO_KEY_P)
    {
        if (!dialogo_esta_ativo(&jogo->dialogo) &&
            !jogo->mapa_aberto &&
            !jogo->inventario_aberto &&
            !jogo->ecos_abertos &&
            !jogo->fila_aberta &&
            !jogo->build_aberta)
        {
            jogo->pistas_abertas = !jogo->pistas_abertas;
            jogo->pistas_renderizadas = false;
            jogo->move_left = false;
            jogo->move_right = false;
            jogo->crouching = false;
            jogo->vertical_speed = 0.0f;
        }
        return;
    }

    if (tecla == ALLEGRO_KEY_V)
    {
        if (!dialogo_esta_ativo(&jogo->dialogo) &&
            !jogo->mapa_aberto &&
            !jogo->inventario_aberto &&
            !jogo->pistas_abertas &&
            !jogo->fila_aberta &&
            !jogo->build_aberta)
        {
            jogo->ecos_abertos = !jogo->ecos_abertos;
            jogo->ecos_renderizados = false;
            jogo->move_left = false;
            jogo->move_right = false;
            jogo->crouching = false;
            jogo->vertical_speed = 0.0f;
        }
        return;
    }

    if (tecla == ALLEGRO_KEY_Q)
    {
        if (!dialogo_esta_ativo(&jogo->dialogo) &&
            !jogo->mapa_aberto &&
            !jogo->inventario_aberto &&
            !jogo->pistas_abertas &&
            !jogo->ecos_abertos &&
            !jogo->build_aberta)
        {
            jogo->fila_aberta = !jogo->fila_aberta;
            jogo->fila_renderizada = false;
            jogo->move_left = false;
            jogo->move_right = false;
            jogo->crouching = false;
            jogo->vertical_speed = 0.0f;
        }
        return;
    }

    if (tecla == ALLEGRO_KEY_B)
    {
        if (!jogo->mapa_aberto &&
            !jogo->inventario_aberto &&
            !jogo->pistas_abertas &&
            !jogo->ecos_abertos &&
            !jogo->fila_aberta &&
            !dialogo_esta_ativo(&jogo->dialogo) &&
            (jogo->build_aberta || jogo->perto_zona_segura))
        {
            jogo->build_aberta = !jogo->build_aberta;
            jogo->build_renderizada = false;
            jogo->move_left = false;
            jogo->move_right = false;
            jogo->crouching = false;
            jogo->vertical_speed = 0.0f;
        }
        return;
    }

    if (jogo->build_aberta)
    {
        if (tecla >= ALLEGRO_KEY_1 && tecla <= ALLEGRO_KEY_6)
        {
            int indice = tecla - ALLEGRO_KEY_1;
            alternar_item_build_na_zona_segura(jogo, indice);
        }
        return;
    }

    if (jogo->mapa_aberto ||
        jogo->inventario_aberto ||
        jogo->pistas_abertas ||
        jogo->ecos_abertos ||
        jogo->fila_aberta)
        return;

    if (tecla == ALLEGRO_KEY_E)
    {
        if (dialogo_esta_ativo(&jogo->dialogo))
        {
            dialogo_avancar(&jogo->dialogo);
            if (!dialogo_esta_ativo(&jogo->dialogo))
                jogo->dialogo_fundo_safe_zone = false;
            if (jogo->prologo_ativo &&
                !dialogo_esta_ativo(&jogo->dialogo))
            {
                iniciar_teleporte_bloco_aula(jogo);
            }
        }
        else if (jogador_perto_chave_dormitorio(jogo))
        {
            jogo->tem_chave_dormitorio = true;
            iniciar_dialogo_chave_encontrada(jogo);
        }
        else if (jogo->perto_zona_segura &&
                 !jogo->no_dormitorio)
        {
            dialogo_iniciar(
                &jogo->dialogo,
                jogo->conversa_zona_segura,
                sizeof(jogo->conversa_zona_segura) /
                    sizeof(jogo->conversa_zona_segura[0])
            );
            jogo->dialogo_fundo_safe_zone = true;

            jogo->move_left = false;
            jogo->move_right = false;
            jogo->vertical_speed = 0.0f;
        }
        return;
    }

    if (dialogo_esta_ativo(&jogo->dialogo))
        return;

    if (tecla == ALLEGRO_KEY_F)
    {
        atirar_para_frente(jogo);
        return;
    }

    if (tecla == ALLEGRO_KEY_LEFT || tecla == ALLEGRO_KEY_A)
    {
        jogo->move_left = true;
        jogo->facing_left = true;
    }

    if (tecla == ALLEGRO_KEY_RIGHT || tecla == ALLEGRO_KEY_D)
    {
        jogo->move_right = true;
        jogo->facing_left = false;
    }

    if (tecla == ALLEGRO_KEY_H)
        receber_dano(&jogo->jogador, 10);

    if (tecla == ALLEGRO_KEY_J)
        curar_personagem(&jogo->jogador, 10);

    if (tecla == ALLEGRO_KEY_K)
        perder_sanidade(&jogo->jogador, 10);

    if (tecla == ALLEGRO_KEY_L)
        recuperar_sanidade(&jogo->jogador, 10);
}

static void processar_tecla_up(Jogo *jogo, int tecla)
{
    if (tecla == ALLEGRO_KEY_LEFT || tecla == ALLEGRO_KEY_A)
        jogo->move_left = false;

    if (tecla == ALLEGRO_KEY_RIGHT || tecla == ALLEGRO_KEY_D)
        jogo->move_right = false;

}

static void atualizar_jogador(Jogo *jogo)
{
    if (dialogo_esta_ativo(&jogo->dialogo) ||
        jogo->mapa_aberto ||
        jogo->inventario_aberto ||
        jogo->pistas_abertas ||
        jogo->ecos_abertos ||
        jogo->fila_aberta ||
        jogo->build_aberta)
    {
        jogo->move_left = false;
        jogo->move_right = false;
        jogo->crouching = false;
    }
    else
    {
        ALLEGRO_KEYBOARD_STATE estado;
        al_get_keyboard_state(&estado);

        jogo->move_left =
            al_key_down(&estado, ALLEGRO_KEY_LEFT) ||
            al_key_down(&estado, ALLEGRO_KEY_A);

        jogo->move_right =
            al_key_down(&estado, ALLEGRO_KEY_RIGHT) ||
            al_key_down(&estado, ALLEGRO_KEY_D);

        jogo->crouching =
            al_key_down(&estado, ALLEGRO_KEY_DOWN) ||
            al_key_down(&estado, ALLEGRO_KEY_S);
    }

    if (jogo->move_left && !jogo->move_right)
        jogo->character_x -= 6.0f;

    if (jogo->move_right && !jogo->move_left)
        jogo->character_x += 6.0f;

    jogo->vertical_speed += 0.7f;
    jogo->character_y += jogo->vertical_speed;

    float ground_y =
        (float)al_get_display_height(jogo->display) * 0.91f;

    if (jogo->character_y >= ground_y - jogo->frame_height)
    {
        jogo->character_y = ground_y - jogo->frame_height;
        jogo->vertical_speed = 0.0f;
    }

    if (jogo->character_x < jogo->frame_width / 2.0f)
        jogo->character_x = jogo->frame_width / 2.0f;

    if (jogo->character_x >
        jogo->background_width - jogo->frame_width / 2.0f)
    {
        jogo->character_x =
            jogo->background_width - jogo->frame_width / 2.0f;
    }

    jogo->jogador.posicao.x = jogo->character_x;
    jogo->jogador.posicao.y = jogo->character_y;

    // COLETA: marca pistas como encontradas quando o personagem se aproxima.
    bool pista_nova_coletada = false;
    for (int i = 0; i < jogo->quantidade_pistas; i++)
    {
        Pista *pista = &jogo->pistas[i];
        if (pista->tipo != OBJETO_PISTA || pista->coletada)
            continue;

        float distancia =
            jogo->character_x - pista->posicao.x;
        if (distancia < 0.0f)
            distancia = -distancia;

        if (distancia <= PISTA_RAIO_COLETA)
        {
            int maior_ordem = 0;
            for (int j = 0; j < jogo->quantidade_pistas; j++)
            {
                if (jogo->pistas[j].coletada &&
                    jogo->pistas[j].ordem_coleta > maior_ordem)
                {
                    maior_ordem = jogo->pistas[j].ordem_coleta;
                }
            }

            pista->ordem_coleta = maior_ordem + 1;
            if (!pilha_empilhar(&jogo->ecos_pistas, pista->id))
            {
                fprintf(stderr,
                        "A pilha de ecos esta cheia; pista %d nao coletada.\n",
                        pista->id);
                continue;
            }

            if (!fila_enfileirar(&jogo->fila_investigacao, pista->id))
            {
                int id_descartado;
                pilha_desempilhar(&jogo->ecos_pistas, &id_descartado);
                fprintf(stderr,
                        "A fila de investigacao esta cheia; "
                        "pista %d nao coletada.\n",
                        pista->id);
                continue;
            }

            pista->coletada = true;
            pista_nova_coletada = true;
        }
    }

    if (pista_nova_coletada &&
        !pistas_salvar(PISTAS_ARQUIVO,
                       jogo->pistas,
                       jogo->quantidade_pistas))
    {
        fprintf(stderr,
                "Nao foi possivel salvar o progresso das pistas em '%s'.\n",
                PISTAS_ARQUIVO);
    }

    float distancia_zona =
        jogo->character_x - jogo->pistas[0].posicao.x;

    if (distancia_zona < 0.0f)
        distancia_zona = -distancia_zona;

    jogo->perto_zona_segura =
        jogo->no_dormitorio ||
        (!jogo->no_bloco_aula &&
         distancia_zona < SAFE_ZONE_RADIUS);

    if (jogo->perto_zona_segura)
        recuperar_sanidade(&jogo->jogador, 1);

    atualizar_estado_emocional(&jogo->jogador);

    jogo->camera_x =
        jogo->character_x * jogo->background_scale -
        jogo->tela_largura / 2.0f;

    if (jogo->camera_x < 0.0f)
        jogo->camera_x = 0.0f;

    if (jogo->camera_x >
        jogo->background_draw_width - jogo->tela_largura)
    {
        jogo->camera_x =
            jogo->background_draw_width - jogo->tela_largura;
    }

    if (jogo->move_left != jogo->move_right)
    {
        jogo->animation_tick++;

        if (jogo->animation_tick >= CHARACTER_ANIMATION_TICK)
        {
            jogo->animation_frame =
                (jogo->animation_frame + 1) %
                jogo->frame_count;

            jogo->animation_tick = 0;
        }
    }
    else
    {
        jogo->animation_frame = 0;
        jogo->animation_tick = 0;
    }
}

static void atualizar_monstro(Jogo *jogo)
{
    if (jogo->no_dormitorio)
        return;

    jogo->inimigo.posicao.x +=
        MONSTER_SPEED * jogo->monster_direction;

    if (jogo->inimigo.posicao.x <= 0.0f)
    {
        jogo->inimigo.posicao.x = 0.0f;
        jogo->monster_direction = 1;
    }

    if (jogo->inimigo.posicao.x >= jogo->background_width)
    {
        jogo->inimigo.posicao.x = jogo->background_width;
        jogo->monster_direction = -1;
    }

    jogo->monster_facing_left =
        jogo->monster_direction < 0;

    jogo->monster_tick++;

    if (jogo->monster_tick >= MONSTER_ANIMATION_TICK)
    {
        jogo->monster_frame =
            (jogo->monster_frame + 1) %
            MONSTER_FRAME_COUNT;

        jogo->monster_tick = 0;
    }
}

static void atualizar_efeito_presenca_monstro(Jogo *jogo)
{
    const double agora = al_get_time();
    float distancia = jogo->inimigo.posicao.x - jogo->character_x;
    if (distancia < 0.0f)
        distancia = -distancia;

    bool monstro_proximo =
        jogo->inimigo.vida > 0 &&
        distancia <= MONSTER_PRESENCE_RADIUS &&
        !jogo->perto_zona_segura;

    if (monstro_proximo)
    {
        if (agora - jogo->ultima_perda_sanidade_monstro >=
            MONSTER_SANITY_LOSS_INTERVAL)
        {
            perder_sanidade(
                &jogo->jogador,
                MONSTER_SANITY_LOSS
            );
            atualizar_estado_emocional(&jogo->jogador);
            jogo->ultima_perda_sanidade_monstro = agora;
        }
    }
    else
    {
        jogo->ultima_perda_sanidade_monstro = agora;
    }

    if (jogo->jogador.atributos.sanidade <= 0)
    {
        if (agora - jogo->ultimo_dano_colapso >=
            ZERO_SANITY_LIFE_LOSS_INTERVAL)
        {
            receber_dano(
                &jogo->jogador,
                ZERO_SANITY_LIFE_LOSS
            );
            jogo->ultimo_dano_colapso = agora;
        }
    }
    else
    {
        jogo->ultimo_dano_colapso = agora;
    }
}

static void desenhar_barra(float x,
                           float y,
                           float largura,
                           float altura,
                           float proporcao,
                           ALLEGRO_COLOR cor)
{
    if (proporcao < 0.0f)
        proporcao = 0.0f;
    if (proporcao > 1.0f)
        proporcao = 1.0f;

    al_draw_filled_rectangle(
        x, y, x + largura, y + altura,
        al_map_rgb(30, 30, 30));

    al_draw_filled_rectangle(
        x, y,
        x + largura * proporcao,
        y + altura,
        cor);
}

static int calcular_percentual(int valor, int maximo)
{
    if (maximo <= 0 || valor <= 0)
        return 0;
    if (valor >= maximo)
        return 100;

    return valor * 100 / maximo;
}

static void desenhar_jogador(Jogo *jogo)
{
    const float ground_y =
        (float)al_get_display_height(jogo->display) * 0.91f;

    int source_x =
        (jogo->animation_frame % jogo->character_columns) *
        jogo->frame_width;

    int source_y =
        (jogo->animation_frame / jogo->character_columns) *
        jogo->frame_height;

    int draw_height = jogo->frame_height;

    float draw_width =
        jogo->frame_width * jogo->character_scale;

    float draw_height_scaled =
        draw_height * jogo->character_scale;

    float draw_y =
        ground_y - draw_height_scaled +
        (int)(jogo->character_y -
        (ground_y - jogo->frame_height));

    float screen_x =
        jogo->character_x * jogo->background_scale -
        jogo->camera_x;

    al_draw_scaled_bitmap(
        jogo->imagem_personagem,
        source_x, source_y,
        jogo->frame_width, jogo->frame_height,
        screen_x - draw_width / 2.0f,
        draw_y,
        draw_width, draw_height_scaled,
        jogo->facing_left
            ? ALLEGRO_FLIP_HORIZONTAL
            : 0
    );

}

static void desenhar_monstro_e_barra(Jogo *jogo)
{
    const float ground_y =
        (float)al_get_display_height(jogo->display) * 0.91f;

    desenhar_sombra_monstro(
        jogo->inimigo.posicao.x,
        ground_y,
        jogo->camera_x,
        jogo->background_scale
    );

    desenhar_monstro(
        jogo->recursos->monstro,
        jogo->inimigo.posicao.x,
        ground_y,
        jogo->camera_x,
        jogo->background_scale,
        jogo->monster_frame,
        jogo->monster_facing_left
    );

    float draw_width = MONSTER_FRAME_W * MONSTER_SCALE;
    float draw_height = MONSTER_FRAME_H * MONSTER_HEIGHT_SCALE;

    float bottom_margin =
        (MONSTER_FRAME_H - MONSTER_FEET_Y) * MONSTER_HEIGHT_SCALE;

    float screen_x =
        jogo->inimigo.posicao.x *
        jogo->background_scale -
        jogo->camera_x;

    float draw_y = ground_y - draw_height + bottom_margin;

    float bar_width = draw_width * 0.8f;

    desenhar_barra(
        screen_x + draw_width / 2.0f -
            bar_width / 2.0f,
        draw_y - 18.0f,
        bar_width,
        10.0f,
        jogo->inimigo.vida /
            (float)MONSTER_MAX_HEALTH,
        al_map_rgb(180, 0, 180)
    );
}
#define DANO_CHUTEIRA 10

static void obter_caixa_monstro(const Jogo *jogo,
                                float *x, float *y,
                                float *w, float *h)
{
    const float ground_y =
        (float)al_get_display_height(jogo->display) * 0.91f;

    *w = MONSTER_FRAME_W * MONSTER_SCALE;
    *h = MONSTER_FRAME_H * MONSTER_HEIGHT_SCALE;
    *x = jogo->inimigo.posicao.x * jogo->background_scale -
         jogo->camera_x;
    *y = ground_y - *h +
         (MONSTER_FRAME_H - MONSTER_FEET_Y) * MONSTER_HEIGHT_SCALE;
}

static bool tiro_permitido(const Jogo *jogo)
{
    return !dialogo_esta_ativo(&jogo->dialogo) &&
           !jogo->no_dormitorio &&
           !jogo->mapa_aberto &&
           !jogo->inventario_aberto &&
           !jogo->pistas_abertas &&
           !jogo->ecos_abertos &&
           !jogo->fila_aberta &&
           !jogo->build_aberta;
}

static void obter_origem_tiro(const Jogo *jogo, float *x, float *y)
{
    const float ground_y =
        (float)al_get_display_height(jogo->display) * 0.91f;
    float altura = jogo->frame_height * jogo->character_scale;

    *x = jogo->character_x;
    *y = ground_y - altura +
         (jogo->character_y - (ground_y - jogo->frame_height)) +
         altura * 0.5f;
}

static void atirar_com_chuteira(Jogo *jogo,
                                float alvo_x,
                                float alvo_y)
{
    if (!tiro_permitido(jogo))
        return;

    float origem_x, origem_y;
    obter_origem_tiro(jogo, &origem_x, &origem_y);

    float alvo_mundo_x =
        (alvo_x + jogo->camera_x) / jogo->background_scale;

    chuteira_atirar(jogo->itens_build, BUILD_TOTAL_ITENS,
                    origem_x, origem_y,
                    alvo_mundo_x, alvo_y,
                    jogo->background_scale);
}

static void atirar_para_frente(Jogo *jogo)
{
    if (!tiro_permitido(jogo))
        return;

    float origem_x, origem_y;
    obter_origem_tiro(jogo, &origem_x, &origem_y);

    chuteira_atirar(jogo->itens_build, BUILD_TOTAL_ITENS,
                    origem_x, origem_y,
                    origem_x + (jogo->facing_left ? -1.0f : 1.0f) *
                        100.0f / jogo->background_scale,
                    origem_y,
                    jogo->background_scale);
}

static void atualizar_chuteira(Jogo *jogo)
{
    chuteira_atualizar(jogo->background_width, jogo->tela_altura);

    if (jogo->inimigo.vida <= 0)
        return;

    float mx, my, mw, mh;
    obter_caixa_monstro(jogo, &mx, &my, &mw, &mh);

    if (chuteira_acertou(
            mx, my, mw, mh,
            jogo->camera_x, jogo->background_scale))
    {
        jogo->inimigo.vida -= DANO_CHUTEIRA;
        if (jogo->inimigo.vida < 0)
            jogo->inimigo.vida = 0;
    }
}
static void desenhar_interface(Jogo *jogo)
{
    long tempo_total = obter_tempo_total_jogo(jogo);
    long dia_jogo =
        tempo_total / (24L * 60L * 60L) + 1L;
    long hora_total =
        tempo_total % (24L * 60L * 60L);
    int hora = (int)(hora_total / 3600L);
    int minuto = (int)((hora_total % 3600L) / 60L);

    const float relogio_largura = 190.0f;
    const float relogio_altura = 68.0f;
    const float relogio_x =
        jogo->tela_largura - relogio_largura - 20.0f;
    const float relogio_y = 20.0f;

    al_draw_filled_rounded_rectangle(
        relogio_x,
        relogio_y,
        relogio_x + relogio_largura,
        relogio_y + relogio_altura,
        8.0f,
        8.0f,
        al_map_rgba(24, 22, 28, 225)
    );
    al_draw_rounded_rectangle(
        relogio_x,
        relogio_y,
        relogio_x + relogio_largura,
        relogio_y + relogio_altura,
        8.0f,
        8.0f,
        al_map_rgb(120, 110, 90),
        2.0f
    );
    al_draw_textf(
        jogo->font,
        al_map_rgb(255, 220, 150),
        relogio_x + relogio_largura / 2.0f,
        relogio_y + 10.0f,
        ALLEGRO_ALIGN_CENTRE,
        "DIA %ld",
        dia_jogo
    );
    al_draw_textf(
        jogo->font,
        al_map_rgb(245, 245, 245),
        relogio_x + relogio_largura / 2.0f,
        relogio_y + 36.0f,
        ALLEGRO_ALIGN_CENTRE,
        "%02d:%02d",
        hora,
        minuto
    );

    const float hud_x = 20.0f;
    const float hud_y = 20.0f;
    const float hud_width = 260.0f;
    const float hud_height = 173.0f;
    const float barra_x = hud_x + 145.0f;
    const float barra_width = 110.0f;
    const float barra_height = 24.0f;
    const float barra_vida_y = hud_y + 78.0f;
    const float barra_sanidade_y = hud_y + 132.0f;
    const float hud_margem = 8.0f;
    const float hud_fundo_x = hud_x - hud_margem;
    const float hud_fundo_y = hud_y - hud_margem;
    const float hud_fundo_direita =
        hud_x + hud_width + hud_margem;
    const float hud_fundo_inferior =
        hud_y + hud_height + hud_margem;

    al_draw_filled_rounded_rectangle(
        hud_fundo_x,
        hud_fundo_y,
        hud_fundo_direita,
        hud_fundo_inferior,
        12.0f,
        12.0f,
        al_map_rgba(0, 0, 0, 185)
    );
    al_draw_rounded_rectangle(
        hud_fundo_x,
        hud_fundo_y,
        hud_fundo_direita,
        hud_fundo_inferior,
        12.0f,
        12.0f,
        al_map_rgba(190, 160, 110, 190),
        2.0f
    );

    ALLEGRO_BITMAP *hud =
        jogo->genero == PERSONAGEM_FEMININO
            ? jogo->recursos->hud_personagem_feminino
            : jogo->recursos->hud_personagem_masculino;

    al_draw_scaled_bitmap(
        hud,
        0, 0,
        al_get_bitmap_width(hud),
        al_get_bitmap_height(hud),
        hud_x, hud_y,
        hud_width, hud_height,
        0
    );

    const int vida_percentual =
        calcular_percentual(jogo->jogador.atributos.vida, VIDA_MAXIMA);
    const int sanidade_percentual =
        calcular_percentual(
            jogo->jogador.atributos.sanidade,
            SANIDADE_MAXIMA
        );

    al_draw_text(
        jogo->font,
        al_map_rgb(255, 225, 225),
        barra_x,
        barra_vida_y - 28.0f,
        0,
        "VIDA"
    );
    desenhar_barra(
        barra_x,
        barra_vida_y,
        barra_width,
        barra_height,
        jogo->jogador.atributos.vida / (float)VIDA_MAXIMA,
        al_map_rgb(220, 40, 40)
    );
    al_draw_textf(
        jogo->font,
        al_map_rgb(255, 255, 255),
        barra_x + barra_width / 2.0f,
        barra_vida_y,
        ALLEGRO_ALIGN_CENTRE,
        "%d%%",
        vida_percentual
    );

    al_draw_text(
        jogo->font,
        al_map_rgb(225, 210, 255),
        barra_x,
        barra_sanidade_y - 28.0f,
        0,
        "SANIDADE"
    );
    desenhar_barra(
        barra_x,
        barra_sanidade_y,
        barra_width,
        barra_height,
        jogo->jogador.atributos.sanidade / (float)SANIDADE_MAXIMA,
        al_map_rgb(135, 75, 190)
    );
    al_draw_textf(
        jogo->font,
        al_map_rgb(255, 255, 255),
        barra_x + barra_width / 2.0f,
        barra_sanidade_y,
        ALLEGRO_ALIGN_CENTRE,
        "%d%%",
        sanidade_percentual
    );

    const float itens_x = hud_x;
    const float itens_y = hud_y + hud_height + 8.0f;
    const float altura_linha =
        (float)al_get_font_line_height(jogo->font);
    const int quantidade_equipados =
        itens_contar_equipados(jogo->itens_build, BUILD_TOTAL_ITENS);
    const float painel_altura =
        16.0f + altura_linha * (quantidade_equipados + 1);

    al_draw_filled_rounded_rectangle(
        itens_x,
        itens_y,
        itens_x + hud_width,
        itens_y + painel_altura,
        8.0f,
        8.0f,
        al_map_rgba(24, 22, 28, 225)
    );
    al_draw_text(
        jogo->font,
        al_map_rgb(245, 220, 175),
        itens_x + 10.0f,
        itens_y + 6.0f,
        0,
        "Itens equipados:"
    );

    if (quantidade_equipados == 0)
    {
        al_draw_text(
            jogo->font,
            al_map_rgb(210, 210, 210),
            itens_x + 10.0f,
            itens_y + 6.0f + altura_linha,
            0,
            "Nenhum item equipado"
        );
    }
    else
    {
        int linha = 0;

        for (int i = 0; i < BUILD_TOTAL_ITENS; i++)
        {
            if (!jogo->itens_build[i].equipado)
                continue;

            al_draw_textf(
                jogo->font,
                al_map_rgb(210, 235, 210),
                itens_x + 10.0f,
                itens_y + 6.0f + altura_linha * (linha + 1),
                0,
                "- %s",
                jogo->itens_build[i].nome
            );

            linha++;
        }
    }

    if (jogo->perto_zona_segura &&
        !dialogo_esta_ativo(&jogo->dialogo))
    {
        float zona_tela_x = jogo->no_dormitorio
            ? jogo->tela_largura / 2.0f
            : jogo->pistas[0].posicao.x *
                jogo->background_scale -
                jogo->camera_x;

        al_draw_text(
            jogo->font,
            al_map_rgb(255, 230, 150),
            zona_tela_x,
            jogo->tela_altura - 64,
            ALLEGRO_ALIGN_CENTRE,
            jogo->no_dormitorio
                ? "Dormitorio seguro: B alterar build"
                : "Zona segura: E conversar | B alterar build"
        );
    }

    if (jogador_perto_chave_dormitorio(jogo))
    {
        al_draw_text(
            jogo->font,
            al_map_rgb(255, 230, 150),
            jogo->tela_largura / 2.0f,
            jogo->tela_altura - 64,
            ALLEGRO_ALIGN_CENTRE,
            "Pressione E para pegar a chave do dormitorio"
        );
    }

}

static void desenhar_chave_dormitorio(Jogo *jogo)
{
    if (jogo->no_bloco_aula &&
        !jogo->tem_chave_dormitorio)
    {
        float escala = jogo->background_scale;
        float centro_x =
            CHAVE_DORMITORIO_X * escala - jogo->camera_x;
        float centro_y =
            (float)jogo->tela_altura * 0.91f - 28.0f * escala;
        ALLEGRO_COLOR dourado = al_map_rgb(255, 205, 70);

        al_draw_circle(
            centro_x,
            centro_y,
            10.0f * escala,
            dourado,
            4.0f * escala
        );
        al_draw_line(
            centro_x + 10.0f * escala,
            centro_y,
            centro_x + 35.0f * escala,
            centro_y,
            dourado,
            5.0f * escala
        );
        al_draw_line(
            centro_x + 24.0f * escala,
            centro_y,
            centro_x + 24.0f * escala,
            centro_y + 9.0f * escala,
            dourado,
            4.0f * escala
        );
        al_draw_line(
            centro_x + 33.0f * escala,
            centro_y,
            centro_x + 33.0f * escala,
            centro_y + 7.0f * escala,
            dourado,
            4.0f * escala
        );
    }
}

static void desenhar_cena(Jogo *jogo)
{
    al_clear_to_color(al_map_rgb(255, 255, 255));

    if (jogo->background_cache)
    {
        al_draw_bitmap(
            jogo->background_cache,
            -jogo->camera_x,
            jogo->background_offset_y,
            0
        );
    }
    else
    {
        al_draw_scaled_bitmap(
            jogo->background_atual,
            jogo->background_source_x,
            jogo->background_source_y,
            jogo->background_source_width,
            jogo->background_source_height,
            -jogo->camera_x,
            jogo->background_offset_y,
            jogo->background_draw_width,
            jogo->background_draw_height,
            0
        );
    }

    if (!dialogo_esta_ativo(&jogo->dialogo))
    {
        desenhar_jogador(jogo);
        desenhar_chave_dormitorio(jogo);
        if (!jogo->no_dormitorio)
        {
            chuteira_desenhar(
                jogo->recursos->tiro_sprite,
                jogo->camera_x,
                jogo->background_scale
            );
            desenhar_monstro_e_barra(jogo);
        }
        desenhar_interface(jogo);
    }

    if (dialogo_esta_ativo(&jogo->dialogo) &&
        jogo->dialogo_fundo_safe_zone)
    {
        float largura_imagem =
            al_get_bitmap_width(jogo->recursos->safe_zone);
        float altura_imagem =
            al_get_bitmap_height(jogo->recursos->safe_zone);

        float largura_recorte =
            altura_imagem * jogo->tela_largura / jogo->tela_altura;

        float inicio_recorte_x =
            (largura_imagem - largura_recorte) / 2.0f;

        al_draw_tinted_scaled_bitmap(
            jogo->recursos->safe_zone,
            al_map_rgba_f(
                1.0f, 1.0f, 1.0f,
                jogo->dialogo.animacao
            ),
            inicio_recorte_x, 0,
            largura_recorte, altura_imagem,
            0, 0,
            jogo->tela_largura, jogo->tela_altura,
            0
        );
    }

    dialogo_desenhar(
        &jogo->dialogo,
        jogo->font,
        jogo->tela_largura,
        jogo->tela_altura
    );

    al_flip_display();

}

static void desenhar_mapa_aberto(Jogo *jogo)
{
    al_clear_to_color(al_map_rgb(0, 0, 0));
    mapa_desenhar(
        jogo->recursos->mapa,
        jogo->font,
        jogo->character_x,
        (float)jogo->background_width,
        jogo->tela_largura,
        jogo->tela_altura
    );
    al_flip_display();
}

static void desenhar_carregamento_com_imagem(
    Jogo *jogo,
    ALLEGRO_BITMAP *imagem,
    const char *titulo,
    float progresso)
{
    al_clear_to_color(al_map_rgb(10, 10, 14));

    if (imagem)
    {
        float imagem_largura =
            (float)al_get_bitmap_width(imagem);
        float imagem_altura =
            (float)al_get_bitmap_height(imagem);
        float escala_x = jogo->tela_largura / imagem_largura;
        float escala_y = jogo->tela_altura / imagem_altura;
        float escala = escala_x > escala_y ? escala_x : escala_y;
        float recorte_largura = jogo->tela_largura / escala;
        float recorte_altura = jogo->tela_altura / escala;

        al_draw_scaled_bitmap(
            imagem,
            (imagem_largura - recorte_largura) / 2.0f,
            (imagem_altura - recorte_altura) / 2.0f,
            recorte_largura,
            recorte_altura,
            0,
            0,
            jogo->tela_largura,
            jogo->tela_altura,
            0
        );
    }

    float painel_y = jogo->tela_altura - 124.0f;
    al_draw_filled_rectangle(
        0,
        painel_y,
        jogo->tela_largura,
        jogo->tela_altura,
        al_map_rgba(0, 0, 0, 190)
    );
    al_draw_text(
        jogo->font,
        al_map_rgb(255, 220, 150),
        jogo->tela_largura / 2.0f,
        painel_y + 16.0f,
        ALLEGRO_ALIGN_CENTRE,
        titulo
    );

    float barra_largura = jogo->tela_largura * 0.5f;
    float barra_x = (jogo->tela_largura - barra_largura) / 2.0f;
    float barra_y = painel_y + 68.0f;
    al_draw_filled_rounded_rectangle(
        barra_x,
        barra_y,
        barra_x + barra_largura,
        barra_y + 16.0f,
        8.0f,
        8.0f,
        al_map_rgb(20, 20, 24)
    );
    al_draw_filled_rounded_rectangle(
        barra_x,
        barra_y,
        barra_x + barra_largura * progresso,
        barra_y + 16.0f,
        8.0f,
        8.0f,
        al_map_rgb(210, 170, 90)
    );

    al_flip_display();
}

static void desenhar_tela_carregamento(Jogo *jogo)
{
    double decorrido =
        al_get_time() - jogo->inicio_carregamento;
    if (decorrido < 0.0)
        decorrido = 0.0;
    if (decorrido > TEMPO_CARREGAMENTO_TELEPORTE)
        decorrido = TEMPO_CARREGAMENTO_TELEPORTE;

    float progresso =
        (float)(decorrido / TEMPO_CARREGAMENTO_TELEPORTE);

    if (strcmp(jogo->destino_teleporte_nome, "Campo de Futebol") == 0)
    {
        desenhar_carregamento_com_imagem(
            jogo,
            jogo->recursos->tela_carregamento_futebol,
            "TELEPORTANDO PARA O CAMPO",
            progresso
        );
        return;
    }

    if (jogo->carregamento_inicial ||
        destino_e_bloco_aula(jogo->destino_teleporte_nome))
    {
        desenhar_carregamento_com_imagem(
            jogo,
            jogo->recursos->tela_carregamento_bloco_aula,
            jogo->carregamento_inicial
                ? "CARREGANDO O JOGO"
                : "TELEPORTANDO PARA O BLOCO",
            progresso
        );
        return;
    }

    al_clear_to_color(al_map_rgb(10, 10, 14));

    float painel_largura = jogo->tela_largura * 0.55f;
    float painel_altura = 150.0f;
    float painel_x =
        (jogo->tela_largura - painel_largura) / 2.0f;
    float painel_y =
        (jogo->tela_altura - painel_altura) / 2.0f;

    al_draw_filled_rounded_rectangle(
        painel_x,
        painel_y,
        painel_x + painel_largura,
        painel_y + painel_altura,
        12.0f,
        12.0f,
        al_map_rgba(35, 35, 42, 245)
    );
    al_draw_rounded_rectangle(
        painel_x,
        painel_y,
        painel_x + painel_largura,
        painel_y + painel_altura,
        12.0f,
        12.0f,
        al_map_rgb(120, 110, 90),
        2.0f
    );

    al_draw_text(
        jogo->font,
        al_map_rgb(255, 220, 150),
        jogo->tela_largura / 2.0f,
        painel_y + 24.0f,
        ALLEGRO_ALIGN_CENTRE,
        "TELEPORTANDO"
    );
    al_draw_textf(
        jogo->font,
        al_map_rgb(245, 245, 245),
        jogo->tela_largura / 2.0f,
        painel_y + 58.0f,
        ALLEGRO_ALIGN_CENTRE,
        "Destino: %s",
        jogo->destino_teleporte_nome
    );

    float barra_x = painel_x + 35.0f;
    float barra_y = painel_y + 105.0f;
    float barra_largura = painel_largura - 70.0f;

    al_draw_filled_rounded_rectangle(
        barra_x,
        barra_y,
        barra_x + barra_largura,
        barra_y + 16.0f,
        8.0f,
        8.0f,
        al_map_rgb(20, 20, 24)
    );
    al_draw_filled_rounded_rectangle(
        barra_x,
        barra_y,
        barra_x + barra_largura * progresso,
        barra_y + 16.0f,
        8.0f,
        8.0f,
        al_map_rgb(210, 170, 90)
    );

    al_flip_display();
}

static void concluir_teleporte(Jogo *jogo)
{
    float proporcao_destino = jogo->background_width > 0
        ? jogo->destino_teleporte_x / jogo->background_width
        : 0.0f;
    jogo->no_dormitorio =
        strcmp(jogo->destino_teleporte_nome,
               "Residencia Estudantil") == 0;
    jogo->no_bloco_aula =
        strcmp(jogo->destino_teleporte_nome, "Bloco de Aula 1") == 0;
    atualizar_cenario(jogo);

    float destino_x =
        proporcao_destino * jogo->background_width;

    if (destino_x < jogo->frame_width / 2.0f)
        destino_x = jogo->frame_width / 2.0f;
    if (destino_x >
        jogo->background_width - jogo->frame_width / 2.0f)
    {
        destino_x =
            jogo->background_width -
            jogo->frame_width / 2.0f;
    }

    jogo->character_x = destino_x;
    jogo->character_y =
        (float)jogo->tela_altura * 0.91f -
        jogo->frame_height;
    jogo->jogador.posicao.x = destino_x;
    jogo->jogador.posicao.y = jogo->character_y;
    jogo->camera_x =
        destino_x * jogo->background_scale -
        jogo->tela_largura / 2.0f;
    if (jogo->camera_x < 0.0f)
        jogo->camera_x = 0.0f;
    if (jogo->camera_x >
        jogo->background_draw_width - jogo->tela_largura)
    {
        jogo->camera_x =
            jogo->background_draw_width -
            jogo->tela_largura;
    }

    jogo->vertical_speed = 0.0f;
    jogo->animation_frame = 0;
    jogo->animation_tick = 0;
    jogo->tela_carregamento = false;
    float distancia_zona =
        jogo->character_x - jogo->pistas[0].posicao.x;
    if (distancia_zona < 0.0f)
        distancia_zona = -distancia_zona;

    jogo->perto_zona_segura =
        jogo->no_dormitorio ||
        (!jogo->no_bloco_aula &&
         distancia_zona < SAFE_ZONE_RADIUS);

    if (jogo->no_dormitorio)
        iniciar_dialogo_retorno_dormitorio(jogo);
}

static bool retorno_dormitorio_permitido(Jogo *jogo)
{
    long indice_periodo =
        obter_indice_periodo_jogo(jogo, NULL);

    if (indice_periodo ==
        jogo->periodo_ultimo_retorno_dormitorio)
    {
        iniciar_dialogo_retorno_bloqueado(jogo);
        return false;
    }

    jogo->periodo_ultimo_retorno_dormitorio = indice_periodo;

    if (!jogo->tem_chave_dormitorio &&
        rand() % 100 < DORMITORIO_CHANCE_PORTA_TRANCADA)
    {
        iniciar_dialogo_porta_trancada(jogo);
        return false;
    }

    return true;
}

static void desenhar_inventario_aberto(Jogo *jogo)
{
    inventario_desenhar(
        jogo->itens_build,
        BUILD_TOTAL_ITENS,
        jogo->font,
        jogo->tela_largura,
        jogo->tela_altura
    );
    al_flip_display();
}

static void desenhar_pistas_abertas(Jogo *jogo)
{
    pistas_desenhar(
        jogo->pistas,
        jogo->quantidade_pistas,
        jogo->font,
        jogo->tela_largura,
        jogo->tela_altura
    );
    al_flip_display();
}

static void desenhar_ecos_abertos(Jogo *jogo)
{
    pilha_pistas_desenhar(
        jogo->pistas,
        jogo->quantidade_pistas,
        &jogo->ecos_pistas,
        jogo->font,
        jogo->tela_largura,
        jogo->tela_altura
    );
    al_flip_display();
}

static void desenhar_fila_aberta(Jogo *jogo)
{
    fila_pistas_desenhar(
        jogo->pistas,
        jogo->quantidade_pistas,
        &jogo->fila_investigacao,
        jogo->font,
        jogo->tela_largura,
        jogo->tela_altura
    );
    al_flip_display();
}

static void desenhar_build_aberta(Jogo *jogo)
{
    al_clear_to_color(al_map_rgba(0, 0, 0, 220));

    float painel_largura = jogo->tela_largura * 0.72f;
    float painel_altura = jogo->tela_altura * 0.78f;
    float painel_x = (jogo->tela_largura - painel_largura) / 2.0f;
    float painel_y = (jogo->tela_altura - painel_altura) / 2.0f;

    al_draw_filled_rounded_rectangle(
        painel_x, painel_y,
        painel_x + painel_largura, painel_y + painel_altura,
        12.0f, 12.0f,
        al_map_rgb(28, 25, 31)
    );
    al_draw_rounded_rectangle(
        painel_x, painel_y,
        painel_x + painel_largura, painel_y + painel_altura,
        12.0f, 12.0f,
        al_map_rgb(190, 160, 110), 3.0f
    );

    al_draw_textf(
        jogo->font,
        al_map_rgb(245, 220, 175),
        jogo->tela_largura / 2.0f,
        painel_y + 28.0f,
        ALLEGRO_ALIGN_CENTRE,
        "BUILD: %d/%d itens",
        itens_contar_equipados(jogo->itens_build, BUILD_TOTAL_ITENS),
        BUILD_MAX_ITENS
    );

    for (int i = 0; i < BUILD_TOTAL_ITENS; i++)
    {
        float linha_y = painel_y + 62.0f + i * 78.0f;
        float texto_y = linha_y + 25.0f;
        float texto_x = painel_x + 40.0f;
        if (jogo->itens_build[i].imagem)
        {
            item_desenhar_icone(
                &jogo->itens_build[i],
                painel_x + 30.0f,
                linha_y,
                78.0f,
                78.0f
            );
            texto_x = painel_x + 125.0f;
        }
        al_draw_textf(
            jogo->font,
            jogo->itens_build[i].equipado
                ? al_map_rgb(150, 255, 170)
                : al_map_rgb(230, 230, 230),
            texto_x,
            texto_y,
            0,
            "%d. %s%s",
            i + 1,
            jogo->itens_build[i].nome,
            jogo->itens_build[i].equipado ? " [EQUIPADO]" : ""
        );
    }

    al_draw_text(
        jogo->font,
        al_map_rgb(190, 190, 190),
        jogo->tela_largura / 2.0f,
        painel_y + painel_altura - 76.0f,
        ALLEGRO_ALIGN_CENTRE,
        "Equipe a chuteira (3) para usar F | 1-6 equipa/remove | Maximo: 4 itens"
    );
    al_draw_text(
        jogo->font,
        al_map_rgb(190, 190, 190),
        jogo->tela_largura / 2.0f,
        painel_y + painel_altura - 46.0f,
        ALLEGRO_ALIGN_CENTRE,
        "Pressione B para fechar"
    );

    al_flip_display();
}

void jogo_executar(Jogo *jogo)
{
    srand((unsigned int)time(NULL));
    al_start_timer(jogo->timer);

    if (!menu_exibir(
            jogo->queue,
            jogo->font))
    {
        jogo->running = false;
        return;
    }

    if (!menu_selecionar_genero(
            jogo->queue,
            jogo->recursos->dialogo_masculino,
            jogo->recursos->dialogo_feminino,
            jogo->font,
            &jogo->genero))
    {
        jogo->running = false;
        return;
    }

    jogo->imagem_personagem =
        jogo->genero == PERSONAGEM_FEMININO
        ? jogo->recursos->personagem_feminino
        : jogo->recursos->personagem_masculino;
    jogo->character_columns =
        jogo->genero == PERSONAGEM_FEMININO
        ? CHARACTER_FEMALE_COLUMNS
        : CHARACTER_COLUMNS;
    jogo->character_scale =
        jogo->genero == PERSONAGEM_FEMININO
        ? CHARACTER_FEMALE_SCALE
        : CHARACTER_SCALE;
    jogo->frame_count = jogo->character_columns * CHARACTER_ROWS;
    jogo->frame_width =
        al_get_bitmap_width(jogo->imagem_personagem) /
        jogo->character_columns;
    jogo->frame_height =
        al_get_bitmap_height(jogo->imagem_personagem) /
        CHARACTER_ROWS;
    jogo->character_y =
        (float)jogo->tela_altura * 0.91f - jogo->frame_height;
    jogo->animation_frame = 0;
    jogo->animation_tick = 0;

    char nome_jogador[TAMANHO_NOME];
    if (!menu_informar_nome(
            jogo->queue,
            jogo->font,
            nome_jogador,
            sizeof(nome_jogador)) ||
        !armazenar_nome_personagem(&jogo->jogador, nome_jogador))
    {
        jogo->running = false;
        return;
    }

    jogo->inicio_relogio = al_get_time();
    jogo->dialogo.imagem =
        jogo->genero == PERSONAGEM_FEMININO
        ? jogo->recursos->dialogo_feminino
        : jogo->recursos->dialogo_masculino;
    preparar_conversa_abertura(jogo);
    preparar_conversa_zona_segura(jogo);
    jogo->prologo_ativo = true;
    dialogo_iniciar(
        &jogo->dialogo,
        jogo->conversa_abertura,
        sizeof(jogo->conversa_abertura) /
            sizeof(jogo->conversa_abertura[0])
    );
    snprintf(
        jogo->destino_teleporte_nome,
        sizeof(jogo->destino_teleporte_nome),
        "%s",
        "Bloco de Aula 1"
    );
    jogo->carregamento_inicial = true;
    jogo->tela_carregamento = true;
    jogo->inicio_carregamento = al_get_time();

    jogo->ultima_perda_sanidade_monstro = al_get_time();
    jogo->ultimo_dano_colapso = jogo->ultima_perda_sanidade_monstro;

    while (jogo->running)
    {
        ALLEGRO_EVENT event;
        al_wait_for_event(jogo->queue, &event);

        if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE)
        {
            jogo->running = false;
        }
        else if (event.type == ALLEGRO_EVENT_KEY_DOWN)
        {
            if (event.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
                jogo->running = false;
            else
                processar_tecla_down(
                    jogo,
                    event.keyboard.keycode
                );
        }
        else if (event.type == ALLEGRO_EVENT_KEY_UP)
        {
            processar_tecla_up(
                jogo,
                event.keyboard.keycode
            );
        }
        else if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
                 event.mouse.button == 1 &&
                 jogo->mapa_aberto)
        {
            float destino_x;
            if (mapa_processar_clique(
                    jogo->recursos->mapa,
                    event.mouse.x,
                    event.mouse.y,
                    jogo->tela_largura,
                    jogo->tela_altura,
                    (float)jogo->background_width,
                    &destino_x,
                    jogo->destino_teleporte_nome,
                    sizeof(jogo->destino_teleporte_nome)))
            {
                jogo->mapa_aberto = false;
                jogo->mapa_renderizado = false;

                if (strcmp(
                        jogo->destino_teleporte_nome,
                        "Residencia Estudantil") == 0)
                {
                    if (!jogo->no_dormitorio &&
                        retorno_dormitorio_permitido(jogo))
                    {
                        jogo->destino_teleporte_x = destino_x;
                        jogo->inicio_carregamento = al_get_time();
                        jogo->tela_carregamento = true;
                    }
                }
                else
                {
                    jogo->destino_teleporte_x = destino_x;
                    jogo->inicio_carregamento = al_get_time();
                    jogo->tela_carregamento = true;
                }
            }
        }
        else if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
         event.mouse.button == 1)
{
    if (!jogo->tela_carregamento)
    {
        atirar_com_chuteira(
            jogo,
            (float)event.mouse.x,
            (float)event.mouse.y
        );
    }
}
        else if (event.type == ALLEGRO_EVENT_TIMER)
        {
            if (jogo->tela_carregamento)
            {
                desenhar_tela_carregamento(jogo);

                if (al_get_time() - jogo->inicio_carregamento >=
                    TEMPO_CARREGAMENTO_TELEPORTE)
                {
                    if (jogo->carregamento_inicial)
                    {
                        jogo->carregamento_inicial = false;
                        jogo->tela_carregamento = false;
                    }
                    else
                    {
                        concluir_teleporte(jogo);
                    }
                    desenhar_cena(jogo);
                }
                continue;
            }

            if (jogo->mapa_aberto)
            {
                if (!jogo->mapa_renderizado)
                {
                    desenhar_mapa_aberto(jogo);
                    jogo->mapa_renderizado = true;
                }
                continue;
            }

            if (jogo->inventario_aberto)
            {
                if (!jogo->inventario_renderizado)
                {
                    desenhar_inventario_aberto(jogo);
                    jogo->inventario_renderizado = true;
                }
                continue;
            }

            if (jogo->pistas_abertas)
            {
                if (!jogo->pistas_renderizadas)
                {
                    desenhar_pistas_abertas(jogo);
                    jogo->pistas_renderizadas = true;
                }
                continue;
            }

            if (jogo->ecos_abertos)
            {
                if (!jogo->ecos_renderizados)
                {
                    desenhar_ecos_abertos(jogo);
                    jogo->ecos_renderizados = true;
                }
                continue;
            }

            if (jogo->fila_aberta)
            {
                if (!jogo->fila_renderizada)
                {
                    desenhar_fila_aberta(jogo);
                    jogo->fila_renderizada = true;
                }
                continue;
            }

            if (jogo->build_aberta)
            {
                if (!jogo->build_renderizada)
                {
                    desenhar_build_aberta(jogo);
                    jogo->build_renderizada = true;
                }
                continue;
            }

            dialogo_atualizar(
                &jogo->dialogo,
                1.0f / FPS
            );

            atualizar_jogador(jogo);
            atualizar_cenario(jogo);
            atualizar_monstro(jogo);
            atualizar_efeito_presenca_monstro(jogo);
            atualizar_chuteira(jogo);
            if (event.timer.count >=
                al_get_timer_count(jogo->timer))
                desenhar_cena(jogo);
        }
    }
}

void jogo_destruir(Jogo *jogo)
{
    if (!jogo)
        return;

    pilha_destruir(&jogo->ecos_pistas);
    fila_destruir(&jogo->fila_investigacao);
    destruir_pistas(jogo->pistas);
    itens_destruir(jogo->itens_build, BUILD_TOTAL_ITENS);
    if (jogo->background_cache)
        al_destroy_bitmap(jogo->background_cache);
    free(jogo);
}
