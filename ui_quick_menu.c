#include "ui_quick_menu.h"
#include "game_session.h"
#include "ui_text.h"
#include "video_audio.h"
#include <stdio.h>
#include <string.h>

enum { QUICK_MAIN, QUICK_SLOTS, QUICK_OVERWRITE };
static bool opened=false;
static int page=QUICK_MAIN;
static int main_choice=0;
static unsigned chosen_slot=1;
static bool saving=false;
static StateIOResult slots[FOFITA_STATE_SLOTS];
static char feedback[180];

static void scan_slots(void) {
    for(unsigned i=1;i<=FOFITA_STATE_SLOTS;i++)
        slots[i-1]=game_session_state_slot_status(i);
}
static void say(const char *s) {
    snprintf(feedback,sizeof(feedback),"%s",s ? s : "");
}
void ui_quick_menu_open(void) {
    if(game_session_state()!=GAME_SESSION_PAUSED) return;
    opened=true;
    page=QUICK_MAIN;
    main_choice=0;
    chosen_slot=game_session_state_slot();
    if(chosen_slot<1 || chosen_slot>FOFITA_STATE_SLOTS) chosen_slot=1;
    saving=false;
    say("");
    scan_slots();
}
void ui_quick_menu_close(void) {
    opened=false;
    say("");
}
bool ui_quick_menu_is_open(void) { return opened; }

static const char *status_text(StateIOResult state) {
    switch(state) {
    case STATE_IO_OK: return "Salvo";
    case STATE_IO_EMPTY: return "Vazio";
    case STATE_IO_INCOMPATIBLE: return "Incompativel";
    case STATE_IO_CORRUPT: return "Corrompido";
    case STATE_IO_ERROR: return "Erro de leitura";
    case STATE_IO_UNSUPPORTED: return "Indisponivel";
    default: return "Indisponivel";
    }
}
static void result_message(unsigned slot,bool save,StateIOResult result) {
    char s[180];
    snprintf(s,sizeof(s),"Slot %u: %s - %s",slot,
        save?"salvar":"carregar",state_io_description(result));
    say(s);
}
static UiQuickMenuAction operate(void) {
    StateIOResult s=slots[chosen_slot-1];
    if(!saving && s!=STATE_IO_OK) {
        result_message(chosen_slot,false,s);
        return UI_QUICK_NONE;
    }
    if(saving && s!=STATE_IO_EMPTY && s!=STATE_IO_OK) {
        result_message(chosen_slot,true,s);
        return UI_QUICK_NONE;
    }
    if(saving && s==STATE_IO_OK) {
        page=QUICK_OVERWRITE;
        return UI_QUICK_NONE;
    }
    StateIOResult result=saving ?
        game_session_save_state_slot(chosen_slot) :
        game_session_load_state_slot(chosen_slot);
    scan_slots();
    result_message(chosen_slot,saving,result);
    if(!saving && result==STATE_IO_OK) {
        ui_quick_menu_close();
        return UI_QUICK_RESUME;
    }
    return UI_QUICK_NONE;
}
UiQuickMenuAction ui_quick_menu_key(SDL_Keycode key) {
    if(!opened) return UI_QUICK_NONE;
    bool accept=key==SDLK_RETURN || key==SDLK_KP_ENTER || key==SDLK_x || key==SDLK_SPACE;
    if(key==SDLK_ESCAPE || key==SDLK_BACKSPACE) {
        if(page==QUICK_OVERWRITE) page=QUICK_SLOTS;
        else if(page==QUICK_SLOTS) page=QUICK_MAIN;
        else { ui_quick_menu_close(); return UI_QUICK_RESUME; }
        say("");
        return UI_QUICK_NONE;
    }
    if(page==QUICK_MAIN) {
        if(key==SDLK_UP) main_choice=(main_choice+3)%4;
        if(key==SDLK_DOWN) main_choice=(main_choice+1)%4;
        if(!accept) return UI_QUICK_NONE;
        if(main_choice==0) {
            ui_quick_menu_close();
            return UI_QUICK_RESUME;
        }
        if(main_choice==3) {
            ui_quick_menu_close();
            return UI_QUICK_DASHBOARD;
        }
        const CoreCapabilities *caps=game_session_capabilities();
        if(!caps || !caps->save_states_available) {
            say("Este core nao oferece savestates");
            return UI_QUICK_NONE;
        }
        saving=(main_choice==1);
        page=QUICK_SLOTS;
        scan_slots();
        say("");
        return UI_QUICK_NONE;
    }
    if(page==QUICK_SLOTS) {
        if(key==SDLK_LEFT || key==SDLK_UP)
            chosen_slot=chosen_slot==1 ? FOFITA_STATE_SLOTS : chosen_slot-1;
        if(key==SDLK_RIGHT || key==SDLK_DOWN)
            chosen_slot=chosen_slot%FOFITA_STATE_SLOTS+1;
        if(accept) return operate();
        return UI_QUICK_NONE;
    }
    if(page==QUICK_OVERWRITE && accept) {
        /* Confirmação explicitamente iniciada a partir de um slot salvo. */
        StateIOResult result=game_session_save_state_slot(chosen_slot);
        scan_slots();
        page=QUICK_SLOTS;
        result_message(chosen_slot,true,result);
    }
    return UI_QUICK_NONE;
}

static void rect(SDL_Renderer *r,SDL_Rect b,SDL_Color color,bool fill) {
    SDL_SetRenderDrawColor(r,color.r,color.g,color.b,color.a);
    if(fill) SDL_RenderFillRect(r,&b);
    else SDL_RenderDrawRect(r,&b);
}
static void txt(const char *s,int x,int y,int scale,SDL_Color c) {
    ui_texto_desenhar(s,x,y,scale,c,(SDL_Color){0,0,0,0});
}
void ui_quick_menu_draw(SDL_Renderer *r) {
    if(!opened || !r) return;
    /* O jogo usa pixels fisicos; desenhar apenas o overlay em 1280x720. */
    SDL_RenderSetLogicalSize(r,FOFITA_UI_W,FOFITA_UI_H);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    const SDL_Color text={245,249,255,255};
    const SDL_Color muted={177,195,215,255};
    const SDL_Color bright={150,212,254,255};
    rect(r,(SDL_Rect){0,0,FOFITA_UI_W,FOFITA_UI_H},(SDL_Color){9,16,27,195},true);
    rect(r,(SDL_Rect){292,91,696,538},(SDL_Color){29,42,61,250},true);
    rect(r,(SDL_Rect){292,91,696,538},(SDL_Color){117,153,190,255},false);
    txt("Menu rapido",330,122,3,text);
    txt("Fofita  |  Jogo pausado",330,165,2,muted);
    rect(r,(SDL_Rect){330,203,620,2},(SDL_Color){95,134,166,255},true);

    if(page==QUICK_MAIN) {
        const char *options[]={"Continuar jogando","Salvar estado","Carregar estado","Voltar ao Dashboard"};
        for(int i=0;i<4;i++) {
            int y=224+i*83;
            if(i==main_choice) {
                rect(r,(SDL_Rect){329,y-7,622,66},(SDL_Color){49,89,122,255},true);
                rect(r,(SDL_Rect){329,y-7,622,66},bright,false);
            }
            txt(options[i],353,y+7,2,i==main_choice?text:muted);
        }
        txt("Tab / Y abre este menu  |  B / Esc volta",330,584,1,muted);
    } else {
        txt(saving?"Salvar estado":"Carregar estado",332,225,2,text);
        txt("Escolha um dos tres slots:",332,263,1,muted);
        for(unsigned i=1;i<=FOFITA_STATE_SLOTS;i++) {
            int x=332+(int)(i-1)*210;
            SDL_Rect card={x,313,198,153};
            rect(r,card,(SDL_Color){39,58,79,255},true);
            rect(r,card,i==chosen_slot?bright:(SDL_Color){86,109,137,255},false);
            char slot_name[32];
            snprintf(slot_name,sizeof(slot_name),"Slot %u",i);
            txt(slot_name,x+18,343,2,text);
            txt(status_text(slots[i-1]),x+18,397,1,slots[i-1]==STATE_IO_OK?bright:muted);
        }
        txt("Setas: escolher  |  A / Enter: confirmar",331,505,1,muted);
        txt("B / Esc: voltar",331,533,1,muted);
    }

    if(page==QUICK_OVERWRITE) {
        rect(r,(SDL_Rect){315,478,652,93},(SDL_Color){99,63,58,255},true);
        rect(r,(SDL_Rect){315,478,652,93},(SDL_Color){241,174,136,255},false);
        txt("Sobrescrever o estado salvo?",332,495,2,text);
        txt("A / Enter confirma  |  B / Esc cancela",332,538,1,text);
    }
    if(feedback[0]) txt(feedback,330,587,1,bright);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    SDL_RenderSetLogicalSize(r,0,0);
    SDL_RenderSetScale(r,1.0f,1.0f);
    SDL_RenderSetViewport(r,NULL);
}
