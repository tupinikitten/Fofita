#ifndef PREVIA_CENA_H
#define PREVIA_CENA_H
#include <SDL2/SDL.h>
#include "video_config.h"
void previa_cena_reset(void);
void previa_cena_fechar(void);
int previa_cena_desenhar(SDL_Renderer *r, SDL_Rect area, int modo, DmgAjustes ajustes, GbcAjustes gbc, int foco);
/* Cena de teste (rampas, cores, linhas finas, xadrez): alterna com a fazenda. */
int previa_cena_teste_ativa(void);
void previa_cena_teste_alternar(void);
#endif
