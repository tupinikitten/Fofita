#include "imagem_segura.h"
#include "cartridge_visual.h"
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static SDL_Surface *carregar_rgba(const char *caminho) {
    SDL_Surface *s = imagem_carregar(caminho);
    if (!s) return NULL;
    SDL_Surface *c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(s);
    return c;
}

void cartucho_visual_liberar(CartuchoVisual *v) {
    SDL_Texture **t[] = {&v->base, &v->aceso, &v->halo,
                         &v->cintilacao[0], &v->cintilacao[1]};
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i) {
        if (*t[i]) SDL_DestroyTexture(*t[i]);
        *t[i] = NULL;
    }
    v->pronto = 0;
    v->camadas = NULL;
}

/* Camada opcional na mesma pasta do molde, obrigatoriamente do mesmo tamanho. */
static SDL_Surface *carregar_camada(const ConsoleConfig *c, const char *nome,
                                    const SDL_Surface *molde) {
    const char *barra = strrchr(c->caminho_molde, '/');
    if (!barra) return NULL;
    char caminho[256];
    int n = snprintf(caminho, sizeof(caminho), "%.*s%s",
                     (int)(barra - c->caminho_molde + 1), c->caminho_molde, nome);
    if (n < 0 || (size_t)n >= sizeof(caminho)) return NULL;
    SDL_Surface *s = carregar_rgba(caminho);
    if (s && (s->w != molde->w || s->h != molde->h)) {
        printf("Aviso: %s precisa ter o tamanho do molde; ignorado.\n", caminho);
        SDL_FreeSurface(s);
        s = NULL;
    }
    return s;
}

int cartucho_camadas_abrir(CartuchoCamadas *c, const ConsoleConfig *console) {
    memset(c, 0, sizeof(*c));
    if (!console || !console->caminho_molde) return 0;
    c->console = console;
    c->molde = carregar_rgba(console->caminho_molde);
    if (!c->molde) return 0;
    c->verso = carregar_camada(console, "cartridge_back.png", c->molde);
    c->placa = carregar_camada(console, "cartridge_chipset.png", c->molde);
    return 1;
}

void cartucho_camadas_fechar(CartuchoCamadas *c) {
    if (c->molde) SDL_FreeSurface(c->molde);
    if (c->verso) SDL_FreeSurface(c->verso);
    if (c->placa) SDL_FreeSurface(c->placa);
    memset(c, 0, sizeof(*c));
}

/* Consome a superficie. */
static SDL_Texture *para_textura(SDL_Renderer *r, SDL_Surface *s,
                                 SDL_BlendMode modo) {
    if (!s) return NULL;
    SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
    SDL_FreeSurface(s);
    if (t) {
        SDL_SetTextureBlendMode(t, modo);
#if SDL_VERSION_ATLEAST(2,0,12)
        SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
#endif
    }
    return t;
}

static int mesma_cor(const CorCartucho *a, const CorCartucho *b) {
    return !strcmp(a->id, b->id) && a->r == b->r && a->g == b->g &&
           a->b == b->b && a->material == b->material;
}

int cartucho_visual_serve(const CartuchoVisual *v, const CartuchoCamadas *c,
                          const CorCartucho *cor) {
    return v->pronto && v->camadas == c && mesma_cor(&v->cor, cor);
}

void cartucho_visual_aplicar(CartuchoVisual *v, const CartuchoCamadas *c,
                             SDL_Renderer *r, const CorCartucho *cor) {
    if (!c || !c->molde || !r || !cor) return;
    CorCartucho efetiva = *cor;
    cores_respeitar_console(c->console, &efetiva);
    if (cartucho_visual_serve(v, c, &efetiva)) return;
    cartucho_visual_liberar(v);
    v->camadas = c;
    v->cor = efetiva;
    v->pronto = 1; /* mesmo com falha: nao repetir a cada quadro */
    v->base = para_textura(r, cores_compor(c->molde, c->verso, c->placa,
                                           c->console, &efetiva, 0), SDL_BLENDMODE_BLEND);
    if (efetiva.material == MAT_BRILHO_ESCURO) {
        v->aceso = para_textura(r, cores_compor(c->molde, c->verso, c->placa,
                                c->console, &efetiva, 1), SDL_BLENDMODE_BLEND);
        v->halo = para_textura(r, cores_compor_halo(c->molde), SDL_BLENDMODE_ADD);
    } else if (efetiva.material == MAT_GLITTER) {
        for (int i = 0; i < 2; ++i)
            v->cintilacao[i] = para_textura(r,
                cores_compor_cintilacao(c->molde, &efetiva, i), SDL_BLENDMODE_ADD);
    }
}

static void copiar(SDL_Renderer *r, SDL_Texture *t, const SDL_Rect *rect,
                   int intensidade, int alfa) {
    if (!t || alfa <= 0) return;
    SDL_SetTextureColorMod(t, (Uint8)intensidade, (Uint8)intensidade,
                           (Uint8)intensidade);
    SDL_SetTextureAlphaMod(t, (Uint8)(alfa > 255 ? 255 : alfa));
    SDL_RenderCopy(r, t, NULL, rect);
}

void cartucho_visual_desenhar(CartuchoVisual *v, SDL_Renderer *r,
                              const SDL_Rect *rect, int intensidade, float luz) {
    if (!v->base || !v->camadas || !v->camadas->molde) return;
    if (luz < 0) luz = 0;
    if (luz > 1) luz = 1;
    if (v->cor.material == MAT_BRILHO_ESCURO && luz > 0) {
        /* Laterais brilham menos que o cartucho em foco, mas continuam acesos. */
        float forca = 0.35f + 0.65f * (intensidade / 255.0f);
        float ex = (float)rect->w / v->camadas->molde->w;
        float ey = (float)rect->h / v->camadas->molde->h;
        int mx = (int)lroundf(HALO_MARGEM * ex);
        int my = (int)lroundf(HALO_MARGEM * ey);
        SDL_Rect fora = {rect->x - mx, rect->y - my,
                         rect->w + 2 * mx, rect->h + 2 * my};
        copiar(r, v->halo, &fora, 255, (int)(230 * luz * forca));
        int aceso = intensidade + (int)((215 - intensidade) * (intensidade < 215));
        copiar(r, v->base, rect, intensidade, (int)(255 * (1 - luz * 0.85f)));
        copiar(r, v->aceso, rect, aceso, (int)(255 * luz));
        return;
    }
    copiar(r, v->base, rect, intensidade, 255);
    if (v->cor.material == MAT_GLITTER) {
        float t = SDL_GetTicks() / 520.0f;
        for (int i = 0; i < 2; ++i) {
            float onda = 0.5f + 0.5f * sinf(t + i * 3.14159f);
            copiar(r, v->cintilacao[i], rect, intensidade,
                   (int)(230 * onda * onda));
        }
    }
}
