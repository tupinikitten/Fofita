#ifndef MARGEM_ARTE_H
#define MARGEM_ARTE_H

/* Margens vazias de uma arte RGBA (alfa no 4o byte de cada pixel): linhas e
   colunas nas bordas em que menos de 70% dos pixels sao quase opacos
   (alfa >= 230), incluindo bordas transparentes ou com suavizacao. Cantos
   arredondados nao contam, pois deixam a linha ainda majoritariamente opaca.
   Devolve 1 e a caixa util em (x,y,w,h); 0 se os argumentos forem invalidos.
   Nunca remove mais de 25% de cada lado; arte totalmente vazia fica inteira. */
int margem_arte_caixa(const unsigned char *rgba, int w, int h, int pitch,
                      int *x, int *y, int *cw, int *ch);

#endif
