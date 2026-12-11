#ifndef IMAGEM_LIMITES_H
#define IMAGEM_LIMITES_H
#include <SDL2/SDL.h>
/* Inspecao estrutural limitada: nao substitui o codec nem valida compressao. */
static inline unsigned img_le16(const Uint8 *b) { return (unsigned)b[0]|((unsigned)b[1]<<8); }
static inline unsigned img_be16(const Uint8 *b) { return ((unsigned)b[0]<<8)|b[1]; }
static inline Uint32 img_be32(const Uint8 *b) {
    return ((Uint32)b[0]<<24)|((Uint32)b[1]<<16)|((Uint32)b[2]<<8)|b[3];
}
static inline int img_dim(unsigned w,unsigned h) {
    return w && h && w<=8192 && h<=8192 && (Uint64)w*h<=16777216ULL;
}
static inline int img_ler(SDL_RWops *r,void *b,size_t n) { return SDL_RWread(r,b,1,n)==n; }
static inline int img_pular(SDL_RWops *r,Sint64 n,Sint64 total) {
    Sint64 p=SDL_RWtell(r);
    return p>=0 && n>=0 && p<=total && n<=total-p && SDL_RWseek(r,n,RW_SEEK_CUR)==p+n;
}
static inline int img_blocos_gif(SDL_RWops *r,Sint64 total) {
    Uint8 n;
    while(img_ler(r,&n,1)) {
        if(!n) return 1;
        if(!img_pular(r,n,total)) return 0;
    }
    return 0;
}
static inline int img_gif(SDL_RWops *r,Sint64 total,int animado) {
    Uint8 h[13], b[9], tag;
    if(!img_ler(r,h,sizeof h) || (SDL_memcmp(h,"GIF87a",6)&&SDL_memcmp(h,"GIF89a",6))) return 0;
    unsigned w=img_le16(h+6),a=img_le16(h+8),frames=0;
    if(!img_dim(w,a)) return 0;
    if(animado && (total>16LL*1024*1024 || w>1920 || a>1080)) return 0;
    if((h[10]&128) && !img_pular(r,3LL*(2U<<(h[10]&7)),total)) return 0;
    while(img_ler(r,&tag,1)) {
        if(tag==0x3b) return frames>0;
        if(tag==0x21) {
            if(!img_ler(r,&tag,1)||!img_blocos_gif(r,total)) return 0;
        } else if(tag==0x2c) {
            if(!img_ler(r,b,9)) return 0;
            unsigned x=img_le16(b),y=img_le16(b+2),fw=img_le16(b+4),fh=img_le16(b+6);
            if(!img_dim(fw,fh)||x>w||y>a||fw>w-x||fh>a-y) return 0;
            if(++frames>96 || (Uint64)w*a*4*frames>64ULL*1024*1024) return 0;
            if((b[8]&128)&&!img_pular(r,3LL*(2U<<(b[8]&7)),total)) return 0;
            if(!img_ler(r,&tag,1)||tag<2||tag>8||!img_blocos_gif(r,total)) return 0;
        } else return 0;
    }
    return 0;
}
static inline int img_jpeg(SDL_RWops *r,Sint64 total) {
    Uint8 b[8],m;
    if(!img_ler(r,b,2)||b[0]!=255||b[1]!=216) return 0;
    for(unsigned i=0;i<4096;++i) {
        if(!img_ler(r,&m,1)||m!=255) return 0;
        do { if(!img_ler(r,&m,1)) return 0; } while(m==255);
        if(m==0||m==0xda||m==0xd9||m==0xd8||(m>=0xd0&&m<=0xd7)) return 0;
        if(!img_ler(r,b,2)) return 0;
        unsigned n=img_be16(b);
        if(n<2) return 0;
        if(m>=0xc0&&m<=0xcf&&m!=0xc4&&m!=0xc8&&m!=0xcc) {
            if(n<8||!img_ler(r,b,6)) return 0;
            return img_dim(img_be16(b+3),img_be16(b+1));
        }
        if(!img_pular(r,n-2,total)) return 0;
    }
    return 0;
}
static inline int imagem_prevalidar(SDL_RWops *r,int animado) {
    Uint8 b[24];
    if(!r) return 0;
    Sint64 total=SDL_RWsize(r);
    if(total<13||total>64LL*1024*1024||SDL_RWseek(r,0,RW_SEEK_SET)!=0) return 0;
    size_t n=SDL_RWread(r,b,1,sizeof b);
    if(SDL_RWseek(r,0,RW_SEEK_SET)!=0) return 0;
    int ok=0;
    if(n>=6&&(!SDL_memcmp(b,"GIF87a",6)||!SDL_memcmp(b,"GIF89a",6))) ok=img_gif(r,total,animado);
    else if(!animado&&n>=24&&!SDL_memcmp(b,"\x89PNG\r\n\x1a\n",8))
        ok=img_be32(b+8)==13&&!SDL_memcmp(b+12,"IHDR",4)&&img_dim(img_be32(b+16),img_be32(b+20));
    else if(!animado&&n>=2&&b[0]==255&&b[1]==216) ok=img_jpeg(r,total);
    return SDL_RWseek(r,0,RW_SEEK_SET)==0&&ok;
}
#endif
