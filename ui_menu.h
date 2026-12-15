#ifndef UI_MENU_H
#define UI_MENU_H

#include <SDL2/SDL.h>
#include "console_registry.h"

/* Preset visual realmente ativo: respeita contraste automatico do wallpaper. */
typedef enum { UI_PRESET_LIGHT=0, UI_PRESET_DARK=1, UI_PRESET_COLORFUL=2 } UiPreset;
UiPreset ui_menu_preset_ativo(void);

typedef enum {
    MENU_ACAO_NENHUMA = 0,
    MENU_ACAO_INICIAR_JOGO,   /* iniciar o jogo em foco no console selecionado */
    MENU_ACAO_SAIR            /* fechar o Fofita */
} MenuAcao;

/* Precisa ser chamado depois de init_video_audio() e init_carousel(). */
int  ui_menu_init(void);
void ui_menu_fechar(void);

/* Navegacao por teclado. Devolve o que o main precisa fazer em seguida. */
MenuAcao ui_menu_tecla(SDL_Keycode tecla, Uint16 modificadores);

/* Retorna 1 quando o remapeamento consumiu o evento SDL bruto. */
int ui_menu_capturar_remapeamento(const SDL_Event *event);

void ui_menu_desenhar(void);

/* Console selecionado no cabecalho (NULL se nenhum estiver visivel). */
const ConsoleConfig *ui_menu_console_atual(void);

/* Volta o foco para o carrossel (usado ao retornar de um jogo). */
void ui_menu_focar_carrossel(void);
void ui_menu_fechar_favoritos(void);
void ui_menu_jogo_pausado(const char *titulo);
void ui_menu_abrir_controles(const ConsoleConfig *console);

/* Mensagem temporaria no topo da area do carrossel. */
void ui_menu_aviso(const char *mensagem);

/* Arrastar PNG/JPG para a janela abre a previa de wallpaper. */
void ui_menu_wallpaper_solto(const char *caminho);
MenuAcao ui_menu_clique(int mx, int my);
/* Arrastar com o botao esquerdo (roda de cores) e soltar. */
void ui_menu_arrastar(int mx, int my);
void ui_menu_soltar(void);
/* Cores das janelas conforme o estilo ativo da barra lateral. */
typedef struct {
    SDL_Color veu;       /* escurece o fundo atras da janela */
    SDL_Color fundo, borda;
    SDL_Color tinta, suave;
    SDL_Color campo;     /* botoes e areas internas */
    SDL_Color destaque;  /* contorno do item em foco */
    SDL_Color alerta;    /* mensagens */
    SDL_Color botao, botao_tinta;
    int botao_cheio;     /* botoes preenchidos com o destaque (colorful) */
} UiEstiloJanela;
UiEstiloJanela ui_menu_estilo_janela(void);
/* Retangulo arredondado suave; borda=0 preenche. */
void ui_menu_retangulo(SDL_Rect r, int raio, SDL_Color cor, int borda);
void ui_menu_rolagem(int direcao);
void ui_menu_controle_conectado(int sim);

#endif
