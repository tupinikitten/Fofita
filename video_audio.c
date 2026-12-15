#include "video_audio.h"
#include "libretro.h"
#include "ui_shapes.h"
#include "video_math.h"
#include <SDL2/SDL_image.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;
SDL_AudioDeviceID dispositivo_audio;
static int audio_rate;
static int audio_core_rate;
static SDL_AudioStream *audio_stream;
static bool audio_paused=true;


static int modo_menu_ativo = 0;
static SDL_AudioDeviceID dispositivo_ui = 0;
static Uint8 *sons_ui[2] = {NULL,NULL};
static Uint32 tamanhos_ui[2] = {0,0};
static Uint32 ultimo_som_navegacao = 0;

static void carregar_sons_ui(void) {
    const char *arquivos[2] = {
        "ui/sounds/ui-menu-seletion.wav",
        "ui/sounds/switch-button-sound.wav"
    };
    SDL_AudioSpec formato = {0};
    formato.freq = 44100;
    formato.format = AUDIO_S16SYS;
    formato.channels = 2;
    formato.samples = 1024;
    dispositivo_ui = SDL_OpenAudioDevice(NULL, 0, &formato, NULL, 0);
    if (!dispositivo_ui) return;
    SDL_PauseAudioDevice(dispositivo_ui, 0);
    for (int i=0;i<2;++i) {
        SDL_AudioSpec origem;
        Uint8 *dados = NULL;
        Uint32 tamanho = 0;
        if (!SDL_LoadWAV(arquivos[i], &origem, &dados, &tamanho)) {
            SDL_Log("Som UI indisponivel: %s", arquivos[i]);
            continue;
        }
        SDL_AudioCVT conversor;
        if (SDL_BuildAudioCVT(&conversor, origem.format, origem.channels,
                             origem.freq, formato.format, formato.channels,
                             formato.freq) < 0) {
            SDL_FreeWAV(dados);
            continue;
        }
        conversor.len = (int)tamanho;
        conversor.buf = (Uint8 *)SDL_malloc(tamanho * conversor.len_mult);
        if (conversor.buf) {
            SDL_memcpy(conversor.buf,dados,tamanho);
            if (SDL_ConvertAudio(&conversor)==0) {
                sons_ui[i]=conversor.buf;
                tamanhos_ui[i]=(Uint32)conversor.len_cvt;
                if(i==UI_SOM_NAVEGACAO) {
                    /* Cliques curtos e sem estalos: a tecla pode repetir
                       continuamente sem cortar o sample anterior. */
                    Uint32 maximo=44100*4*110/1000;
                    if(tamanhos_ui[i]>maximo) tamanhos_ui[i]=maximo;
                    Uint32 quadros=tamanhos_ui[i]/4;
                    Uint32 fade=quadros<441?quadros:441;
                    Sint16 *pcm=(Sint16 *)sons_ui[i];
                    for(Uint32 j=0;j<fade;++j) {
                        float ganho=(float)(fade-j)/(float)fade;
                        Uint32 k=(quadros-fade+j)*2;
                        pcm[k]=(Sint16)(pcm[k]*ganho);
                        pcm[k+1]=(Sint16)(pcm[k+1]*ganho);
                    }
                }
            } else SDL_free(conversor.buf);
        }
        SDL_FreeWAV(dados);
    }
}
void ui_som_tocar(UiSom som) {
    if (!dispositivo_ui || som<UI_SOM_NAVEGACAO || som>UI_SOM_TROCA ||
        !sons_ui[som] || !tamanhos_ui[som]) return;
    if(som==UI_SOM_NAVEGACAO) {
        Uint32 agora=SDL_GetTicks();
        if(ultimo_som_navegacao && agora-ultimo_som_navegacao<88) return;
        /* Nao reiniciar o clique a cada tecla repetida: deixa soar ate
           o final; limita a fila para nao atrasar o som da selecao. */
        if(SDL_GetQueuedAudioSize(dispositivo_ui)>44100*4*55/1000) return;
        ultimo_som_navegacao=agora;
    } else {
        SDL_ClearQueuedAudio(dispositivo_ui);
    }
    SDL_QueueAudio(dispositivo_ui,sons_ui[som],tamanhos_ui[som]);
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
    if(dispositivo_ui) SDL_ClearQueuedAudio(dispositivo_ui);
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
    if(SDL_Init(SDL_INIT_VIDEO)!=0) return false;
    SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);

    /* Suaviza o reescalonamento de PNGs e demais texturas da UI. */
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

    window = SDL_CreateWindow("Fofita", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  1280, 720, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if(!renderer) renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
    if(!renderer) return false;
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)==0) carregar_sons_ui();
    configurar_video_menu();
    return true;
}

static SDL_AudioDeviceID abrir_audio_jogo(void) {
    const int rates[]={FOFITA_AUDIO_TARGET_HZ,44100};
    SDL_AudioSpec spec={0};
    spec.format=AUDIO_S16SYS;
    spec.channels=2;
    spec.samples=1024;
    for(size_t i=0;i<sizeof(rates)/sizeof(rates[0]);++i) {
        spec.freq=rates[i];
        SDL_AudioDeviceID device=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
        if(device) {
            audio_rate=spec.freq;
            return device;
        }
    }
    return 0;
}

bool audio_core_disponivel(void) {
    return audio_core_rate && SDL_GetAudioDeviceStatus(dispositivo_audio)!=SDL_AUDIO_STOPPED;
}

bool configurar_audio_core(int rate) {
    if(rate && (rate<8000 || rate>FOFITA_AUDIO_CORE_MAX_HZ)) return false;
    if(audio_core_rate==rate && audio_core_disponivel()) return true;

    if(audio_stream) SDL_FreeAudioStream(audio_stream);
    audio_stream=NULL;
    audio_core_rate=0;
    if(!rate) {
        if(dispositivo_audio) SDL_ClearQueuedAudio(dispositivo_audio);
        return false;
    }
    if(dispositivo_audio && SDL_GetAudioDeviceStatus(dispositivo_audio)==SDL_AUDIO_STOPPED) {
        SDL_CloseAudioDevice(dispositivo_audio);
        dispositivo_audio=0;
    }
    if(!dispositivo_audio) {
        if(!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO)!=0) return false;
        /* Use taxas comuns de saida mesmo quando o core gera PCM a 32768 Hz. */
        dispositivo_audio=abrir_audio_jogo();
        /* Alguns drivers permitem apenas um dispositivo. Priorize o jogo. */
        if(!dispositivo_audio && dispositivo_ui) {
            SDL_CloseAudioDevice(dispositivo_ui);
            dispositivo_ui=0;
            dispositivo_audio=abrir_audio_jogo();
        }
        if(!dispositivo_audio) return false;
    }
    SDL_ClearQueuedAudio(dispositivo_audio);
    if(rate!=audio_rate) {
        audio_stream=SDL_NewAudioStream(AUDIO_S16SYS,2,rate,AUDIO_S16SYS,2,audio_rate);
        if(!audio_stream) return false;
    }
    audio_core_rate=rate;
    SDL_PauseAudioDevice(dispositivo_audio,audio_paused?1:0);
    return true;
}

void fechar_video_audio(void) {
    if(dispositivo_audio) SDL_CloseAudioDevice(dispositivo_audio);
    dispositivo_audio=0;
    audio_rate=0;
    audio_core_rate=0;
    if(audio_stream) SDL_FreeAudioStream(audio_stream);
    audio_stream=NULL;
    if (dispositivo_ui) {
        SDL_CloseAudioDevice(dispositivo_ui);
        dispositivo_ui=0;
    }
    for(int i=0;i<2;++i) {
        SDL_free(sons_ui[i]);
        sons_ui[i]=NULL;
        tamanhos_ui[i]=0;
    }
    descartar_textura_jogo();
    ui_shapes_close();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    IMG_Quit();
    SDL_Quit();
}

void limpar_audio(void) {
    if (dispositivo_audio) SDL_ClearQueuedAudio(dispositivo_audio);
    if (audio_stream) SDL_AudioStreamClear(audio_stream);
}

void pausar_audio(bool pausado) {
    audio_paused=pausado;
    if (dispositivo_audio)
        SDL_PauseAudioDevice(dispositivo_audio,pausado ? 1 : 0);
}

void retro_audio_sample_cb(int16_t left, int16_t right) {
    int16_t frame[2] = {left, right};
    retro_audio_sample_batch_cb(frame,1);
}

size_t retro_audio_sample_batch_cb(const int16_t *data, size_t frames) {
    if(!data || !frames || frames>192000u) return 0;
    if(!audio_core_rate || audio_paused) return frames;
    /* Limite de 250 ms; descartar excesso em vez de acumular atraso. */
    Uint32 cap=(Uint32)audio_rate;
    Uint32 queued=SDL_GetQueuedAudioSize(dispositivo_audio);
    size_t bytes=frames*2*sizeof(int16_t);
    if(queued>=cap || frames>(size_t)audio_core_rate/4) {
        if(audio_stream) SDL_AudioStreamClear(audio_stream);
        return frames;
    }
    if(!audio_stream) {
        if(bytes>cap-queued) return frames;
        return SDL_QueueAudio(dispositivo_audio,data,(Uint32)bytes)==0?frames:0;
    }
    if(SDL_AudioStreamPut(audio_stream,data,(int)bytes)!=0) {
        SDL_AudioStreamClear(audio_stream);
        return 0;
    }
    int disponivel=SDL_AudioStreamAvailable(audio_stream);
    int espaco=(int)(cap-queued);
    int16_t bloco[1024];
    while(disponivel>0 && espaco>0) {
        int tamanho=disponivel<espaco?disponivel:espaco;
        if(tamanho>(int)sizeof(bloco)) tamanho=(int)sizeof(bloco);
        int lidos=SDL_AudioStreamGet(audio_stream,bloco,tamanho);
        if(lidos<=0 || SDL_QueueAudio(dispositivo_audio,bloco,(Uint32)lidos)!=0) {
            SDL_AudioStreamClear(audio_stream);
            return 0;
        }
        espaco-=lidos;
        disponivel-=lidos;
    }
    if(disponivel!=0) SDL_AudioStreamClear(audio_stream);
    return frames;
}
bool game_video_rect(SDL_Rect *out) {
    if(!out || !renderer || !textura_jogo) return false;
    int w=0,h=0,tw=0,th=0;
    if(SDL_GetRendererOutputSize(renderer,&w,&h)!=0 ||
       SDL_QueryTexture(textura_jogo,NULL,NULL,&tw,&th)!=0 ||
       w<=0 || h<=0 || tw<=0 || th<=0) return false;
    return video_calcular_destino(w,h,tw,th,NULL,proporcao_video,video_proporcao,video_escala,out)!=0;
}
