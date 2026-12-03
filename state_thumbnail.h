#ifndef STATE_THUMBNAIL_H
#define STATE_THUMBNAIL_H
#include <stdbool.h>
#include <SDL2/SDL.h>

/* Executar somente depois de salvar o .fst com sucesso. O sidecar BMP
   nao participa da serializacao nem e usado para restaurar o jogo. */
bool state_thumbnail_capture(unsigned slot);
/* Retorna textura opcional; o chamador e dono dela e deve destrui-la. */
SDL_Texture *state_thumbnail_load(unsigned slot,SDL_Renderer *renderer);
#endif
