#include "margem_arte.h"
#include <stddef.h>

#define ALFA_OPACO 230
#define FRACAO_MINIMA_NUM 7
#define FRACAO_MINIMA_DEN 10

static int linha_util(const unsigned char *rgba, int w, int pitch, int y) {
    const unsigned char *p = rgba + (size_t)y * (size_t)pitch;
    long opacos = 0;
    for (int x = 0; x < w; ++x)
        if (p[x * 4 + 3] >= ALFA_OPACO) ++opacos;
    return opacos * FRACAO_MINIMA_DEN >= (long)w * FRACAO_MINIMA_NUM;
}

static int coluna_util(const unsigned char *rgba, int h, int pitch, int x) {
    long opacos = 0;
    for (int y = 0; y < h; ++y)
        if (rgba[(size_t)y * (size_t)pitch + (size_t)x * 4 + 3] >= ALFA_OPACO) ++opacos;
    return opacos * FRACAO_MINIMA_DEN >= (long)h * FRACAO_MINIMA_NUM;
}

int margem_arte_caixa(const unsigned char *rgba, int w, int h, int pitch,
                      int *x, int *y, int *cw, int *ch) {
    if (!rgba || w < 1 || h < 1 || pitch < w * 4 || !x || !y || !cw || !ch)
        return 0;
    int maxh = h / 4, maxw = w / 4;
    int topo = 0, base = 0, esq = 0, dir = 0;
    while (topo < maxh && !linha_util(rgba, w, pitch, topo)) ++topo;
    while (base < maxh && !linha_util(rgba, w, pitch, h - 1 - base)) ++base;
    while (esq < maxw && !coluna_util(rgba, h, pitch, esq)) ++esq;
    while (dir < maxw && !coluna_util(rgba, h, pitch, w - 1 - dir)) ++dir;
    *x = esq; *y = topo; *cw = w - esq - dir; *ch = h - topo - base;
    return 1;
}
