#ifndef IMAGEM_SEGURA_H
#define IMAGEM_SEGURA_H
#include <SDL2/SDL_image.h>

/* Limites iniciais de recursos para capas, moldes e wallpapers estaticos.
   A verificacao de dimensoes apos decode nao impede toda alocacao do codec. */
static inline SDL_Surface *imagem_carregar(const char *path) {
    if(!path || !*path) return NULL;
    SDL_RWops *rw=SDL_RWFromFile(path,"rb");
    if(!rw) return NULL;
    Sint64 n=SDL_RWsize(rw);
    if(n<=0 || n>64LL*1024*1024) { SDL_RWclose(rw); return NULL; }
    SDL_Surface *s=IMG_Load_RW(rw,1);
    if(s && (s->w<=0 || s->h<=0 || s->w>8192 || s->h>8192 ||
             (Uint64)s->w*(Uint64)s->h>16777216ULL)) {
        SDL_FreeSurface(s); return NULL;
    }
    return s;
}
static inline SDL_Texture *imagem_textura(SDL_Renderer *r,const char *path) {
    if(!r) return NULL;
    SDL_Surface *s=imagem_carregar(path);
    if(!s) return NULL;
    SDL_Texture *t=SDL_CreateTextureFromSurface(r,s);
    SDL_FreeSurface(s);
    return t;
}
#endif
