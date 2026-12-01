#include "previa_cena.h"
#include "shader_manager.h"
#include "input.h"
#include "libretro.h"
#include "imagem_segura.h"
#include <string.h>
#define PW 160
#define PH 144
static Uint32 pixels[PW*PH];
static SDL_Texture *tex;
static SDL_Surface *pet, *atlas;
static int direcao;
static int tentou, x=76, y=0, vel=0, acumulado;
static Uint32 anterior, fase;
static int pulo_anterior;
static void bloco(int a,int b,int w,int h,Uint32 cor) {
    for(int j=b;j<b+h;j++) for(int i=a;i<a+w;i++)
        if(i>=0 && i<PW && j>=0 && j<PH) pixels[j*PW+i]=cor;
}
static Uint32 rgb(unsigned r,unsigned g,unsigned b) {
    return 0xff000000u|(b<<16)|(g<<8)|r;
}
void previa_cena_fechar(void) {
    if(tex) SDL_DestroyTexture(tex);
    if(pet) SDL_FreeSurface(pet);
    if(atlas) SDL_FreeSurface(atlas);
    tex=NULL; pet=NULL; atlas=NULL; tentou=0;
}
void previa_cena_reset(void) {
    previa_cena_fechar(); x=76; y=vel=acumulado=0; anterior=SDL_GetTicks(); fase=0; pulo_anterior=0; direcao=0;
}
/* Atlas fixo: fundo 160x144 e quadros 16x16. */
static void sprite(int sx,int sy,int dx,int dy) {
    for(int j=0;j<16;++j) for(int i=0;i<16;++i) {
        Uint32 v;
        memcpy(&v,(const Uint8*)atlas->pixels+(sy+j)*atlas->pitch+(sx+i)*4,4);
        if((v>>24)>=128) bloco(dx+i,dy+j,1,1,v|0xff000000u);
    }
}
static int sprout_desenhar(int andando) {
    if(!atlas || SDL_LockSurface(atlas)!=0) return 0;
    for(int j=0;j<PH;++j)
        memcpy(pixels+j*PW,(const Uint8*)atlas->pixels+j*atlas->pitch,PW*4);
    for(int i=0;i<3;++i) bloco(13+(int)((fase/5+i*17)%30),36+i*7,5,1,rgb(224,239,204));
    unsigned t=(fase/4)%56;
    int galinha=80+(int)(t<28?t:56-t);
    sprite((int)(fase/10%4)*16,192,galinha,63);
    bloco(x+3,101,10,2,rgb(112,155,100));
    int linha=andando||y?direcao:0;
    int quadro=andando?(int)(fase/7%4):(int)(fase/35%2);
    sprite(quadro*16,144+linha*16,x,101-y-16);
    SDL_UnlockSurface(atlas);
    return 1;
}
int previa_cena_desenhar(SDL_Renderer *r,SDL_Rect area,int modo,DmgAjustes ajustes,int foco) {
    if(!r || area.w<1 || area.h<1) return 0;
    if(!tentou) {
        tentou=1;
        SDL_Surface *a=imagem_carregar("ui/preview/scene.png");
        if(a) {
            if(a->w==PW && a->h==208) atlas=SDL_ConvertSurfaceFormat(a,SDL_PIXELFORMAT_RGBA32,0);
            SDL_FreeSurface(a);
        }
        SDL_Surface *s=imagem_carregar("preview-local/pet.png");
        if(s) {
            if(s->w<=32 && s->h<=32) pet=SDL_ConvertSurfaceFormat(s,SDL_PIXELFORMAT_RGBA32,0);
            SDL_FreeSurface(s);
        }
    }
    Uint32 agora=SDL_GetTicks(), dt=agora-anterior; anterior=agora;
    acumulado+=(int)(dt>80?80:dt);
    int esquerda=foco && input_joypad(RETRO_DEVICE_ID_JOYPAD_LEFT);
    int direita=foco && input_joypad(RETRO_DEVICE_ID_JOYPAD_RIGHT);
    int pulo=foco && input_joypad(RETRO_DEVICE_ID_JOYPAD_A);
    if(esquerda!=direita) direcao=esquerda?1:2;
    if(pulo && !pulo_anterior && y==0) vel=8;
    pulo_anterior=pulo;
    while(acumulado>=16) {
        acumulado-=16; fase++;
        if(esquerda && x>8) x--;
        if(direita && x<132) x++;
        if(vel || y) { y+=vel; vel--; if(y<=0){y=0;vel=0;} }
    }
    if(!sprout_desenhar(esquerda!=direita)) {
    bloco(0,0,PW,PH,rgb(174,204,170));
    bloco(0,0,PW,22,rgb(225,218,190));
    for(int i=0;i<PW;i+=16) {
        bloco(i,22,15,7,rgb(131,101,84));
        bloco(i,104,15,40,rgb(188,155,113));
        bloco(i,105,1,39,rgb(137,105,83));
    }
    bloco(8,36,54,37,rgb(83,142,170));
    bloco(10,38,50,33,rgb(113,169,192));
    for(int i=0;i<3;i++) bloco(14+(int)((fase/3+i*15)%40),44+i*9,7,1,rgb(224,239,224));
    bloco(104,35,38,24,rgb(103,74,61));
    bloco(107,38,32,18,rgb(192,143,101));
    bloco(110,43,26,2,rgb(238,201,140));
    bloco(110,50,26,2,rgb(238,201,140));
    bloco(14,83,12,17,rgb(76,115,78));
    bloco(10,77,20,13,rgb(100,151,94));
    bloco(x+2,101,16,2,rgb(100,131,92));
    int py=101-y;
    if(pet && SDL_LockSurface(pet)==0) {
        for(int j=0;j<pet->h;j++) for(int i=0;i<pet->w;i++){
            Uint32 v; memcpy(&v,(Uint8*)pet->pixels+j*pet->pitch+i*4,4);
            if((v>>24)>=128) bloco(x+i,py-pet->h+j,1,1,v|0xff000000u);
        }
        SDL_UnlockSurface(pet);
    } else {
        bloco(x,py-11,18,10,rgb(105,76,63));
        bloco(x+2,py-15,5,6,rgb(105,76,63));
        bloco(x+11,py-15,5,6,rgb(105,76,63));
        bloco(x+2,py-10,14,7,rgb(236,195,137));
        bloco(x+5,py-9,2,2,rgb(47,49,48));
        bloco(x+12,py-9,2,2,rgb(47,49,48));
        bloco(x+7,py-5,4,2,rgb(145,92,84));
    }
    }
    int lcd=shader_temporal(modo);
    if(lcd) for(int i=0;i<PW*PH;i++) {
        Uint32 v=pixels[i]; unsigned l=((v&255)*77+((v>>8)&255)*150+((v>>16)&255)*29)>>8;
        l=((l+42)/85)*85; pixels[i]=rgb(l,l,l);
    }
    int sw=PW*2,sh=PH*2;
    const void *out=NULL;
    if(lcd) {
        int antigo=video_shader; DmgAjustes antes=shader_dmg_obter(modo);
        video_shader=modo; shader_dmg_definir(modo,ajustes);
        out=shader_slang_processar(pixels,PW,PH,PW*4,SDL_PIXELFORMAT_RGBA32,sw,sh);
        shader_dmg_definir(modo,antes); video_shader=antigo;
    }
    if(!out) {sw=PW;sh=PH;out=pixels;}
    Uint32 fmt; int tw=0,th=0;
    if(tex && (SDL_QueryTexture(tex,&fmt,NULL,&tw,&th)!=0 || tw!=sw || th!=sh)) {SDL_DestroyTexture(tex);tex=NULL;}
    if(!tex) {tex=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,sw,sh); if(tex) SDL_SetTextureScaleMode(tex,SDL_ScaleModeNearest);}
    if(!tex || SDL_UpdateTexture(tex,NULL,out,sw*4)!=0) return 0;
    SDL_RenderCopy(r,tex,NULL,&area);
    return !lcd || out!=pixels;
}
