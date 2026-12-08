#ifndef VIDEO_CONFIG_H
#define VIDEO_CONFIG_H
#include <stdio.h>
typedef enum { VIDEO_FILTRO_NITIDO = 0, VIDEO_FILTRO_SUAVE = 1,
               VIDEO_FILTRO_SHARP = 2, VIDEO_FILTRO_TOTAL } VideoFiltro;
typedef enum { VIDEO_PROP_ORIGINAL = 0, VIDEO_PROP_QUADRADOS = 1,
               VIDEO_PROP_ADAPTATIVO = 3, VIDEO_PROP_CONVENCIONAL = 4 } VideoProporcao;
/* Ajustes independentes por variante DMG (Original, Verde, Pocket).
   Valores inteiros 0..100; os defaults reproduzem o preset existente. */
enum { DMG_VARIANTES = 4 };
typedef struct { int ghost, grade, sombra; } DmgAjustes;
/* LCD do GBC: tres variantes (Fiel, Nitido, Luz forte), sem ghosting.
   luz = luz ambiente, cor = correcao de cor (0 cru .. 100 LCD), grade = mascara
   RGB e linhas, transl = translucidez. Inteiros 0..100. */
enum { GBC_VARIANTES = 3 };
typedef struct { int luz, cor, grade, transl; } GbcAjustes;
void video_gbc_padroes(GbcAjustes ajustes[GBC_VARIANTES]);
GbcAjustes video_gbc_padrao(int variante);
static inline int video_gbc_validos(GbcAjustes a) {
    return a.luz>=0 && a.luz<=100 && a.cor>=0 && a.cor<=100 &&
           a.grade>=0 && a.grade<=100 && a.transl>=0 && a.transl<=100;
}
void video_dmg_padroes(DmgAjustes ajustes[DMG_VARIANTES]);
static inline int video_dmg_validos(DmgAjustes a) {
    return a.ghost>=0 && a.ghost<=100 && a.grade>=0 && a.grade<=100 &&
           a.sombra>=0 && a.sombra<=100;
}
/* Preferencias de video do jogo persistidas em fofita_menu.cfg. */
typedef struct {
    int escala;    /* 0 automatico, 1 inteira, 2 ajuste livre */
    int filtro;    /* 0 nitida, 1 suave, 2 sharp bilinear */
    int proporcao; /* 0 original, 1 quadrados, 3 adaptativo, 4 convencional; 2 legado */
    int shader;    /* ShaderModo (shader_manager.h) */
    DmgAjustes dmg[DMG_VARIANTES];
    int gbc_variante;              /* 0..GBC_VARIANTES-1 */
    GbcAjustes gbc[GBC_VARIANTES];
} VideoPrefs;

/* Aplica uma linha "chave=valor". Retorna 1 se a chave e de video. */
int video_config_ler_linha(VideoPrefs *prefs, const char *linha);
int video_config_gravar(FILE *arquivo, const VideoPrefs *prefs);
void video_config_padroes(VideoPrefs *prefs);
#endif
