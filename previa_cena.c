#include "previa_cena.h"
#include "previa_mundo.h"
#include "shader_manager.h"
#include "input.h"
#include "libretro.h"
#include "imagem_segura.h"
#include <string.h>
#define PW 160
#define PH 144
#define NGALINHAS 3
#define MAX_ESCALA 4
static Uint32 pixels[PW*PH];
static SDL_Texture *tex;
static SDL_Surface *pet, *atlas;
static int tentou;
static int teste;
/* Jogador: px = centro, py = base dos pes no mundo; alt = altura do pulo. */
static int px, py, alt, vel, direcao, lado, acumulado, pulo_anterior;
static Uint32 anterior, fase;

static Uint32 rgb(unsigned r,unsigned g,unsigned b) {
    return 0xff000000u|(b<<16)|(g<<8)|r;
}
static void bloco(int a,int b,int w,int h,Uint32 cor) {
    for(int j=b;j<b+h;j++) for(int i=a;i<a+w;i++)
        if(i>=0 && i<PW && j>=0 && j<PH) pixels[j*PW+i]=cor;
}
void previa_cena_fechar(void) {
    if(tex) SDL_DestroyTexture(tex);
    if(pet) SDL_FreeSurface(pet);
    if(atlas) SDL_FreeSurface(atlas);
    tex=NULL; pet=NULL; atlas=NULL; tentou=0;
}
void previa_cena_reset(void) {
    previa_cena_fechar();
    teste=0;
    px=80; py=130; alt=vel=acumulado=pulo_anterior=0; lado=2; direcao=0;
    anterior=SDL_GetTicks(); fase=0;
}
static int limitar(int v,int a,int b) { return v<a?a:v>b?b:v; }

/* Decoracoes em meia escala, ancoradas no centro da base.
 * Cercas e lago mantem a escala original para preservar o mapa. */
static int objeto_divisor(const MundoObj *o) {
    return (o->tipo==5 || o->tipo==6 || o->tipo==7)?1:2;
}
static int objeto_dim(int v,int d) { return (v+d-1)/d; }
static int objeto_x(const MundoObj *o,const MundoTipo *t,int d) {
    return o->x+(t->w-objeto_dim(t->w,d))/2;
}
static int objeto_y(const MundoObj *o,const MundoTipo *t,int d) {
    return o->y+t->h-objeto_dim(t->h,d);
}

/* Colisao: caixa de 8x3 nos pes contra limites do mundo e retangulos solidos. */
static int colide(int x,int y) {
    int a=x-4, b=y-3;
    if(a<0 || a+8>MUNDO_W || b<22 || y>MUNDO_H) return 1;
    for(int i=0;i<MUNDO_NOBJ;++i) {
        const MundoTipo *t=&mundo_tipos[mundo_objetos[i].tipo];
        if(t->cw<=0) continue;
        const MundoObj *o=&mundo_objetos[i];
        int d=objeto_divisor(o);
        int sx=objeto_x(o,t,d)+t->cx/d, sy=objeto_y(o,t,d)+t->cy/d;
        int cw=objeto_dim(t->cx+t->cw,d)-t->cx/d;
        int ch=objeto_dim(t->cy+t->ch,d)-t->cy/d;
        if(a<sx+cw && a+8>sx && b<sy+ch && b+3>sy) return 1;
    }
    return 0;
}
/* Copia um recorte do atlas para a camera. chave: ignora a cor do chao. */
static void recorte(int sx,int sy,int w,int h,int wx,int wy,int camx,int camy,int espelho,int chave,int d) {
    const Uint32 k=rgb(CHAVE_R,CHAVE_G,CHAVE_B);
    for(int j=0;j<objeto_dim(h,d);++j) {
        int dy=wy+j-camy; if(dy<0 || dy>=PH) continue;
        for(int i=0;i<objeto_dim(w,d);++i) {
            int dx=wx+i-camx; if(dx<0 || dx>=PW) continue;
            Uint32 v;
            memcpy(&v,(const Uint8*)atlas->pixels+(sy+j*d)*atlas->pitch+(sx+(espelho?w-1-i*d:i*d))*4,4);
            if((v>>24)<128 || (chave && v==k)) continue;
            pixels[dy*PW+dx]=v|0xff000000u;
        }
    }
}
static void objeto_desenhar(const MundoObj *o,const MundoTipo *t,int camx,int camy) {
    int d=objeto_divisor(o);
    recorte(t->sx,t->sy,t->w,t->h,objeto_x(o,t,d),objeto_y(o,t,d),camx,camy,0,1,d);
}
typedef struct { int y, tipo, a, b, c; } Item; /* tipo: 0 objeto, 1 jogador, 2 galinha */
static int galinha_pos(int i,int *x,int *y,int *dir) {
    static const int faixa_y[NGALINHAS]={206,226,246}, x0[NGALINHAS]={196,212,200};
    static const int alcance[NGALINHAS]={80,64,72}, ritmo[NGALINHAS]={4,3,5};
    unsigned r=(unsigned)alcance[i];
    unsigned t=((unsigned)(fase/ritmo[i])+(unsigned)i*37u)%(2*r);
    *x=x0[i]+(int)(t<r?t:2*r-t); *y=faixa_y[i]; *dir=t<r;
    return 1;
}
static int mundo_desenhar(int andando,int camx,int camy) {
    if(!atlas || SDL_LockSurface(atlas)!=0) return 0;
    bloco(0,0,PW,PH,rgb(CHAVE_R,CHAVE_G,CHAVE_B));
    Item itens[MUNDO_NOBJ+1+NGALINHAS]; int n=0;
    for(int i=0;i<MUNDO_NOBJ;++i) {
        const MundoObj *o=&mundo_objetos[i]; const MundoTipo *t=&mundo_tipos[o->tipo];
        int d=objeto_divisor(o), x=objeto_x(o,t,d), y=objeto_y(o,t,d);
        if(x+objeto_dim(t->w,d)<=camx || x>=camx+PW || y+objeto_dim(t->h,d)<=camy || y>=camy+PH) continue;
        if(t->chao) objeto_desenhar(o,t,camx,camy);
        else itens[n++]=(Item){o->y+t->h-2,0,i,0,0};
    }
    for(int i=0;i<NGALINHAS;++i) {
        int gx,gy,d; galinha_pos(i,&gx,&gy,&d);
        itens[n++]=(Item){gy,2,gx,d,i};
    }
    itens[n++]=(Item){py,1,0,0,0};
    for(int i=1;i<n;++i) { Item v=itens[i]; int j=i-1; while(j>=0 && itens[j].y>v.y) {itens[j+1]=itens[j]; --j;} itens[j+1]=v; }
    const Uint32 sombra=rgb(112,155,100);
    for(int i=0;i<n;++i) {
        Item *e=&itens[i];
        if(e->tipo==0) {
            const MundoObj *o=&mundo_objetos[e->a]; const MundoTipo *t=&mundo_tipos[o->tipo];
            objeto_desenhar(o,t,camx,camy);
        } else if(e->tipo==2) {
            int gx=e->a;
            bloco(gx-5-camx,e->y-1-camy,10,1,sombra);
            recorte((int)(fase/10%4)*16,192,16,16,gx-8,e->y-16,camx,camy,!e->b,0,1);
        } else {
            bloco(px-5-camx,py-1-camy,10,2,sombra);
            int quadro=andando?(int)(fase/7%4):(int)(fase/35%2);
            recorte(quadro*16,144+direcao*16,16,16,px-8,py-16-alt,camx,camy,0,0,1);
        }
    }
    SDL_UnlockSurface(atlas);
    return 1;
}
static void cena_reserva(int camx,int camy) {
    bloco(0,0,PW,PH,rgb(174,204,170));
    bloco(px-5-camx,py-1-camy,10,2,rgb(100,131,92));
    int bx=px-8-camx, by=py-16-alt-camy;
    if(pet && SDL_LockSurface(pet)==0) {
        for(int j=0;j<pet->h;j++) for(int i=0;i<pet->w;i++) {
            Uint32 v; memcpy(&v,(Uint8*)pet->pixels+j*pet->pitch+i*4,4);
            if((v>>24)>=128) bloco(bx+i,by+16-pet->h+j,1,1,v|0xff000000u);
        }
        SDL_UnlockSurface(pet);
    } else {
        bloco(bx,by+5,16,11,rgb(105,76,63));
        bloco(bx+2,by+1,5,6,rgb(105,76,63)); bloco(bx+9,by+1,5,6,rgb(105,76,63));
        bloco(bx+4,by+8,2,2,rgb(47,49,48)); bloco(bx+10,by+8,2,2,rgb(47,49,48));
    }
}
int previa_cena_teste_ativa(void) { return teste; }
void previa_cena_teste_alternar(void) { teste=!teste; }
/* Cena de teste fixa: rampas, cores saturadas, linhas finas, xadrez, areas
 * lisas e contornos sobre fundo claro e escuro, para avaliar o filtro. */
static void cena_teste(void) {
    bloco(0,0,PW,PH,rgb(0,0,0));
    for(int i=0;i<16;++i) { unsigned g=255-(unsigned)i*17; bloco(i*10,0,10,16,rgb(g,g,g)); }
    static const unsigned cores[8][3]={{224,40,40},{40,200,64},{48,72,224},{240,224,48},
                                       {48,216,224},{224,56,208},{240,144,40},{248,176,192}};
    for(int i=0;i<8;++i) bloco(i*20,16,20,16,rgb(cores[i][0],cores[i][1],cores[i][2]));
    bloco(0,32,80,40,rgb(232,240,208));
    bloco(80,32,80,40,rgb(32,40,56));
    for(int i=0;i<6;++i) {
        bloco(4,36+i*6,72,1,rgb(40,48,32));
        bloco(84,36+i*6,72,1,rgb(216,224,200));
    }
    for(int i=0;i<8;++i) {
        bloco(6+i*9,38,1,28,rgb(24,32,24));
        bloco(86+i*9,38,1,28,rgb(232,240,224));
    }
    for(int j=0;j<24;++j) for(int i=0;i<40;++i) {
        bloco(i,72+j,1,1,((i+j)&1)?rgb(255,255,255):rgb(0,0,0));
        bloco(40+i,72+j,1,1,(((i>>1)+(j>>1))&1)?rgb(255,255,255):rgb(0,0,0));
    }
    bloco(80,72,27,24,rgb(240,240,240));
    bloco(107,72,26,24,rgb(128,128,128));
    bloco(133,72,27,24,rgb(24,24,24));
    for(int i=0;i<PW;++i) {
        unsigned g=(unsigned)(i*255/(PW-1));
        bloco(i,96,1,12,rgb(g,g,g));
        bloco(i,108,1,12,rgb(g,255-g,128));
    }
    bloco(0,120,PW,24,rgb(200,232,248));
    bloco(10,126,44,14,rgb(24,24,32));
    bloco(11,127,42,12,rgb(248,248,248));
    bloco(70,126,36,14,rgb(248,248,248));
    bloco(70,126,36,1,rgb(24,24,32)); bloco(70,139,36,1,rgb(24,24,32));
    bloco(70,126,1,14,rgb(24,24,32)); bloco(105,126,1,14,rgb(24,24,32));
    bloco(120,126,28,14,rgb(24,24,32));
    bloco(122,128,24,10,rgb(224,56,48));
}
int previa_cena_desenhar(SDL_Renderer *r,SDL_Rect area,int modo,DmgAjustes ajustes,GbcAjustes gbc,int foco) {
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
    int esq=foco && input_joypad(RETRO_DEVICE_ID_JOYPAD_LEFT);
    int dir=foco && input_joypad(RETRO_DEVICE_ID_JOYPAD_RIGHT);
    int cima=foco && input_joypad(RETRO_DEVICE_ID_JOYPAD_UP);
    int baixo=foco && input_joypad(RETRO_DEVICE_ID_JOYPAD_DOWN);
    int pulo=foco && input_joypad(RETRO_DEVICE_ID_JOYPAD_A);
    int dx=dir-esq, dy=baixo-cima, andando=dx||dy;
    if(dx) lado=dx<0?1:2;
    direcao=dy>0&&!dx?0:andando?lado:direcao;
    if(pulo && !pulo_anterior && alt==0) vel=6;
    pulo_anterior=pulo;
    while(acumulado>=16) {
        acumulado-=16; fase++;
        if(dx && !colide(px+dx,py)) px+=dx;
        if(dy && !colide(px,py+dy)) py+=dy;
        if(vel || alt) { alt+=vel; vel--; if(alt<=0){alt=0;vel=0;} }
    }
    int camx=limitar(px-PW/2,0,MUNDO_W-PW), camy=limitar(py-8-PH/2,0,MUNDO_H-PH);
    if(teste) cena_teste();
    else if(!mundo_desenhar(andando,camx,camy)) cena_reserva(camx,camy);
    int lcd=shader_temporal(modo);
    if(lcd) for(int i=0;i<PW*PH;i++) {
        Uint32 v=pixels[i]; unsigned l=((v&255)*77+((v>>8)&255)*150+((v>>16)&255)*29)>>8;
        l=((l+42)/85)*85; pixels[i]=rgb(l,l,l);
    }
    /* Escala inteira: todos os pixels da cena ficam do mesmo tamanho na tela. */
    int k=area.w/PW; if(area.h/PH<k) k=area.h/PH;
    k=limitar(k,1,MAX_ESCALA);
    int sw=PW*k,sh=PH*k;
    SDL_Rect destino=area;
    if(area.w>=sw && area.h>=sh) destino=(SDL_Rect){area.x+(area.w-sw)/2,area.y+(area.h-sh)/2,sw,sh};
    const void *out=NULL;
    int efeito= lcd || modo==SHADER_GBC_LCD;
    if(efeito) {
        int antigo=video_shader; DmgAjustes antes=shader_dmg_obter(modo);
        GbcAjustes gbc_antes=shader_gbc_obter();
        video_shader=modo;
        if(lcd) shader_dmg_definir(modo,ajustes);
        else shader_gbc_definir(gbc);
        out=shader_slang_processar(pixels,PW,PH,PW*4,SDL_PIXELFORMAT_RGBA32,sw,sh);
        if(lcd) shader_dmg_definir(modo,antes);
        else shader_gbc_definir(gbc_antes);
        video_shader=antigo;
    }
    if(!out) {sw=PW;sh=PH;out=pixels;}
    Uint32 fmt; int tw=0,th=0;
    if(tex && (SDL_QueryTexture(tex,&fmt,NULL,&tw,&th)!=0 || tw!=sw || th!=sh)) {SDL_DestroyTexture(tex);tex=NULL;}
    if(!tex) {tex=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,sw,sh); if(tex) SDL_SetTextureScaleMode(tex,SDL_ScaleModeNearest);}
    if(!tex || SDL_UpdateTexture(tex,NULL,out,sw*4)!=0) return 0;
    SDL_RenderCopy(r,tex,NULL,&destino);
    return !efeito || out!=pixels;
}
