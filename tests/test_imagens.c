#define SDL_MAIN_HANDLED
#include "../imagem_limites.h"
#include "test_util.h"
static int validar(const Uint8 *p,int n,int animado) {
    SDL_RWops *r=SDL_RWFromConstMem(p,n);
    if(!r) return 0;
    int ok=imagem_prevalidar(r,animado);
    SDL_RWclose(r);
    return ok;
}
int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    Uint8 png[]={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,16,0,0,0,16};
    VERIFICAR(validar(png,sizeof png,0),"cabecalho PNG valido");
    png[16]=1;
    VERIFICAR(!validar(png,sizeof png,0),"PNG gigante");
    VERIFICAR(!validar(png,12,0),"PNG truncado");
    Uint8 gif[]={71,73,70,56,57,97,1,0,1,0,0,0,0,0x2c,0,0,0,0,1,0,1,0,0,2,1,0,0,0x3b};
    VERIFICAR(validar(gif,sizeof gif,1),"estrutura GIF minima");
    VERIFICAR(!validar(gif,sizeof gif-1,1),"GIF sem trailer");
    gif[6]=255;gif[7]=255;
    VERIFICAR(!validar(gif,sizeof gif,1),"GIF gigante");
    Uint8 jpg[]={255,216,255,192,0,11,8,0,16,0,16,1,1,17,0,255,217};
    VERIFICAR(validar(jpg,sizeof jpg,0),"cabecalho JPEG");
    jpg[7]=255;
    VERIFICAR(!validar(jpg,sizeof jpg,0),"JPEG gigante");
    return testes_resumo("test_imagens");
}
