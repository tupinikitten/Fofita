#ifndef VIDEO_AUDIO_H
#define VIDEO_AUDIO_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

extern SDL_Window *window;
extern SDL_Renderer *renderer;
#include "game_video.h"

/* Dashboard: layout em coordenadas 1280x720, projetado uniformemente pelo SDL
   nas resolucoes de saida 720p/1080p. A referencia visual 1920x1080
   continua possivel sem aplicar escala extra ao renderer. */
#define FOFITA_CANVAS_W 1920
#define FOFITA_CANVAS_H 1080
#define FOFITA_UI_W 1280
#define FOFITA_UI_H 720

void configurar_video_menu(void);
void configurar_video_jogo(void);
void atualizar_video_redimensionado(void);
void obter_tamanho_ui(int *w, int *h);
bool game_video_rect(SDL_Rect *out);

bool init_video_audio(void);
#define FOFITA_AUDIO_TARGET_HZ 48000
/* Algumas DLLs antigas de GB entregam PCM a metade do clock do console. */
#define FOFITA_AUDIO_CORE_MAX_HZ 2200000
/* Rate zero desativa o audio da sessao quando o core fornece uma taxa invalida. */
bool configurar_audio_core(int rate);
bool audio_core_disponivel(void);
void fechar_video_audio(void);
/* Chamadas ao voltar ao menu: o proximo jogo pode ter outro tamanho/formato de video. */
void descartar_textura_jogo(void);
void limpar_audio(void);
/* Pausa/despausa o dispositivo, alem de limpar amostras pendentes. */
void pausar_audio(bool pausado);
/* Retorna copia ARGB8888 do ultimo quadro Libretro, sem o overlay. */
SDL_Surface *copiar_frame_jogo_atual(void);

void retro_video_refresh_cb(const void *data, unsigned width, unsigned height, size_t pitch);
typedef enum { UI_SOM_NAVEGACAO, UI_SOM_TROCA } UiSom;
void ui_som_tocar(UiSom som);
void retro_audio_sample_cb(int16_t left, int16_t right);
size_t retro_audio_sample_batch_cb(const int16_t *data, size_t frames);

#endif