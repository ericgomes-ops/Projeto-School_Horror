# School Horror — código organizado

O projeto foi separado por responsabilidade. O `main.c` agora cuida somente da inicialização e encerramento da Allegro; a lógica do jogo fica em módulos próprios.

## Estrutura

- `main.c` — inicialização da Allegro e ciclo principal.
- `config.h` — constantes gerais do jogo.
- `jogo.c/.h` — estado, entrada, atualização e desenho da partida; também detecta a coleta por proximidade, salva o progresso e exibe vida e sanidade em barras com porcentagem.
- `recursos.c/.h` — carregamento e liberação das imagens.
- `pistas.c/.h` — criação, busca linear por identificador e leitura/gravação das pistas em `data/pistas_salvas.txt`.
- `inventario.c/.h` — `I` abre os itens equipados; `P` abre a lista de pistas; `V` mostra os ecos na pilha e `Q` abre a fila de investigação.
- `estruturas.c/.h` — implementações reutilizáveis de pilha em vetor e fila circular (FIFO), ambas alocadas dinamicamente e usadas pelo caderno de investigação.
- `itens.c/.h` — catálogo e ícones dos seis itens. As imagens em `assets/itens/` aparecem na tela de build e no inventário equipado, mantendo a proporção original.
- Na safe zone, pressione `B` para editar a build. Escolha os itens com `1` a `6`; a build aceita no máximo quatro itens e a tecla `B` fecha a tela.
- Equipe a chuteira (item `3`) na build e pressione `F` para lançá-la na direção em que o personagem está olhando. Também é possível clicar para mirar; os disparos respeitam o tempo de recarga e causam dano ao monstro. O projétil usa a animação de quatro quadros em `assets/itens/tiro_animacao.png`, derivada do GIF `tiro_sprite.png`, e gira conforme a direção do disparo.
- `monstro.c/.h` — desenho, sombra e animação do monstro com 16 quadros em grade 4×4 (`assets/monstro_spritesheet_16_frames.png`).
- `mapa.c/.h` — mapa interativo e pontos de interesse. Durante a partida, `M` abre/fecha o mapa; clique em um marcador para teleportar o personagem. Ao escolher `Campo de Futebol`, a tela de carregamento usa `assets/Tela de Carregar_Futebol.png`.
- `menu.c/.h` — menu inicial.
- Após o menu inicial, o jogador escolhe apenas o gênero (masculino ou feminino) e informa o próprio nome. O nome é validado e armazenado no personagem para aparecer durante o jogo e nos diálogos.
- As pistas são coletadas ao se aproximar delas. O progresso é salvo em texto no arquivo `data/pistas_salvas.txt`, criado no diretório de execução, e carregado no início da partida. A primeira execução, sem esse arquivo, começa normalmente sem pistas coletadas.
- Fora da zona segura, um monstro vivo a até 350 unidades do protagonista reduz a sanidade em 1 ponto por segundo. Com sanidade zerada, o protagonista perde 1 ponto de vida a cada 2 segundos. Os valores podem ser ajustados em `config.h`.
- `personagem/personagem.c/.h` — atributos e estado do personagem.
- `personagem/dialogo.c/.h` — sistema de diálogo.
- Ao iniciar uma partida, o protagonista conversa com um colega de quarto no dormitório sobre o primeiro dia de aula e um mau pressentimento. Ao terminar a conversa com `E`, a transição leva o jogador ao corredor do Bloco de Aula 1.
- O dormitório é acessado pelo ponto `Residencia Estudantil` no mapa. O jogador pode tentar voltar uma vez por período (dia, tarde ou noite); se a porta estiver trancada, a tentativa é consumida. Sem a chave, há 50% de chance de a porta estar trancada. A chave aparece no corredor do Bloco de Aula 1 e pode ser pega com `E`; depois disso, o dormitório fica sempre acessível. Ao entrar, o colega comenta sobre a volta do protagonista.
- `assets/` — imagens usadas pelo jogo. `Menu.png` e um spritesheet de fundo com 4 colunas e 5 linhas (20 frames); cada quadro e recortado automaticamente e interpolado para animar suavemente o menu.
- `assets/dialogoM.png` e `assets/dialogoF.png` — sprites de diálogo masculino e feminino, exibidos também como retratos na seleção de gênero. Ambos usam uma grade de 6 colunas por 2 linhas (2172 × 724 px).
- `assets/fonts/SpecialElite-Regular.ttf` — fonte do jogo.
- `data/` — arquivos de dados gerados pelo jogo.
- `build/bin/` — executável compilado.
- `build/obj/` — arquivos objeto antigos ou de compilação.
- O relógio da partida começa às 07:00 e completa um ciclo de 24 horas a cada 7 minutos reais; a interface exibe apenas horas e minutos (`HH:MM`), sem segundos.
- O cenário do campo muda conforme o horário: dia das 06:00 às 16:59, fim de tarde das 17:00 às 19:59 e noite das 20:00 às 05:59. Com sanidade abaixo de 50, o cenário de terror prevalece independentemente do horário.
- Ao teleportar para `Bloco de Aula 1`, o jogo alterna entre `assets/bloco_de_aula_dia.png` e `assets/bloco_de_aula_noite.png` conforme o horário; com sanidade abaixo de 50, usa `assets/bloco_de_aula_Terror.png`. Teleportar para outro ponto restaura o cenário externo adequado ao horário e à sanidade.
- `assets/Bloco_Aula_carregamento.png` aparece ao iniciar o jogo e ao teleportar para pontos do mapa cujos nomes começam com `Bloco`. `assets/Tela de Carregar_Futebol.png` continua sendo usada para o campo.
- As duas imagens do Bloco de Aula 1 usam a mesma área virtual de `2172 x 724`; a imagem normal é recortada centralmente, sem deformação, para manter o zoom e o posicionamento semelhantes ao cenário de terror.
- A função `alterar_cenario()` em `jogo.c` troca a imagem e recalcula a escala para cobrir a tela sem distorcer a proporção. Os horários e imagens usados pelo sistema automático são escolhidos em `atualizar_cenario()`.
- `.vscode/` — configuração de compilação e debug.

## Conteúdos da atividade

- **Modularização:** cada responsabilidade do jogo fica em módulos `.c` e `.h`; `main.c` inicializa a Allegro e delega a partida a `jogo.c`.
- **Lista:** as pistas ficam em uma lista sequencial alocada dinamicamente (`Pista *`). `pistas.c` cria e libera a lista, busca pistas por ID e persiste as pistas encontradas.
- **Pilha (LIFO):** ao encontrar uma pista, o jogo empilha seu ID como um novo eco. `V` mostra o eco mais recente primeiro; `Enter` remove esse eco da pilha, sem apagar a pista da lista.
- **Fila (FIFO):** cada pista encontrada entra no fim da fila de investigação. `Q` mostra primeiro a pista mais antiga; `Enter` a retira da fila como investigada, sem apagar a pista da lista.
- **Tema:** o caderno representa a investigação do mistério; as pistas persistidas são restauradas nas estruturas ao iniciar uma partida. Remover um eco ou investigar uma pista altera a pilha/fila da sessão, mas não apaga a pista salva. A lista em `P` é ordenada alfabeticamente apenas para exibição, sem alterar sua ordem interna.

## Compilar no VS Code

O `Ctrl+Shift+B` usa a tarefa **Compilar School Horror**, configurada para Linux com `/usr/bin/gcc` e as bibliotecas Allegro 5 instaladas no sistema. A tarefa compila os módulos `.c` do jogo (incluindo `estruturas.c`) e gera `build/bin/School_Horror`.

Se o compilador ou as bibliotecas Allegro estiverem em outro local, ajuste os argumentos da tarefa em `.vscode/tasks.json`.

## O que foi removido

- `personagem/demo.c` — era um programa de teste separado e possuía outro `main`.
- `Inicio.c` — era outro programa de teste da animação.
- executáveis antigos (`.exe`) — não são necessários para compilar o projeto.
- cópia local do código-fonte da Allegro — o projeto deve usar a Allegro instalada no MSYS2.
- pasta `.git` — histórico do repositório não é necessário para executar o jogo.

Também foram removidas funções/variáveis que não eram usadas pela partida atual, como a expansão de pistas e o contador `salas_visitadas`.

## Correção importante

O sistema de diálogo anteriormente carregava uma nova fonte dentro de `dialogo_desenhar()` a cada quadro. Isso poderia criar centenas de fontes durante o jogo. Agora ele usa a fonte que já foi carregada no `main.c`.
