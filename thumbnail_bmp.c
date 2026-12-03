#include "thumbnail_bmp.h"
#include <string.h>

static uint16_t le16(const unsigned char *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1]<<8));
}
static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
bool thumbnail_bmp_header_valid(const unsigned char *h,
                                size_t len, uint64_t actual_bytes) {
    if(!h || len<54u || actual_bytes<54u ||
       actual_bytes>FOFITA_THUMB_FILE_MAX) return false;
    if(h[0]!='B' || h[1]!='M') return false;
    if(le32(h+2)!=(uint32_t)actual_bytes) return false;
    /* Arquivos exportados por SDL_SaveBMP possuem DIB de 40 ou maior. */
    const uint32_t dib=le32(h+14);
    if(dib<40u || dib>124u) return false;
    if(le32(h+18)!=FOFITA_THUMB_W ||
       le32(h+22)!=FOFITA_THUMB_H || le16(h+26)!=1u)
        return false;
    const uint16_t depth=le16(h+28);
    const uint32_t compression=le32(h+30);
    if(depth!=24u && depth!=32u) return false;
    /* BI_RGB ou BI_BITFIELDS de 32 bits; rejeita RLE/JPEG/PNG. */
    if(compression!=0u && !(compression==3u && depth==32u))
        return false;
    const uint32_t offset=le32(h+10);
    const uint32_t min_offset=14u+dib+
        (compression==3u && dib==40u ? 12u : 0u);
    if(offset<min_offset || offset>actual_bytes) return false;
    const uint64_t pitch=((uint64_t)FOFITA_THUMB_W*depth+31u)/32u*4u;
    const uint64_t pixels=pitch*FOFITA_THUMB_H;
    if(pixels>(actual_bytes-offset)) return false;
    const uint32_t declared_pixels=le32(h+34);
    if(declared_pixels!=0u && declared_pixels!=pixels) return false;
    return true;
}

SDL_Surface *thumbnail_bmp_load_checked(const char *path) {
    if(!path || !path[0]) return NULL;
    SDL_RWops *rw=SDL_RWFromFile(path,"rb");
    if(!rw) return NULL;
    const Sint64 length=SDL_RWsize(rw);
    unsigned char header[54];
    if(length<54 || (uint64_t)length>FOFITA_THUMB_FILE_MAX ||
       SDL_RWseek(rw,0,RW_SEEK_SET)!=0 ||
       SDL_RWread(rw,header,1,sizeof(header))!=sizeof(header) ||
       !thumbnail_bmp_header_valid(header,sizeof(header),(uint64_t)length) ||
       SDL_RWseek(rw,0,RW_SEEK_SET)!=0) {
        SDL_RWclose(rw);
        return NULL;
    }
    /* Mesmo descritor validado, sem janela de troca do arquivo por path. */
    SDL_Surface *surface=SDL_LoadBMP_RW(rw,1);
    if(surface && (surface->w!=FOFITA_THUMB_W ||
                   surface->h!=FOFITA_THUMB_H)) {
        SDL_FreeSurface(surface);
        return NULL;
    }
    return surface;
}
