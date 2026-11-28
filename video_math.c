#include "video_math.h"
#include <string.h>
#include <math.h>

float video_proporcao_console(const char *id) {
    if (!id) return 0.0f;
    if (!strcmp(id,"gb") || !strcmp(id,"gbc")) return 10.0f/9;
    if (!strcmp(id,"gba")) return 3.0f/2;
    if (!strcmp(id,"psp")) return 30.0f/17;
    if (!strcmp(id,"gamegear")) return 10.0f/9;
    if (!strcmp(id,"nes") || !strcmp(id,"snes") || !strcmp(id,"n64") ||
        !strcmp(id,"ps1") || !strcmp(id,"sms") || !strcmp(id,"genesis") ||
        !strcmp(id,"atari2600") || !strcmp(id,"dreamcast")) return 4.0f/3;
    return 0.0f; /* DS/arcade: respeitar layout do core */
}

/*
 * Mantem a proporcao do jogo. Em telas mais largas/altas que ele, centraliza
 * a imagem e deixa barras pretas (letterbox/pillarbox).
 */
int video_calcular_destino(int janela_w, int janela_h, int jogo_w, int jogo_h,
                           const char *console_id, float proporcao_core,
                           int modo_proporcao, int escala, SDL_Rect *destino) {
    if (!destino || janela_w <= 0 || janela_h <= 0 || jogo_w <= 0 || jogo_h <= 0)
        return 0;

    float nativa = (float)jogo_w / jogo_h;
    float proporcao = video_proporcao_console(console_id);
    if (proporcao <= 0.0f) proporcao = isfinite(proporcao_core) && proporcao_core > 0.0f && proporcao_core <= 1000.0f && proporcao_core >= 0.001f ? proporcao_core : nativa;
    if (modo_proporcao == 1) proporcao = nativa;
    int destino_w = janela_w;
    int destino_h = (double)destino_w / proporcao > janela_h ? janela_h : (int)((double)destino_w / proporcao + 0.5);
    if ((double)destino_w / proporcao > janela_h) destino_w = (int)((double)janela_h * proporcao + 0.5);

    if (destino_h > janela_h) {
        destino_h = janela_h;
        destino_w = (int)(destino_h * proporcao + 0.5f);
    }
    /* Escala inteira vertical, mantendo a proporcao de exibicao.
       Pixels quadrados so sao garantidos quando a proporcao e nativa. */
    int fator = destino_h / jogo_h;
    if (fator >= 1 && (escala == 1 ||
        (escala == 0 && fator * jogo_h >= destino_h * 0.90f))) {
        destino_h = fator * jogo_h;
        destino_w = (int)(destino_h * proporcao + 0.5f);
    }
    if (destino_w < 1) destino_w = 1;
    if (destino_h < 1) destino_h = 1;
    destino->x = (janela_w - destino_w) / 2;
    destino->y = (janela_h - destino_h) / 2;
    destino->w = destino_w;
    destino->h = destino_h;
    return 1;
}

int video_destino_adaptativo(int janela_w, const SDL_Rect *original, SDL_Rect *destino) {
    if (!original || !destino || janela_w <= 0 || original->w <= 0 ||
        original->h <= 0 || original->w >= janela_w) return 0;
    double alvo = (double)original->h * 16.0 / 9.0;
    int w = alvo >= janela_w ? janela_w : (int)(alvo + 0.5);
    if (w <= original->w) return 0;
    *destino = *original;
    destino->w = w;
    destino->x = (janela_w - w) / 2;
    return 1;
}

float video_adaptativo_x(float u, float razao) {
    if (!isfinite(u) || !isfinite(razao)) return 0.0f;
    if (u <= 0.0f) return 0.0f;
    if (u >= 1.0f) return 1.0f;
    if (razao <= 0.0f || razao >= 1.0f) return u;
    float t = 2.0f*u - 1.0f;
    /* Mistura moderada: mais area central preservada, sem concentrar toda
       a expansao nas bordas como uma curva de quinta ordem pura. */
    float curva = t*t*t*(0.75f + 0.25f*t*t);
    return 0.5f + 0.5f*(razao*t + (1.0f-razao)*curva);
}

int video_frame_para_rgba(const void *origem, int w, int h, int pitch,
                          Uint32 formato, unsigned char *destino) {
    if (!origem || !destino || w <= 0 || h <= 0 || w > 4096 || h > 4096) return -1;
    if (pitch < w * (int)SDL_BYTESPERPIXEL(formato)) return -1;
    return SDL_ConvertPixels(w, h, formato, origem, pitch,
                             SDL_PIXELFORMAT_RGBA32, destino, w * 4);
}
