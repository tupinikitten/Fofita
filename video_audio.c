#include "video_audio.h"
#include "libretro.h"
#include "ui_shapes.h"
#include <SDL2/SDL_image.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;
SDL_Texture *textura_jogo = NULL;
SDL_AudioDeviceID dispositivo_audio;
static int audio_rate;
static bool audio_paused=true;

int formato_de_cor = SDL_PIXELFORMAT_RGB555;
float proporcao_video = 0.0f;

static int modo_menu_ativo = 0;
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

/* O dashboard usa as coordenadas historicas 1280x720.
   SDL_RenderSetLogicalSize calcula uma unica escala uniforme para qualquer
   janela (720p, 1080p ou redimensionada), sem alterar o renderer manualmente.
   Remover a escala extra evita desenhar apenas 2/3 da janela em 1080p. */
void configurar_video_menu(void) {
    if (!renderer) return;
    SDL_RenderSetScale(renderer, 1.0f, 1.0f);
    SDL_RenderSetLogicalSize(renderer, FOFITA_UI_W, FOFITA_UI_H);
    modo_menu_ativo=1;
}

void configurar_video_jogo(void) {
    if (!renderer) return;
    modo_menu_ativo=0;
    SDL_RenderSetLogicalSize(renderer,0,0);
    SDL_RenderSetScale(renderer,1.0f,1.0f);
    SDL_RenderSetViewport(renderer,NULL);
}

void atualizar_video_redimensionado(void) {
    if(modo_menu_ativo) configurar_video_menu();
}

void obter_tamanho_ui(int *w,int *h) {
    if(w) *w=FOFITA_UI_W;
    if(h) *h=FOFITA_UI_H;
}

bool init_video_audio(void) {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER);
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);

    /* Suaviza o reescalonamento de PNGs e demais texturas da UI. */
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

    /* O dispositivo sera aberto na frequencia negociada pelo core. */

    window = SDL_CreateWindow("Fofita", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  1280, 720, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if(!renderer) renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
    if(!renderer) return false;
    configurar_video_menu();
    return true;
}

bool configurar_audio_core(int rate) {
    if(rate<8000 || rate>192000) return false;
    if(dispositivo_audio && audio_rate==rate) return true;
    SDL_AudioSpec spec={0};
    spec.freq=rate;
    spec.format=AUDIO_S16SYS;
    spec.channels=2;
    spec.samples=1024;
    if(dispositivo_audio) SDL_CloseAudioDevice(dispositivo_audio);
    dispositivo_audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
    audio_rate=dispositivo_audio?rate:0;
    if(!dispositivo_audio) return false;
    SDL_PauseAudioDevice(dispositivo_audio,audio_paused?1:0);
    return true;
}

void fechar_video_audio(void) {
    if(dispositivo_audio) SDL_CloseAudioDevice(dispositivo_audio);
    dispositivo_audio=0;
    audio_rate=0;
    limpar_frame_armazenado();
    if (textura_jogo) {
        SDL_DestroyTexture(textura_jogo);
    }
    ui_shapes_close();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    IMG_Quit();
    SDL_Quit();
}

void descartar_textura_jogo(void) {
    limpar_frame_armazenado();
    if (textura_jogo) {
        SDL_DestroyTexture(textura_jogo);
        textura_jogo = NULL;
    }
}

void limpar_audio(void) {
    if (dispositivo_audio) SDL_ClearQueuedAudio(dispositivo_audio);
}

void pausar_audio(bool pausado) {
    audio_paused=pausado;
    if (dispositivo_audio)
        SDL_PauseAudioDevice(dispositivo_audio,pausado ? 1 : 0);
}

void retro_video_refresh_cb(const void *data, unsigned width, unsigned height, size_t pitch) {
    if (!renderer || !data || data == RETRO_HW_FRAME_BUFFER_VALID ||
        !width || !height || width > INT_MAX || height > INT_MAX || pitch > INT_MAX)
        return;

    const int bpp = SDL_BYTESPERPIXEL(formato_de_cor);
    if (bpp < 1 || bpp > 4 || width > pitch / (size_t)bpp) return;

    int textura_w = 0, textura_h = 0;
    Uint32 textura_formato = SDL_PIXELFORMAT_UNKNOWN;
    if (textura_jogo)
        SDL_QueryTexture(textura_jogo, &textura_formato, NULL, &textura_w, &textura_h);

    /* O core pode renegociar dimensoes ou formato durante a sessao. */
    if (!textura_jogo || textura_w != (int)width || textura_h != (int)height ||
        textura_formato != (Uint32)formato_de_cor) {
        SDL_Texture *nova = SDL_CreateTexture(renderer, formato_de_cor,
                                              SDL_TEXTUREACCESS_STREAMING,
                                              (int)width, (int)height);
        if (!nova) return;
        if (SDL_UpdateTexture(nova, NULL, data, (int)pitch) != 0) {
            SDL_DestroyTexture(nova);
            return;
        }
        if (textura_jogo) SDL_DestroyTexture(textura_jogo);
        textura_jogo = nova;
        limpar_frame_armazenado();
    } else if (SDL_UpdateTexture(textura_jogo, NULL, data, (int)pitch) != 0) {
        return;
    }
    registrar_frame(data, width, height, pitch);
}

void retro_audio_sample_cb(int16_t left, int16_t right) {
    int16_t frame[2] = {left, right};
    retro_audio_sample_batch_cb(frame,1);
}

size_t retro_audio_sample_batch_cb(const int16_t *data, size_t frames) {
    if(!data || !frames || frames>192000u) return 0;
    if(!dispositivo_audio || audio_paused) return frames;
    /* Limite de 250 ms; descartar excesso em vez de acumular atraso. */
    Uint32 cap=(Uint32)audio_rate;
    Uint32 queued=SDL_GetQueuedAudioSize(dispositivo_audio);
    size_t bytes=frames*2*sizeof(int16_t);
    if(queued>=cap || bytes>cap-queued) return frames;
    return SDL_QueueAudio(dispositivo_audio,data,(Uint32)bytes)==0?frames:0;
}
bool game_video_rect(SDL_Rect *out) {
    if(!out || !renderer || !textura_jogo) return false;
    int w=0,h=0,tw=0,th=0;
    if(SDL_GetRendererOutputSize(renderer,&w,&h)!=0 ||
       SDL_QueryTexture(textura_jogo,NULL,NULL,&tw,&th)!=0 ||
       w<=0 || h<=0 || tw<=0 || th<=0) return false;
    double aspect=proporcao_video>0 && isfinite(proporcao_video)?
        proporcao_video:(double)tw/th;
    int dw=w,dh=h;
    if((double)w/h>aspect) dw=(int)(h*aspect+0.5);
    else dh=(int)(w/aspect+0.5);
    if(dw<1 || dh<1 || dw>w || dh>h) return false;
    *out=(SDL_Rect){(w-dw)/2,(h-dh)/2,dw,dh};
    return true;
}
