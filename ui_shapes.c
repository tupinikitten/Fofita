#include "ui_shapes.h"
#include "ui_text.h"
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define SHAPE_CACHE_LIMIT 64
#define SHAPE_MAX_SIDE 2048
typedef struct {
    int w,h,radius,border;
    SDL_Color color;
    SDL_Renderer *renderer;
    SDL_Texture *tex;
} ShapeEntry;
static ShapeEntry cache[SHAPE_CACHE_LIMIT];
static int cache_count=0, cache_next=0;

static float clamp01(float v) { return v<0.0f?0.0f:(v>1.0f?1.0f:v); }
static float coverage(float px,float py,int w,int h,int radius) {
    float mx=w*0.5f, my=h*0.5f;
    float dx=fabsf(px-mx)-(mx-radius);
    float dy=fabsf(py-my)-(my-radius);
    float ox=dx>0.0f?dx:0.0f, oy=dy>0.0f?dy:0.0f;
    float dist=sqrtf(ox*ox+oy*oy)+fminf(fmaxf(dx,dy),0.0f)-radius;
    return clamp01(0.5f-dist);
}
#define ICON_CACHE_LIMIT 16
typedef struct { char name[32]; SDL_Renderer *renderer; SDL_Texture *tex; int tried; } IconEntry;
static IconEntry icons[ICON_CACHE_LIMIT];
static int icon_count=0;
static SDL_Texture *icon_texture(SDL_Renderer *r,const char *name) {
    for(int i=0;i<icon_count;++i)
        if(icons[i].renderer==r && strcmp(icons[i].name,name)==0) return icons[i].tex;
    if(icon_count>=ICON_CACHE_LIMIT || strlen(name)>=sizeof(icons[0].name)) return NULL;
    for(const char *p=name;*p;++p)
        if(!((*p>='a' && *p<='z') || (*p>='0' && *p<='9') || *p=='-')) return NULL;
    char path[96];
    snprintf(path,sizeof(path),"ui/icons/quick/%s.png",name);
    SDL_Texture *tex=IMG_LoadTexture(r,path);
    if(tex) {
        SDL_SetTextureBlendMode(tex,SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(tex,SDL_ScaleModeLinear);
    }
    IconEntry *e=&icons[icon_count++];
    snprintf(e->name,sizeof(e->name),"%s",name);
    e->renderer=r; e->tex=tex; e->tried=1;
    return tex;
}
/* Coracao preenchido: curva implicita (x^2+y^2-1)^3 - x^2*y^3 <= 0, com
   4x4 amostras por pixel. Textura branca de 128 px, tingida na hora. */
#define HEART_LADO 128
static SDL_Texture *heart_tex[4];
static SDL_Renderer *heart_renderer[4];
static SDL_Texture *heart_texture(SDL_Renderer *r) {
    int livre=-1;
    for(int i=0;i<4;++i) {
        if(heart_renderer[i]==r && heart_tex[i]) return heart_tex[i];
        if(livre<0 && !heart_tex[i]) livre=i;
    }
    if(livre<0) return NULL;
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,HEART_LADO,HEART_LADO,32,SDL_PIXELFORMAT_RGBA32);
    if(!s) return NULL;
    if(SDL_LockSurface(s)!=0) {SDL_FreeSurface(s);return NULL;}
    for(int y=0;y<HEART_LADO;++y) {
        Uint8 *linha=(Uint8*)s->pixels+(size_t)y*s->pitch;
        for(int x=0;x<HEART_LADO;++x) {
            int dentro=0;
            for(int sy=0;sy<4;++sy)
                for(int sx=0;sx<4;++sx) {
                    float fx=((x+(sx+0.5f)/4.0f)/HEART_LADO*2.0f-1.0f)*1.28f;
                    float fy=(1.0f-(y+(sy+0.5f)/4.0f)/HEART_LADO*2.0f)*1.28f+0.10f;
                    float a=fx*fx+fy*fy-1.0f;
                    if(a*a*a-fx*fx*fy*fy*fy<=0.0f) ++dentro;
                }
            Uint8 *p=linha+x*4;
            p[0]=p[1]=p[2]=255;
            p[3]=(Uint8)(dentro*255/16);
        }
    }
    SDL_UnlockSurface(s);
    SDL_Texture *tex=SDL_CreateTextureFromSurface(r,s);
    SDL_FreeSurface(s);
    if(!tex) return NULL;
    SDL_SetTextureBlendMode(tex,SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(tex,SDL_ScaleModeLinear);
    heart_tex[livre]=tex; heart_renderer[livre]=r;
    return tex;
}
void ui_shapes_heart(SDL_Renderer *r,SDL_Rect area,SDL_Color c) {
    if(!r || area.w<=0 || area.h<=0) return;
    SDL_Texture *tex=heart_texture(r);
    if(!tex) return;
    SDL_SetTextureColorMod(tex,c.r,c.g,c.b);
    SDL_SetTextureAlphaMod(tex,c.a);
    SDL_RenderCopy(r,tex,NULL,&area);
}
int ui_shapes_icon(SDL_Renderer *r,const char *name,SDL_Rect area,SDL_Color c) {
    if(!r || !name || area.w<=0 || area.h<=0) return 0;
    SDL_Texture *tex=icon_texture(r,name);
    if(!tex) return 0;
    SDL_SetTextureColorMod(tex,c.r,c.g,c.b);
    SDL_SetTextureAlphaMod(tex,c.a);
    SDL_RenderCopy(r,tex,NULL,&area);
    return 1;
}
int ui_shapes_keycap_icon(SDL_Renderer *r,const char *name,int x,int y,SDL_Color fill,SDL_Color ink) {
    int w=38, h=ui_texto_altura(1)+8;
    ui_shapes_rounded(r,(SDL_Rect){x,y,w,h},8,fill,0);
    if(!ui_shapes_icon(r,name,(SDL_Rect){x+9,y+(h-20)/2,20,20},ink)) return 0;
    return w;
}
void ui_shapes_close(void) {
    for(int i=0;i<icon_count;++i) {
        if(icons[i].tex) SDL_DestroyTexture(icons[i].tex);
        icons[i].tex=NULL;
    }
    icon_count=0;
    for(int i=0;i<cache_count;++i) {
        if(cache[i].tex) SDL_DestroyTexture(cache[i].tex);
        cache[i].tex=NULL;
    }
    cache_count=cache_next=0;
    for(int i=0;i<4;++i) {
        if(heart_tex[i]) SDL_DestroyTexture(heart_tex[i]);
        heart_tex[i]=NULL; heart_renderer[i]=NULL;
    }
}
static SDL_Texture *make_texture(SDL_Renderer *r,int w,int h,int radius,SDL_Color c,int border) {
    for(int i=0;i<cache_count;++i) {
        const ShapeEntry *e=&cache[i];
        if(e->renderer==r && e->w==w && e->h==h && e->radius==radius &&
           e->border==border && memcmp(&e->color,&c,sizeof(c))==0) return e->tex;
    }
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
    if(!s) return NULL;
    if(SDL_LockSurface(s)!=0) {SDL_FreeSurface(s);return NULL;}
    int iw=w-2*border, ih=h-2*border, ir=radius>border?radius-border:0;
    for(int y=0;y<h;++y) {
        Uint32 *row=(Uint32*)((Uint8*)s->pixels+y*s->pitch);
        for(int x=0;x<w;++x) {
            float cov=coverage(x+0.5f,y+0.5f,w,h,radius);
            if(border>0 && iw>0 && ih>0)
                cov=clamp01(cov-coverage(x+0.5f-border,y+0.5f-border,iw,ih,ir));
            row[x]=SDL_MapRGBA(s->format,c.r,c.g,c.b,(Uint8)(c.a*cov+0.5f));
        }
    }
    SDL_UnlockSurface(s);
    SDL_Texture *tex=SDL_CreateTextureFromSurface(r,s);
    SDL_FreeSurface(s);
    if(!tex) return NULL;
    SDL_SetTextureBlendMode(tex,SDL_BLENDMODE_BLEND);
    int idx;
    if(cache_count<SHAPE_CACHE_LIMIT) idx=cache_count++;
    else {
        idx=cache_next++%SHAPE_CACHE_LIMIT;
        SDL_DestroyTexture(cache[idx].tex);
    }
    cache[idx]=(ShapeEntry){w,h,radius,border,c,r,tex};
    return tex;
}
void ui_shapes_rounded(SDL_Renderer *r,SDL_Rect a,int radius,SDL_Color c,int border) {
    if(!r || a.w<=0 || a.h<=0 || a.w>SHAPE_MAX_SIDE || a.h>SHAPE_MAX_SIDE) return;
    if(radius>a.w/2) radius=a.w/2;
    if(radius>a.h/2) radius=a.h/2;
    if(radius<0) radius=0;
    if(border<0) border=0;
    SDL_Texture *tex=make_texture(r,a.w,a.h,radius,c,border);
    if(tex) SDL_RenderCopy(r,tex,NULL,&a);
}
int ui_shapes_keycap(SDL_Renderer *r,const char *label,int x,int y,SDL_Color fill,SDL_Color ink) {
    if(!label) return 0;
    int w=ui_texto_largura(label,1)+18, h=ui_texto_altura(1)+8;
    ui_shapes_rounded(r,(SDL_Rect){x,y,w,h},8,fill,0);
    ui_texto_desenhar_centro(label,x+w/2,y+4,1,ink,(SDL_Color){0,0,0,0});
    return w;
}
void ui_shapes_triangle(SDL_Renderer *r,int x1,int y1,int x2,int y2,int x3,int y3,SDL_Color c) {
    if(!r) return;
    int top=y1<y2?(y1<y3?y1:y3):(y2<y3?y2:y3);
    int bottom=y1>y2?(y1>y3?y1:y3):(y2>y3?y2:y3);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);
    for(int y=top;y<=bottom;++y) {
        float lo=1e9f, hi=-1e9f;
        int px[3]={x1,x2,x3}, py[3]={y1,y2,y3};
        for(int i=0;i<3;++i) {
            int j=(i+1)%3;
            if((py[i]<=y && py[j]>=y) || (py[j]<=y && py[i]>=y)) {
                float xe;
                if(py[i]==py[j]) {
                    if(px[i]<lo) lo=(float)px[i];
                    if(px[j]<lo) lo=(float)px[j];
                    if(px[i]>hi) hi=(float)px[i];
                    if(px[j]>hi) hi=(float)px[j];
                    continue;
                }
                xe=px[i]+(float)(y-py[i])*(px[j]-px[i])/(float)(py[j]-py[i]);
                if(xe<lo) lo=xe;
                if(xe>hi) hi=xe;
            }
        }
        if(hi>=lo) SDL_RenderDrawLine(r,(int)floorf(lo),y,(int)ceilf(hi),y);
    }
}
