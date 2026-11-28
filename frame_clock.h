#ifndef FRAME_CLOCK_H
#define FRAME_CLOCK_H
#include <math.h>
/* Relogio em segundos monotonicamente crescentes. Limite de recuperacao:
   no maximo tres frames por iteracao; descarta atraso excessivo, nao frames
   de emulacao que ja foram executados. */
static inline double frame_fps_valido(double fps) {
    return isfinite(fps) && fps >= 10.0 && fps <= 240.0 ? fps : 60.0;
}
static inline int frame_clock_devidos(double agora, double *proximo, double fps) {
    double periodo = 1.0 / frame_fps_valido(fps);
    if (agora < *proximo) return 0;
    double atraso = agora - *proximo;
    int n = atraso >= 2.0*periodo ? 3 : 1+(int)(atraso/periodo);
    *proximo += n*periodo;
    if (agora-*proximo >= periodo) *proximo = agora+periodo;
    return n;
}
#endif
