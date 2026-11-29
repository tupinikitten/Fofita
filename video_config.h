#ifndef VIDEO_CONFIG_H
#define VIDEO_CONFIG_H
#include <stdio.h>
#include "shader_manager.h"
typedef enum { VIDEO_FILTRO_NITIDO = 0, VIDEO_FILTRO_SUAVE = 1,
               VIDEO_FILTRO_SHARP = 2, VIDEO_FILTRO_TOTAL } VideoFiltro;
typedef enum { VIDEO_PROP_ORIGINAL = 0, VIDEO_PROP_QUADRADOS = 1,
               VIDEO_PROP_ADAPTATIVO = 3, VIDEO_PROP_CONVENCIONAL = 4 } VideoProporcao;
/* Preferencias de video do jogo persistidas em fofita_menu.cfg. */
typedef struct {
    int escala;    /* 0 automatico, 1 inteira, 2 ajuste livre */
    int filtro;    /* 0 nitida, 1 suave, 2 sharp bilinear */
    int proporcao; /* 0 original, 1 quadrados, 3 adaptativo, 4 convencional; 2 legado */
    int shader;    /* ShaderModo (shader_manager.h) */
    DmgAjustes dmg[DMG_VARIANTES];
} VideoPrefs;

/* Aplica uma linha "chave=valor". Retorna 1 se a chave e de video. */
int video_config_ler_linha(VideoPrefs *prefs, const char *linha);
int video_config_gravar(FILE *arquivo, const VideoPrefs *prefs);
void video_config_padroes(VideoPrefs *prefs);
#endif
