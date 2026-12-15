#ifndef UI_CAROUSEL_H
#define UI_CAROUSEL_H

#include <stddef.h>
#include <SDL2/SDL.h>
#include "console_registry.h"
#include "ui_game_view.h"

void init_carousel(void);
/* Desenha o carrossel centralizado dentro de 'area' (coordenadas da janela). */
void desenhar_carousel(SDL_Rect area);
void mover_carousel_esquerda(void);
void mover_carousel_direita(void);
void fechar_carousel(void);
void carousel_recarregar_cards(void);
/* Quantidade de capas exclusivas reconhecidas para o console em uso. */
size_t carousel_contar_cards_exclusivos(void);
/* Grade digital: navegacao vertical e clique nos cards visiveis.
   O clique retorna 0 fora, 1 ao selecionar, 2 no card ja selecionado. */
int carousel_mover_grade_vertical(int direcao);
int carousel_clicar_grade(int x,int y,SDL_Rect area);
const char *obter_caminho_jogo_atual(void);
/* Console e arte da etiqueta do jogo em foco (NULL se nao houver). */
const ConsoleConfig *carousel_console_atual(void);
SDL_Texture *carousel_capa_atual(void);

/* Seleciona o catálogo do console; NULL exibe a seleção vazia. */
void carousel_definir_console(const ConsoleConfig *console);
typedef struct {
    bool favoritos;
    bool com_capa;
} FiltrosJogos;
FiltrosJogos carousel_filtros(void);
void carousel_definir_filtros(FiltrosJogos filtros);
bool carousel_jogo_favorito(void);
bool carousel_alternar_favorito(const char *rom);
void carousel_exibir_grade_favoritos(bool exibir);
void carousel_desenhar_grade_favoritos(SDL_Rect area,
                                       GameViewMode (*modo_console)(const ConsoleConfig *));
size_t carousel_console_total_jogos(const ConsoleConfig *console);
size_t carousel_total_visiveis(void);
bool carousel_console_tem_jogos(const ConsoleConfig *console);
bool carousel_na_borda_esquerda(bool grade);
size_t carousel_posicao_atual(void);
/* Nome do jogo em foco, sem a extensao. Retorna 0 se nao houver jogo. */
int carousel_nome_jogo_atual(char *saida, size_t capacidade);

#endif
