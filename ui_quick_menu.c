#include "ui_quick_menu.h"
#include "game_session.h"
#include "ui_text.h"
#include "video_audio.h"
#include "ui_overlay_palette.h"
#include "state_thumbnail.h"
#include <stdio.h>
#include <string.h>

enum { QUICK_MAIN, QUICK_SLOTS, QUICK_OVERWRITE };
static bool opened=false;
static int page=QUICK_MAIN;
static int main_choice=0;
static unsigned chosen_slot=1;
static bool saving=false;
static StateIOResult slots[FOFITA_STATE_SLOTS];
static SDL_Texture *previews[FOFITA_STATE_SLOTS];
static char feedback[180];

static void clear_previews(void) {
    for(unsigned i=0;i<FOFITA_STATE_SLOTS;i++) {
        if(previews[i]) SDL_DestroyTexture(previews[i]);
        previews[i]=NULL;
    }
}
static void scan_slots(void) {
    clear_previews();
    for(unsigned i=1;i<=FOFITA_STATE_SLOTS;i++) {
        slots[i-1]=game_session_state_slot_status(i);
        if(slots[i-1]==STATE_IO_OK)
            previews[i-1]=state_thumbnail_load(i,renderer);
    }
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
    clear_previews();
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
static StateIOResult save_selected(void) {
    StateIOResult result=game_session_save_state_slot(chosen_slot);
    bool has_image=false;
    if(result==STATE_IO_OK)
        has_image=state_thumbnail_capture(chosen_slot);
    scan_slots();
    result_message(chosen_slot,true,result);
    if(result==STATE_IO_OK && !has_image)
        say("Estado salvo; miniatura nao disponivel");
    return result;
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
    StateIOResult result;
    if(saving) result=save_selected();
    else {
        result=game_session_load_state_slot(chosen_slot);
        scan_slots();
        result_message(chosen_slot,false,result);
    }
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
        save_selected();
        page=QUICK_SLOTS;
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
    UiOverlayPalette theme=ui_overlay_palette();
    /* Renderiza sobre o jogo pausado na mesma janela SDL. */
    SDL_RenderSetLogicalSize(r,FOFITA_UI_W,FOFITA_UI_H);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    rect(r,(SDL_Rect){0,0,FOFITA_UI_W,FOFITA_UI_H},theme.backdrop,true);
    rect(r,(SDL_Rect){292,91,696,538},theme.panel,true);
    rect(r,(SDL_Rect){292,91,696,538},theme.border,false);
    txt("Menu rapido",330,122,3,theme.text);
    txt("Fofita  |  Jogo pausado",330,165,2,theme.muted);
    rect(r,(SDL_Rect){330,203,620,2},theme.border,true);

    if(page==QUICK_MAIN) {
        const char *options[]={"Continuar jogando","Salvar estado","Carregar estado","Voltar ao Dashboard"};
        for(int i=0;i<4;i++) {
            int y=224+i*83;
            if(i==main_choice) {
                rect(r,(SDL_Rect){329,y-7,622,66},theme.selected,true);
                rect(r,(SDL_Rect){329,y-7,622,66},theme.accent,false);
            }
            txt(options[i],353,y+7,2,i==main_choice?theme.text:theme.muted);
        }
        txt("Tab/Y: fechar  |  A: confirmar  |  B: voltar",330,584,1,theme.muted);
    } else {
        txt(saving?"Salvar estado":"Carregar estado",332,225,2,theme.text);
        txt("Escolha diretamente o slot desejado:",332,263,1,theme.muted);
        for(unsigned i=1;i<=FOFITA_STATE_SLOTS;i++) {
            int x=332+(int)(i-1)*210;
            SDL_Rect card={x,299,198,194};
            rect(r,card,theme.tile,true);
            rect(r,card,i==chosen_slot?theme.accent:theme.border,false);
            SDL_Rect image={x+12,313,174,98};
            rect(r,image,theme.panel,true);
            if(previews[i-1] && slots[i-1]==STATE_IO_OK)
                SDL_RenderCopy(r,previews[i-1],NULL,&image);
            else
                ui_texto_desenhar_centro(slots[i-1]==STATE_IO_EMPTY ?
                    "Slot vazio":"Sem miniatura",x+99,350,1,
                    theme.muted,(SDL_Color){0,0,0,0});
            char slot_name[32];
            snprintf(slot_name,sizeof(slot_name),"Slot %u",i);
            txt(slot_name,x+17,422,2,theme.text);
            txt(status_text(slots[i-1]),x+17,460,1,
                slots[i-1]==STATE_IO_OK?theme.accent:theme.muted);
        }
        txt("Setas: escolher  |  A/Enter: confirmar",331,510,1,theme.muted);
        txt("B/Esc: voltar",331,539,1,theme.muted);
    }

    if(page==QUICK_OVERWRITE) {
        rect(r,(SDL_Rect){315,476,652,96},theme.caution,true);
        rect(r,(SDL_Rect){315,476,652,96},theme.accent,false);
        txt("Sobrescrever o estado salvo?",332,494,2,theme.text);
        txt("A/Enter confirma  |  B/Esc cancela",332,539,1,theme.text);
    }
    if(feedback[0]) txt(feedback,330,587,1,theme.accent);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    SDL_RenderSetLogicalSize(r,0,0);
    SDL_RenderSetScale(r,1.0f,1.0f);
    SDL_RenderSetViewport(r,NULL);
}
