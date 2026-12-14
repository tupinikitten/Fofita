#include "game_video.h"
#include "libretro.h"
#include "shader_manager.h"
#include "video_math.h"
#include "video_config.h"
#include "video_audio.h"
#include <stdlib.h>
#include <limits.h>
#include <string.h>

SDL_Texture *textura_jogo = NULL;
int formato_de_cor = SDL_PIXELFORMAT_RGB555;
float proporcao_video = 0.0f;
int video_escala = 0, video_filtro = 0, video_proporcao = 0;

/* Copia leve do ultimo framebuffer Libretro. Evita ler texturas SDL
   bloqueadas (SDL_LockTexture e write-only) e nao captura overlays/UI. */
static unsigned char *ultimo_frame_bytes=NULL;
static size_t ultimo_frame_cap=0;
static int ultimo_frame_w=0,ultimo_frame_h=0,ultimo_frame_pitch=0;
static Uint32 ultimo_frame_format=0;

static void limpar_frame_armazenado(void) {
    free(ultimo_frame_bytes);
    ultimo_frame_bytes=NULL;
    ultimo_frame_cap=0;
    ultimo_frame_w=ultimo_frame_h=ultimo_frame_pitch=0;
    ultimo_frame_format=0;
}
static void registrar_frame(const void *data,unsigned w,unsigned h,size_t pitch) {
    if(!data || !w || !h || w>2048u || h>1536u) return;
    const int bpp=SDL_BYTESPERPIXEL(formato_de_cor);
    if(bpp<1 || bpp>4) return;
    const size_t row=(size_t)w*(size_t)bpp;
    if(pitch<row || pitch>16384u) return;
    const size_t bytes=row*(size_t)h;
    if(bytes>16u*1024u*1024u) return;
    if(bytes>ultimo_frame_cap) {
        unsigned char *temp=(unsigned char*)realloc(ultimo_frame_bytes,bytes);
        if(!temp) { limpar_frame_armazenado(); return; }
        ultimo_frame_bytes=temp;
        ultimo_frame_cap=bytes;
    }
    for(unsigned y=0;y<h;++y)
        memcpy(ultimo_frame_bytes+(size_t)y*row,
               (const unsigned char*)data+(size_t)y*pitch,row);
    ultimo_frame_w=(int)w;
    ultimo_frame_h=(int)h;
    ultimo_frame_pitch=(int)row;
    ultimo_frame_format=(Uint32)formato_de_cor;
}

SDL_Surface *copiar_frame_jogo_atual(void) {
    if(!ultimo_frame_bytes || !ultimo_frame_w || !ultimo_frame_h) return NULL;
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(
        0,ultimo_frame_w,ultimo_frame_h,32,SDL_PIXELFORMAT_ARGB8888);
    if(!surface) return NULL;
    if(SDL_ConvertPixels(ultimo_frame_w,ultimo_frame_h,
           ultimo_frame_format,ultimo_frame_bytes,ultimo_frame_pitch,
           SDL_PIXELFORMAT_ARGB8888,surface->pixels,surface->pitch)!=0) {
        SDL_FreeSurface(surface);
        return NULL;
    }
    return surface;
}

/* Copia do ultimo frame para o Slang, que renderiza na resolucao final
   (o ponteiro do core so e valido durante o callback). */
static unsigned char *quadro;
static size_t quadro_capacidade;
static int quadro_w, quadro_h, quadro_novo;
static Uint32 quadro_formato;
static SDL_Texture *textura_slang;
static SDL_Texture *textura_sharp;
static int sharp_w, sharp_h;

static void descartar_sharp(void) {
    if (textura_sharp) SDL_DestroyTexture(textura_sharp);
    textura_sharp = NULL;
    sharp_w = sharp_h = 0;
}
static int slang_w, slang_h, slang_valida;

static void descartar_saida_slang(void) {
    if (textura_slang) SDL_DestroyTexture(textura_slang);
    textura_slang = NULL;
    slang_w = slang_h = slang_valida = 0;
}

void descartar_textura_jogo(void) {
    limpar_frame_armazenado();
    shader_fechar();
    descartar_sharp();
    descartar_saida_slang();
    free(quadro);
    quadro = NULL;
    quadro_capacidade = 0;
    quadro_w = quadro_h = quadro_novo = 0;
    if (textura_jogo) {
        SDL_DestroyTexture(textura_jogo);
        textura_jogo = NULL;
    }
}

static void guardar_quadro(const void *data, int w, int h, size_t pitch) {
    size_t linha = (size_t)w * SDL_BYTESPERPIXEL((Uint32)formato_de_cor);
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096 || pitch < linha) return;
    /* O preset atual e estatico (sem tempo/historico). Reusar somente quando
       todos os pixels e o formato coincidem; nao aplicar a presets temporais. */
    if (!shader_temporal(video_shader) && quadro_w == w && quadro_h == h && quadro_formato == (Uint32)formato_de_cor) {
        int iguais = 1;
        for (int y=0; y<h; ++y)
            if (memcmp(quadro+y*linha,(const unsigned char *)data+y*pitch,linha)!=0) { iguais=0; break; }
        if (iguais) return;
    }
    quadro_w = 0; /* invalida ate a copia terminar */
    if (linha * h > quadro_capacidade) {
        unsigned char *novo = realloc(quadro, linha * h);
        if (!novo) return;
        quadro = novo;
        quadro_capacidade = linha * h;
    }
    for (int y = 0; y < h; ++y)
        memcpy(quadro + y * linha, (const unsigned char *)data + y * pitch, linha);
    quadro_w = w;
    quadro_h = h;
    quadro_formato = (Uint32)formato_de_cor;
    quadro_novo = 1;
}

void retro_video_refresh_cb(const void *data, unsigned width, unsigned height, size_t pitch) {
    if (data && data != RETRO_HW_FRAME_BUFFER_VALID) {
        /* O core fornece dimensoes/pitch externos; validar antes de qualquer
           leitura ou conversao para int. NULL continua sendo frame repetido. */
        Uint32 fmt = (Uint32)formato_de_cor;
        if (!renderer || width == 0 || height == 0 || width > 4096 || height > 4096 ||
            (fmt != SDL_PIXELFORMAT_RGB555 && fmt != SDL_PIXELFORMAT_RGB565 &&
             fmt != SDL_PIXELFORMAT_ARGB8888 && fmt != SDL_PIXELFORMAT_RGBA32) ||
            pitch < (size_t)width * SDL_BYTESPERPIXEL(fmt) || pitch > INT_MAX ||
            (height > 1 && pitch > (SIZE_MAX - (size_t)width * SDL_BYTESPERPIXEL(fmt)) / (height - 1)))
            return;
        int textura_w = 0, textura_h = 0;
        Uint32 textura_fmt = SDL_PIXELFORMAT_UNKNOWN;
        if (textura_jogo &&
            SDL_QueryTexture(textura_jogo, &textura_fmt, NULL, &textura_w, &textura_h) != 0)
            return;

        /* Alguns nucleos podem alterar a resolucao durante a execucao.
           Os shaders continuam carregados: apenas a textura e recriada. */
        if (!textura_jogo || textura_w != (int)width || textura_h != (int)height ||
            textura_fmt != fmt) {
            SDL_Texture *nova = SDL_CreateTexture(renderer, fmt,
                                                 SDL_TEXTUREACCESS_STREAMING,
                                                 (int)width, (int)height);
            if (!nova) return;
            if (SDL_SetTextureBlendMode(nova, SDL_BLENDMODE_NONE) != 0) {
                SDL_DestroyTexture(nova);
                return;
            }
            if (SDL_UpdateTexture(nova, NULL, data, (int)pitch) != 0) {
                SDL_DestroyTexture(nova);
                return;
            }
            if (textura_jogo) SDL_DestroyTexture(textura_jogo);
            textura_jogo = nova;
            limpar_frame_armazenado();
            descartar_sharp();
            descartar_saida_slang();
            /* Game textures use nearest-neighbor scaling independently of the
               linear filtering used by PNGs and other interface assets. */
#if SDL_VERSION_ATLEAST(2, 0, 12)
            if (SDL_SetTextureScaleMode(textura_jogo, video_filtro == VIDEO_FILTRO_SUAVE ? SDL_ScaleModeLinear : SDL_ScaleModeNearest) != 0)
                SDL_Log("Nao foi possivel ativar escala nearest: %s", SDL_GetError());
#endif
        }
        if (fmt != SDL_PIXELFORMAT_RGBA32 && shader_usa_slang(video_shader) && !shader_falhou())
            guardar_quadro(data, (int)width, (int)height, pitch);

        int shader_pitch = 0;
        const void *processed = fmt == SDL_PIXELFORMAT_RGBA32 ? NULL :
            shader_processar(data, (int)width, (int)height, (int)pitch, formato_de_cor, &shader_pitch);
        /* A imagem original fica sempre atualizada: e o fallback imediato. */
        if (SDL_UpdateTexture(textura_jogo, NULL, processed ? processed : data,
                              processed ? shader_pitch : (int)pitch)==0)
            registrar_frame(data,width,height,pitch);
    }
}

/* Atualiza a saida Slang quando ha frame novo ou o destino muda de tamanho.
   Retorna a textura a desenhar, ou NULL para usar a imagem original. */
static SDL_Texture *aplicar_slang(int destino_w, int destino_h) {
    Uint32 fmt;
    if (SDL_QueryTexture(textura_jogo, &fmt, NULL, NULL, NULL)!=0 || fmt==SDL_PIXELFORMAT_RGBA32 ||
        !shader_usa_slang(video_shader) || shader_falhou() || quadro_w <= 0)
        return NULL;
    int w = destino_w > 4096 ? 4096 : destino_w;
    int h = destino_h > 4096 ? 4096 : destino_h;
    if (!shader_temporal(video_shader) && !quadro_novo && slang_valida && w == slang_w && h == slang_h)
        return textura_slang;

    const void *pixels = shader_slang_processar(
        quadro, quadro_w, quadro_h,
        quadro_w * (int)SDL_BYTESPERPIXEL(quadro_formato), quadro_formato, w, h);
    if (!pixels) { descartar_saida_slang(); return NULL; }
    if (!textura_slang || w != slang_w || h != slang_h) {
        descartar_saida_slang();
        textura_slang = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                          SDL_TEXTUREACCESS_STREAMING, w, h);
        if (!textura_slang) return NULL;
#if SDL_VERSION_ATLEAST(2, 0, 12)
        SDL_SetTextureScaleMode(textura_slang, SDL_ScaleModeNearest);
#endif
        if (SDL_SetTextureBlendMode(textura_slang, SDL_BLENDMODE_NONE) != 0) {
            descartar_saida_slang();
            return NULL;
        }
        slang_w = w;
        slang_h = h;
    }
    slang_valida = SDL_UpdateTexture(textura_slang, NULL, pixels, w * 4) == 0;
    if (slang_valida) quadro_novo = 0;
    return slang_valida ? textura_slang : NULL;
}

/* Sharp Bilinear: nearest inteiro, depois linear; sem readback ou DLL extra. */
static SDL_Texture *preparar_sharp(const SDL_Rect *d, int fw, int fh, int *falha_alvo, int adaptativo) {
#if SDL_VERSION_ATLEAST(2, 0, 12)
    int sx = d->w / fw, sy = d->h / fh;
    if (SDL_SetTextureScaleMode(textura_jogo, SDL_ScaleModeNearest) != 0) return 0;
    if (!adaptativo && d->w % fw == 0 && d->h % fh == 0) return NULL;
    if (sx < 1 || sy < 1 || (sx == 1 && sy == 1)) {
        SDL_SetTextureScaleMode(textura_jogo, SDL_ScaleModeLinear);
        return 0;
    }
    if (fw > 4096 || fh > 4096 || !SDL_RenderTargetSupported(renderer) ||
        SDL_GetRenderTarget(renderer)) return 0;
    if (sx > 4096 / fw) sx = 4096 / fw;
    if (sy > 4096 / fh) sy = 4096 / fh;
    int iw = fw*sx, ih = fh*sy;
    if (!textura_sharp || iw != sharp_w || ih != sharp_h) {
        descartar_sharp();
        textura_sharp = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888,
                                          SDL_TEXTUREACCESS_TARGET, iw, ih);
        if (!textura_sharp) return 0;
        if (SDL_SetTextureScaleMode(textura_sharp, SDL_ScaleModeLinear) != 0 ||
            SDL_SetTextureBlendMode(textura_sharp, SDL_BLENDMODE_NONE) != 0) {
            descartar_sharp();
            return 0;
        }
        sharp_w = iw; sharp_h = ih;
    }
    if (SDL_SetRenderTarget(renderer, textura_sharp) != 0) return 0;
    int ok = SDL_RenderCopy(renderer, textura_jogo, NULL, NULL) == 0;
    if (SDL_SetRenderTarget(renderer, NULL) != 0) {
        SDL_Log("Sharp Bilinear: falha ao restaurar alvo SDL: %s", SDL_GetError());
        *falha_alvo = 1;
        return NULL;
    }
    return ok ? textura_sharp : NULL;
#else
    (void)d; (void)fw; (void)fh; (void)falha_alvo; (void)adaptativo;
    return NULL;
#endif
}

/* Malha horizontal: UVs monotonicamente crescentes, sem recorte.
   Nenhuma textura nova ou readback; fallback se backend nao suporta geometria. */
static int desenhar_adaptativo(SDL_Texture *fonte, const SDL_Rect *original, const SDL_Rect *d) {
#if SDL_VERSION_ATLEAST(2, 0, 18)
    enum { N = 64 };
    SDL_Vertex vertices[2*(N+1)];
    int indices[6*N];
    float razao = (float)original->w / d->w;
    for (int i = 0; i <= N; ++i) {
        float u = (float)i/N;
        float x = d->x + d->w*video_adaptativo_x(u, razao);
        vertices[2*i] = (SDL_Vertex){{x,(float)d->y},{255,255,255,255},{u,0}};
        vertices[2*i+1] = (SDL_Vertex){{x,(float)d->y+d->h},{255,255,255,255},{u,1}};
        if (i < N) {
            int j = 6*i, k = 2*i;
            indices[j]=k; indices[j+1]=k+2; indices[j+2]=k+1;
            indices[j+3]=k+2; indices[j+4]=k+3; indices[j+5]=k+1;
        }
    }
    return SDL_RenderGeometry(renderer,fonte,vertices,2*(N+1),indices,6*N)==0;
#else
    (void)fonte; (void)original; (void)d;
    return 0;
#endif
}

void game_video_desenhar(const char *console_id) {
    if (!textura_jogo) return;

    int janela_w = 0, janela_h = 0;
    int jogo_w = 0, jogo_h = 0;
    if (SDL_GetRendererOutputSize(renderer, &janela_w, &janela_h) != 0 ||
        SDL_QueryTexture(textura_jogo, NULL, NULL, &jogo_w, &jogo_h) != 0)
        return;

    SDL_Rect destino;
    if (!video_calcular_destino(janela_w, janela_h, jogo_w, jogo_h, console_id,
                                proporcao_video, video_proporcao, video_escala,
                                &destino))
        return;

    SDL_Rect amplo;
    int expandir = (!console_id || strcmp(console_id,"nds")!=0) && (video_proporcao == VIDEO_PROP_ADAPTATIVO ||
                    video_proporcao == VIDEO_PROP_CONVENCIONAL) &&
        video_destino_adaptativo(janela_w, &destino, &amplo);
    int adaptativo = expandir && video_proporcao == VIDEO_PROP_ADAPTATIVO;
    int convencional = expandir && video_proporcao == VIDEO_PROP_CONVENCIONAL;
    const SDL_Rect *saida = convencional ? &amplo : &destino;
    /* Slang controla a propria amostragem; a geometria final independe do shader. */
    /* Evitar persistencia LCD em cima da alternancia de sprites do Atari. */
    const bool lcd_atari = console_id && strcmp(console_id,"atari2600")==0 &&
        (shader_temporal(video_shader) || video_shader==SHADER_GBC_LCD);
    SDL_Texture *fonte = lcd_atari ? NULL : aplicar_slang(saida->w, saida->h);
    if (!fonte) {
        if (video_filtro == VIDEO_FILTRO_SHARP) {
            int falha_alvo = 0;
            fonte = preparar_sharp(saida, jogo_w, jogo_h, &falha_alvo, adaptativo);
            if (falha_alvo) return;
        }
#if SDL_VERSION_ATLEAST(2, 0, 12)
        else
            SDL_SetTextureScaleMode(textura_jogo, video_filtro == VIDEO_FILTRO_SUAVE ?
                                    SDL_ScaleModeLinear : SDL_ScaleModeNearest);
#endif
        if (!fonte) fonte = textura_jogo;
    }
    if (adaptativo && desenhar_adaptativo(fonte, &destino, &amplo)) return;
    SDL_RenderCopy(renderer, fonte, NULL, saida);
}
