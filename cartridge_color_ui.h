#ifndef CARTRIDGE_COLOR_UI_H
#define CARTRIDGE_COLOR_UI_H

/* Tela "Cor do cartucho": paleta, cores do usuario e editores de cor.
   Funciona com mouse, teclado e controle. Coordenadas logicas. */

#include <SDL2/SDL.h>
#include "console_registry.h"

/* Abre para o cartucho em foco no carrossel. Retorna 0 se nao houver jogo. */
int  cores_ui_abrir(void);
int  cores_ui_ativa(void);
void cores_ui_liberar(void);      /* fecha a tela e libera as texturas */
void cores_ui_tecla(SDL_Keycode tecla);
void cores_ui_clique(int x, int y);
void cores_ui_arrastar(int x, int y);
void cores_ui_soltar(void);
void cores_ui_desenhar(SDL_Renderer *r, int vw, int vh);

#endif
