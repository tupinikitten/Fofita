#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../thumbnail_bmp.h"
#include "../state_thumbnail.h"
#include "../game_session.h"
#include "../video_audio.h"

/* Teste do codigo real de captura/preview com um core simulado:
   nenhum ROM, renderer ou arquivo .fst de usuario e tocado. */
static const char *const image_path="b3-thumbnail-security.fst.bmp";
static const char *const state_path="b3-thumbnail-security.fst";
static bool give_frame=true;
static uint8_t frame_tone=120;

bool game_session_state_thumbnail_path(unsigned slot,char *out,size_t cap) {
    if(slot!=1 || !out || !cap) return false;
    int n=snprintf(out,cap,"%s",image_path);
    return n>=0 && (size_t)n<cap;
}
StateIOResult game_session_state_slot_status(unsigned slot) {
    return slot==1?STATE_IO_OK:STATE_IO_EMPTY;
}
SDL_Surface *copiar_frame_jogo_atual(void) {
    if(!give_frame) return NULL;
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(
        0,160,144,32,SDL_PIXELFORMAT_ARGB8888);
    /* Simula frame RGB de emulador convertido para ARGB com alpha=0.
       Antes do fix os cartões apareciam pretos/transparentes. */
    if(s) SDL_FillRect(s,NULL,
        SDL_MapRGBA(s->format,frame_tone,60,80,0));
    return s;
}
static void put32(unsigned char *p,uint32_t n) {
    for(unsigned i=0;i<4;i++) p[i]=(unsigned char)(n>>(8*i));
}
static void assert_state_preserved(void) {
    FILE *f=fopen(state_path,"rb");
    assert(f);
    unsigned char data[8]={0};
    assert(fread(data,1,5,f)==5);
    assert(memcmp(data,"STATE",5)==0);
    assert(fclose(f)==0);
}
int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    assert(SDL_Init(0)==0);
    remove(image_path);
    remove(state_path);
    FILE *f=fopen(state_path,"wb");
    assert(f && fwrite("STATE",1,5,f)==5 && fclose(f)==0);

    /* Thumbnail opcional: gravacao bem-sucedida e decodificacao segura. */
    assert(state_thumbnail_capture(1));
    SDL_Surface *bitmap=thumbnail_bmp_load_checked(image_path);
    assert(bitmap && bitmap->w==FOFITA_THUMB_W &&
           bitmap->h==FOFITA_THUMB_H);
    SDL_Surface *rgba=SDL_ConvertSurfaceFormat(
        bitmap,SDL_PIXELFORMAT_ARGB8888,0);
    assert(rgba);
    Uint32 sample=((Uint32*)((Uint8*)rgba->pixels+
        (size_t)(rgba->h/2)*(size_t)rgba->pitch))[rgba->w/2];
    Uint8 red=0,green=0,blue=0,alpha=0;
    SDL_GetRGBA(sample,rgba->format,&red,&green,&blue,&alpha);
    assert(red==frame_tone && green==60 && blue==80 && alpha==255);
    SDL_FreeSurface(rgba);
    SDL_FreeSurface(bitmap);
    assert_state_preserved();

    f=fopen(image_path,"rb");
    assert(f);
    assert(fseek(f,0,SEEK_END)==0);
    long file_length=ftell(f);
    assert(file_length>=54 && (uint64_t)file_length<=FOFITA_THUMB_FILE_MAX);
    assert(fseek(f,0,SEEK_SET)==0);
    unsigned char header[54],bad[54];
    assert(fread(header,1,sizeof(header),f)==sizeof(header));
    assert(fclose(f)==0);
    assert(thumbnail_bmp_header_valid(header,sizeof(header),(uint64_t)file_length));

    /* Negativos: tamanho inconsistente, limite global e buffer curto. */
    assert(!thumbnail_bmp_header_valid(NULL,sizeof(header),(uint64_t)file_length));
    assert(!thumbnail_bmp_header_valid(header,20,(uint64_t)file_length));
    assert(!thumbnail_bmp_header_valid(header,sizeof(header),
                                       FOFITA_THUMB_FILE_MAX+1u));
    assert(!thumbnail_bmp_header_valid(header,sizeof(header),54));

    memcpy(bad,header,sizeof(bad));
    bad[0]='X'; /* nao e BMP */
    assert(!thumbnail_bmp_header_valid(bad,sizeof(bad),(uint64_t)file_length));

    memcpy(bad,header,sizeof(bad));
    put32(bad+18,65535u); /* imagem-bomba, largura invalida */
    assert(!thumbnail_bmp_header_valid(bad,sizeof(bad),(uint64_t)file_length));

    memcpy(bad,header,sizeof(bad));
    put32(bad+22,65535u); /* altura invalida */
    assert(!thumbnail_bmp_header_valid(bad,sizeof(bad),(uint64_t)file_length));

    memcpy(bad,header,sizeof(bad));
    put32(bad+10,2u); /* offset anterior aos headers */
    assert(!thumbnail_bmp_header_valid(bad,sizeof(bad),(uint64_t)file_length));

    memcpy(bad,header,sizeof(bad));
    put32(bad+14,0x7fffffffu); /* DIB enorme */
    assert(!thumbnail_bmp_header_valid(bad,sizeof(bad),(uint64_t)file_length));

    memcpy(bad,header,sizeof(bad));
    put32(bad+30,1u); /* RLE/compressao desautorizada */
    assert(!thumbnail_bmp_header_valid(bad,sizeof(bad),(uint64_t)file_length));

    memcpy(bad,header,sizeof(bad));
    bad[26]=0; /* numero de planos invalido */
    assert(!thumbnail_bmp_header_valid(bad,sizeof(bad),(uint64_t)file_length));

    memcpy(bad,header,sizeof(bad));
    bad[28]=1;bad[29]=0; /* 1bpp nao suportado */
    assert(!thumbnail_bmp_header_valid(bad,sizeof(bad),(uint64_t)file_length));

    assert(thumbnail_bmp_load_checked(NULL)==NULL);
    assert(thumbnail_bmp_load_checked("b3-thumbnail-absent.bmp")==NULL);
    assert(!state_thumbnail_capture(0));

    /* Descricao correta, mas pixels truncados: rejeitar antes do decode. */
    f=fopen(image_path,"wb");
    assert(f && fwrite(header,1,sizeof(header),f)==sizeof(header) &&
           fclose(f)==0);
    assert(thumbnail_bmp_load_checked(image_path)==NULL);
    assert_state_preserved();

    /* Frame ausente: falha so no preview, nunca no .fst valido. */
    give_frame=false;
    assert(!state_thumbnail_capture(1));
    f=fopen(image_path,"rb");
    assert(!f);
    assert_state_preserved();

    /* Uma nova captura e um overwrite recuperam o preview sem tocar SRAM/.fst. */
    give_frame=true;
    frame_tone=155;
    assert(state_thumbnail_capture(1));
    assert(state_thumbnail_capture(1));
    bitmap=thumbnail_bmp_load_checked(image_path);
    assert(bitmap);
    rgba=SDL_ConvertSurfaceFormat(bitmap,SDL_PIXELFORMAT_ARGB8888,0);
    assert(rgba);
    sample=((Uint32*)((Uint8*)rgba->pixels+
        (size_t)(rgba->h/2)*(size_t)rgba->pitch))[rgba->w/2];
    SDL_GetRGBA(sample,rgba->format,&red,&green,&blue,&alpha);
    assert(red==155 && green==60 && blue==80 && alpha==255);
    SDL_FreeSurface(rgba);
    SDL_FreeSurface(bitmap);
    assert_state_preserved();

    /* Cabecalho em disco com dimensao maliciosa deve ser rejeitado. */
    f=fopen(image_path,"r+b");
    assert(f);
    assert(fseek(f,18,SEEK_SET)==0);
    unsigned char huge[4]={0xff,0xff,0x7f,0};
    assert(fwrite(huge,1,sizeof(huge),f)==sizeof(huge));
    assert(fclose(f)==0);
    assert(thumbnail_bmp_load_checked(image_path)==NULL);
    assert_state_preserved();

    assert(remove(image_path)==0);
    assert(remove(state_path)==0);
    SDL_Quit();
    puts("B3: miniaturas validas, malformadas, truncadas e falha segura OK");
    return 0;
}
