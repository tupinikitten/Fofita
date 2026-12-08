#ifndef CARTRIDGE_VISUAL_H
#define CARTRIDGE_VISUAL_H

/* Texturas de um cartucho colorido. Sao recriadas somente quando a cor muda. */

#include <SDL2/SDL.h>
#include "cartridge_color.h"

/* Camadas de um console, carregadas uma vez. */
typedef struct {
    const ConsoleConfig *console;
    SDL_Surface *molde;      /* RGBA32 */
    /* Opcionais, na mesma pasta do molde e com o mesmo tamanho: */
    SDL_Surface *verso;      /* cartridge_back.png */
    SDL_Surface *placa;      /* cartridge_chipset.png */
} CartuchoCamadas;

/* Texturas de um console em uma cor. Comecar zerado. */
typedef struct {
    const CartuchoCamadas *camadas;
    SDL_Texture *base;
    SDL_Texture *aceso;      /* so para o brilho no escuro */
    SDL_Texture *halo;
    SDL_Texture *cintilacao[2];
    CorCartucho cor;         /* cor das texturas atuais */
    int pronto;
} CartuchoVisual;

/* Retorna 0 se o molde do console nao existir. */
int cartucho_camadas_abrir(CartuchoCamadas *c, const ConsoleConfig *console);
void cartucho_camadas_fechar(CartuchoCamadas *c);
/* Verdadeiro se as texturas ja sao destas camadas e desta cor. */
int cartucho_visual_serve(const CartuchoVisual *v, const CartuchoCamadas *c,
                          const CorCartucho *cor);
/* Nao faz nada se ja servir. */
void cartucho_visual_aplicar(CartuchoVisual *v, const CartuchoCamadas *c,
                             SDL_Renderer *r, const CorCartucho *cor);
void cartucho_visual_liberar(CartuchoVisual *v);
/* 'rect' e a area do canvas do molde. 'intensidade' escurece os laterais;
   'luz' (0 a 1) e a intensidade do brilho no escuro. */
void cartucho_visual_desenhar(CartuchoVisual *v, SDL_Renderer *r,
                              const SDL_Rect *rect, int intensidade, float luz);

#endif
