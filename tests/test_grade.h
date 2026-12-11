#ifndef TEST_GRADE_H
#define TEST_GRADE_H
#include <math.h>
/* Referencia CPU independente: soma a intersecao geometrica de cada faixa
   escura com o pixel de destino. Funciona tambem na reducao de escala. */
static inline double cobertura_grade(int pixel, int fonte, int destino) {
    double a = (double)pixel * fonte / destino;
    double b = (double)(pixel + 1) * fonte / destino;
    double soma = 0.0;
    for (int i = (int)floor(a); i < (int)ceil(b); ++i) {
        double inicio = fmax(a, i + 0.7);
        double fim = fmin(b, i + 1.0);
        if (fim > inicio) soma += fim - inicio;
    }
    return soma / (b - a);
}
#endif
