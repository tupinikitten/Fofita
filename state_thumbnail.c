#include "state_thumbnail.h"
#include "game_session.h"
#include "video_audio.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define THUMB_W 216
#define THUMB_H 122

static bool replace_thumbnail(const char *from,const char *to) {
#ifdef _WIN32
    return MoveFileExA(from,to,
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)!=0;
#else
    return rename(from,to)==0;
#endif
}

bool state_thumbnail_capture(unsigned slot) {
    char path[FOFITA_STATE_PATH_MAX],temp[FOFITA_STATE_PATH_MAX+8];
    if(!game_session_state_thumbnail_path(slot,path,sizeof(path)))
        return false;
    /* Slot foi gravado; nunca manter imagem antiga se nova captura falhar. */
    if(snprintf(temp,sizeof(temp),"%s.new",path)>=(int)sizeof(temp)) {
        remove(path);
        return false;
    }
    SDL_Surface *frame=copiar_frame_jogo_atual();
    if(!frame) { remove(path); return false; }
    SDL_Surface *preview=SDL_CreateRGBSurfaceWithFormat(
        0,THUMB_W,THUMB_H,32,SDL_PIXELFORMAT_ARGB8888);
    if(!preview) {
        SDL_FreeSurface(frame);
        remove(path);
        return false;
    }
    SDL_FillRect(preview,NULL,SDL_MapRGB(preview->format,17,23,36));
    float sx=(float)THUMB_W/(float)frame->w;
    float sy=(float)THUMB_H/(float)frame->h;
    float s=sx<sy?sx:sy;
    int w=(int)(frame->w*s+0.5f),h=(int)(frame->h*s+0.5f);
    SDL_Rect dst={(THUMB_W-w)/2,(THUMB_H-h)/2,w,h};
    bool ok=w>0 && h>0 &&
        SDL_BlitScaled(frame,NULL,preview,&dst)==0 &&
        SDL_SaveBMP(preview,temp)==0 &&
        replace_thumbnail(temp,path);
    SDL_FreeSurface(preview);
    SDL_FreeSurface(frame);
    if(!ok) {
        remove(temp);
        remove(path);
    }
    return ok;
}

SDL_Texture *state_thumbnail_load(unsigned slot, SDL_Renderer *renderer) {
    if(!renderer || game_session_state_slot_status(slot)!=STATE_IO_OK) return NULL;
    char path[FOFITA_STATE_PATH_MAX];
    if(!game_session_state_thumbnail_path(slot,path,sizeof(path))) return NULL;
    struct stat st;
    if(stat(path,&st)!=0 || st.st_size<=0 || st.st_size>1024*1024)
        return NULL;
    SDL_Surface *image=SDL_LoadBMP(path);
    if(!image) return NULL;
    if(image->w!=THUMB_W || image->h!=THUMB_H) {
        SDL_FreeSurface(image);
        return NULL;
    }
    SDL_Texture *texture=SDL_CreateTextureFromSurface(renderer,image);
    SDL_FreeSurface(image);
    return texture;
}
