#include "ui_quick_menu.h"
#include "game_session.h"
#include "game_favorites.h"
#include "ui_carousel.h"
#include "core_paths.h"
#include "libretro_core.h"
#include "input_rules.h"
#include "ui_text.h"
#include "video_audio.h"
#include "ui_overlay_palette.h"
#include "state_thumbnail.h"
#include "ui_shapes.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

enum { QUICK_MAIN, QUICK_SLOTS, QUICK_OVERWRITE, QUICK_CONSOLE, QUICK_CORE, QUICK_SETTINGS };
static int layout_choice;
static const char *const layout_labels[]={"Vertical","Vertical invertido","Horizontal","Horizontal invertido","Tela superior","Tela inferior","Hibrido superior","Hibrido inferior"};
static const ConsoleConfig *session_console;
static const char *session_core;
static const char *session_profile_root;
static bool core_choice, preferred_core;
static bool core_installed[2];
static bool has_core_choice(void) { return session_console && session_console->core_alternativo; }
static int main_count(void) { return session_console?6:5; }
static bool opened=false;
static int page=QUICK_MAIN;
static int main_choice=0, settings_choice;
static char game_title[256];
static char slot_dates[FOFITA_STATE_SLOTS][32];

void ui_quick_menu_game_title(const char *title) {
    snprintf(game_title,sizeof(game_title),"%s",title?title:"");
}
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
        slot_dates[i-1][0]='\0';
        if(slots[i-1]==STATE_IO_OK) {
            previews[i-1]=state_thumbnail_load(i,renderer);
            char path[FOFITA_STATE_PATH_MAX];
            struct stat info;
            if(core_state_file_path(i,path,sizeof(path)) && stat(path,&info)==0) {
                struct tm *quando=localtime(&info.st_mtime);
                if(quando) strftime(slot_dates[i-1],sizeof(slot_dates[i-1]),
                                    "%d/%m/%Y  %H:%M",quando);
            }
        }
    }
}
static void say(const char *s) {
    snprintf(feedback,sizeof(feedback),"%s",s ? s : "");
}
void ui_quick_menu_open(const ConsoleConfig *console, const char *core, const char *profile_root) {
    if(game_session_state()!=GAME_SESSION_PAUSED) return;
    session_console=console;
    session_core=core;
    session_profile_root=profile_root;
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
        else if(page==QUICK_CONSOLE || page==QUICK_CORE) page=QUICK_SETTINGS;
        else if(page==QUICK_SLOTS || page==QUICK_SETTINGS) page=QUICK_MAIN;
        else { ui_quick_menu_close(); return UI_QUICK_RESUME; }
        say("");
        return UI_QUICK_NONE;
    }
    if(page==QUICK_MAIN) {
        int count=main_count();
        if(main_choice>=count) main_choice=count-1;
        if(key==SDLK_UP) main_choice=(main_choice+count-1)%count;
        if(key==SDLK_DOWN) main_choice=(main_choice+1)%count;
        if(!accept) return UI_QUICK_NONE;
        if(main_choice==0) {
            ui_quick_menu_close();
            return UI_QUICK_RESUME;
        }
        if(main_choice==3 && session_console) {
            settings_choice=0;
            page=QUICK_SETTINGS;
            say("");
            return UI_QUICK_NONE;
        }
        if(main_choice==count-1) {
            ui_quick_menu_close();
            return UI_QUICK_DASHBOARD;
        }
        if(main_choice==count-2) {
            const char *rom=game_session_rom();
            const bool removendo=game_favorites_contains(rom);
            if(!carousel_alternar_favorito(rom)) say("Não foi possível salvar os favoritos");
            else say(removendo?"Jogo removido dos favoritos":"Jogo adicionado aos favoritos");
            return UI_QUICK_NONE;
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
    if(page==QUICK_SETTINGS) {
        int count=1+(has_core_choice()?1:0)+(core_ds_layout_mask()?1:0);
        if(key==SDLK_UP) settings_choice=(settings_choice+count-1)%count;
        if(key==SDLK_DOWN) settings_choice=(settings_choice+1)%count;
        if(!accept) return UI_QUICK_NONE;
        if(settings_choice==0) {
            ui_quick_menu_close();
            return UI_QUICK_REMAP;
        }
        if(settings_choice==1 && has_core_choice()) {
            preferred_core=core_paths_core_preference(session_profile_root,session_console->id);
            core_choice=preferred_core;
            for(int i=0;i<2;++i)
                core_installed[i]=console_registry_core_opcao(session_console,i!=0)!=NULL;
            page=QUICK_CORE;
        } else {
            layout_choice=core_ds_layout_current();
            if(layout_choice<0 || layout_choice>=8) { say("Layouts indisponiveis"); return UI_QUICK_NONE; }
            page=QUICK_CONSOLE;
        }
        say("");
        return UI_QUICK_NONE;
    }
    if(page==QUICK_CORE) {
        if(key==SDLK_UP || key==SDLK_DOWN || key==SDLK_LEFT || key==SDLK_RIGHT) {
            core_choice=!core_choice;
            say("");
        }
        if(accept) {
            core_installed[core_choice]=console_registry_core_opcao(session_console,core_choice)!=NULL;
            if(!core_installed[core_choice]) say("Emulador nao instalado");
            else if(core_paths_core_preference_save(session_profile_root,session_console->id,core_choice)) {
                preferred_core=core_choice;
                say("Preferencia salva para a proxima abertura");
            } else say("Nao foi possivel salvar a preferencia");
        }
        return UI_QUICK_NONE;
    }
    if(page==QUICK_CONSOLE) {
        unsigned mask=core_ds_layout_mask();
        if(!mask) { page=QUICK_MAIN; main_choice=0; say("Layouts indisponiveis"); return UI_QUICK_NONE; }
        int next=input_layout_grid_move(mask,layout_choice,key);
        if(next<0) return UI_QUICK_NONE;
        if(next!=layout_choice) {
            layout_choice=next;
            say("");
            /* Uma selecao recuperada nao deve ser aplicada por acidente. */
            if(accept) return UI_QUICK_NONE;
        }
        if(accept) {
            if(core_ds_layout_set((unsigned)layout_choice))
                say("Layout salvo; aplicado ao continuar");
            else say("Nao foi possivel salvar o layout");
        }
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
static void bar(SDL_Renderer *r,int x,int y,int w,int h,SDL_Color c) {
    rect(r,(SDL_Rect){x,y,w,h},c,true);
}
/* Icones de linha desenhados com primitivas: sem arquivos nem dependencias. */
static void tray(SDL_Renderer *r,int cx,int cy,SDL_Color c) {
    bar(r,cx-9,cy+9,19,3,c);
    bar(r,cx-9,cy+4,3,8,c);
    bar(r,cx+7,cy+4,3,8,c);
}
static void glyph(SDL_Renderer *r,int kind,int cx,int cy,SDL_Color c) {
    static const char *const names[]={NULL,"save","download","exit","settings-sliders",
                                     "favorite-add","favorite-remove"};
    if(kind>0 && kind<7 && ui_shapes_icon(r,names[kind],(SDL_Rect){cx-12,cy-12,24,24},c)) return;
    switch(kind) {
    case 0: ui_shapes_triangle(r,cx-5,cy-8,cx-5,cy+8,cx+8,cy,c); break;
    case 5: bar(r,cx-9,cy-1,19,3,c); bar(r,cx,cy-10,3,19,c); break;
    case 6: bar(r,cx-9,cy-1,19,3,c); break;
    case 1:
        bar(r,cx-1,cy-9,3,12,c);
        ui_shapes_triangle(r,cx-7,cy,cx+7,cy,cx,cy+8,c);
        tray(r,cx,cy,c);
        break;
    case 2:
        bar(r,cx-1,cy-1,3,11,c);
        ui_shapes_triangle(r,cx-7,cy-1,cx+7,cy-1,cx,cy-9,c);
        tray(r,cx,cy,c);
        break;
    case 4:
        for(int k=-1;k<=1;++k) {
            bar(r,cx-10,cy+k*7,21,2,c);
            bar(r,cx+k*5-1,cy+k*7-3,4,8,c);
        }
        break;
    default:
        bar(r,cx-2,cy-1,11,3,c);
        ui_shapes_triangle(r,cx-9,cy,cx-1,cy-7,cx-1,cy+7,c);
        bar(r,cx+8,cy-9,3,19,c);
        break;
    }
}
/* Linha de dicas: tecla + rotulo; devolve o x final. */
static int hints(SDL_Renderer *r,int x,int y,const char *const items[][2],int n,UiOverlayPalette t) {
    for(int i=0;i<n;i++) {
        int kw=0;
        if(items[i][0][0]=='@') kw=ui_shapes_keycap_icon(r,items[i][0]+1,x,y,t.tile,t.text);
        if(!kw) kw=ui_shapes_keycap(r,items[i][0][0]=='@'?"Setas":items[i][0],x,y,t.tile,t.text);
        x+=kw+8;
        txt(items[i][1],x,y+4,1,t.muted);
        x+=ui_texto_largura(items[i][1],1)+22;
    }
    return x;
}
static void panel(SDL_Renderer *r,SDL_Rect b,UiOverlayPalette t) {
    ui_shapes_rounded(r,(SDL_Rect){b.x-4,b.y+6,b.w+8,b.h+8},29,(SDL_Color){0,0,0,46},0);
    ui_shapes_rounded(r,(SDL_Rect){b.x-2,b.y+3,b.w+4,b.h+4},27,(SDL_Color){0,0,0,46},0);
    ui_shapes_rounded(r,b,25,t.panel,0);
}
static void pill(SDL_Renderer *r,int right,int y,const char *label,SDL_Color fill,SDL_Color dot,SDL_Color ink) {
    int w=ui_texto_largura(label,1)+(dot.a?42:28), h=30, x=right-w;
    ui_shapes_rounded(r,(SDL_Rect){x,y,w,h},h/2,fill,0);
    if(dot.a) ui_shapes_rounded(r,(SDL_Rect){x+14,y+11,8,8},4,dot,0);
    ui_texto_desenhar(label,x+(dot.a?30:14),y+(h-ui_texto_altura(1))/2,1,ink,(SDL_Color){0,0,0,0});
}
static void dashed(SDL_Renderer *r,SDL_Rect b,SDL_Color c) {
    for(int x=b.x+10;x+8<b.x+b.w-8;x+=14) {
        bar(r,x,b.y,8,2,c);
        bar(r,x,b.y+b.h-2,8,2,c);
    }
    for(int y=b.y+10;y+8<b.y+b.h-8;y+=14) {
        bar(r,b.x,y,2,8,c);
        bar(r,b.x+b.w-2,y,2,8,c);
    }
}
/* Diagramas esquematicos: 1 = superior, 2 = inferior.
   Sem capturar o jogo ou alocar texturas. Dimensoes locais <= 76x60. */
static void layout_screen(SDL_Renderer *r,int x,int y,int w,int h,int screen,UiOverlayPalette t) {
    SDL_Color ink=screen==1?t.text:t.accent;
    ui_shapes_rounded(r,(SDL_Rect){x,y,w,h},3,t.panel,0);
    ui_shapes_rounded(r,(SDL_Rect){x,y,w,h},3,ink,2);
    ui_texto_desenhar_centro(screen==1?"1":"2",x+w/2,
        y+(h-ui_texto_altura(1))/2,1,ink,(SDL_Color){0,0,0,0});
}
static void layout_preview(SDL_Renderer *r,int index,int x,int y,UiOverlayPalette t) {
    switch(index) {
    case 0: case 1:
        layout_screen(r,x+20,y+2,36,26,index==0?1:2,t);
        layout_screen(r,x+20,y+32,36,26,index==0?2:1,t);
        break;
    case 2: case 3:
        layout_screen(r,x+1,y+17,36,26,index==2?1:2,t);
        layout_screen(r,x+39,y+17,36,26,index==2?2:1,t);
        break;
    case 4: case 5:
        layout_screen(r,x+6,y+6,64,48,index==4?1:2,t);
        break;
    case 6: case 7:
        layout_screen(r,x,y+12,48,36,index==6?1:2,t);
        layout_screen(r,x+52,y+10,24,18,1,t);
        layout_screen(r,x+52,y+32,24,18,2,t);
        break;
    default: break;
    }
}
void ui_quick_menu_draw(SDL_Renderer *r) {
    if(!opened || !r) return;
    UiOverlayPalette theme=ui_overlay_palette();
    /* Renderiza sobre o jogo pausado na mesma janela SDL. */
    SDL_RenderSetLogicalSize(r,FOFITA_UI_W,FOFITA_UI_H);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    rect(r,(SDL_Rect){0,0,FOFITA_UI_W,FOFITA_UI_H},theme.backdrop,true);
    bool cards=page==QUICK_SLOTS || page==QUICK_OVERWRITE;
    const SDL_Rect box=cards?(SDL_Rect){155,91,970,538}:(SDL_Rect){292,91,696,538};
    panel(r,box,theme);
    int head_x=box.x+36;
    if(page!=QUICK_MAIN) {
        ui_shapes_rounded(r,(SDL_Rect){head_x,126,48,48},24,theme.tile,0);
        if(!ui_shapes_icon(r,"angle-small-left",(SDL_Rect){head_x+8,134,32,32},theme.text))
            ui_shapes_triangle(r,head_x+28,142,head_x+28,158,head_x+18,150,theme.text);
        head_x+=64;
    } else {
        ui_shapes_rounded(r,(SDL_Rect){head_x,126,48,48},12,theme.tile,0);
        ui_shapes_icon(r,"gamepad",(SDL_Rect){head_x+7,133,34,34},
                       ui_menu_preset_ativo()==UI_PRESET_COLORFUL?theme.accent:theme.text);
        head_x+=64;
    }
    txt((page==QUICK_CONSOLE || page==QUICK_CORE || page==QUICK_SETTINGS)?"Configuracoes do console":page==QUICK_MAIN?"Menu rapido":(saving?"Salvar estado":"Carregar estado"),head_x,ui_texto_y_no_meio(147,2),2,theme.text);
    const char *subtitle=page==QUICK_CORE?"Emulador":
        page==QUICK_CONSOLE?"Nintendo DS | Layout das telas":
        page==QUICK_SETTINGS?session_console->nome:
        page==QUICK_MAIN?(game_title[0]?game_title:"Jogo pausado"):
        saving?"Escolha o slot. Slots salvos serão substituídos.":"Escolha o estado que deseja carregar.";
    char subtitle_fit[200];
    ui_texto_ajustar(subtitle,box.x+box.w-head_x-38,1,subtitle_fit,sizeof(subtitle_fit));
    txt(subtitle_fit,head_x+2,164,1,theme.muted);
    pill(r,box.x+box.w-28,126,"Pausado",theme.selected,theme.accent,theme.text);

    if(page==QUICK_MAIN) {
        const char *options[]={"Continuar jogando","Salvar estado","Carregar estado","Configuracoes do console","Voltar ao Dashboard"};
        int count=main_count();
        for(int i=0;i<count;i++) {
            bool favorito=i==count-2;
            SDL_Rect row={328,214+i*(count==6?56:66),624,count==6?48:58};
            int kind=favorito?(game_favorites_contains(game_session_rom())?6:5):(i==count-1)?3:(i==3?4:i);
            bool on=i==main_choice;
            ui_shapes_rounded(r,row,18,on?theme.selected:theme.tile,0);
            if(on) ui_shapes_rounded(r,row,18,theme.accent,2);
            int cy=row.y+row.h/2;
            ui_shapes_rounded(r,(SDL_Rect){row.x+16,cy-20,40,40},20,on?theme.accent:theme.panel,0);
            /* Item selecionado: o icone precisa contrastar com o circulo de
               destaque (claro no preset Light, rosa/azul nos demais). */
            SDL_Color tinta_icone=theme.accent;
            if(on) {
                int lum=(theme.accent.r*299+theme.accent.g*587+theme.accent.b*114)/1000;
                tinta_icone=lum>150?theme.panel:(SDL_Color){255,255,255,255};
            }
            glyph(r,kind,row.x+36,cy,tinta_icone);
            const char *rotulo=favorito
                ? (game_favorites_contains(game_session_rom())?"Remover dos favoritos":"Adicionar aos favoritos")
                : options[i==count-1?4:i];
            txt(rotulo,row.x+74,cy-ui_texto_altura(2)/2,2,on?theme.text:theme.muted);
            if(on && !ui_shapes_icon(r,"angle-small-right",(SDL_Rect){row.x+row.w-48,cy-16,32,32},theme.accent))
                ui_shapes_triangle(r,row.x+row.w-34,cy-8,row.x+row.w-34,cy+8,row.x+row.w-22,cy,theme.accent);
        }
        const char *const keys[][2]={{"@arrows-updown","Escolher"},{"A","Confirmar"},{"B","Voltar"},{"Tab/Guide","Fechar"}};
        hints(r,330,568,keys,4,theme);
    } else if(page==QUICK_SETTINGS) {
        const char *options[3]={"Remapear controles",NULL,NULL};
        int count=1;
        if(has_core_choice()) options[count++]="Emulador";
        if(core_ds_layout_mask()) options[count++]="Layout das telas";
        for(int i=0;i<count;++i) {
            SDL_Rect row={328,214+i*72,624,58};
            bool on=i==settings_choice;
            ui_shapes_rounded(r,row,18,on?theme.selected:theme.tile,0);
            if(on) ui_shapes_rounded(r,row,18,theme.accent,2);
            txt(options[i],row.x+22,row.y+16,2,theme.text);
        }
        const char *const keys[][2]={{"@arrows-updown","Escolher"},{"A/Enter","Abrir"},{"B/Esc","Voltar"}};
        hints(r,330,568,keys,3,theme);
    } else if(page==QUICK_CORE) {
        const char *names[]={session_console->nome_core_principal,session_console->nome_core_alternativo};
        const char *paths[]={session_console->caminho_core,session_console->core_alternativo};
        for(int i=0;i<2;++i) {
            SDL_Rect row={328,214+i*94,624,80};
            bool on=i==(int)core_choice;
            ui_shapes_rounded(r,row,18,on?theme.selected:theme.tile,0);
            if(on) ui_shapes_rounded(r,row,18,theme.accent,2);
            txt(names[i],row.x+22,row.y+10,2,core_installed[i]?theme.text:theme.muted);
            txt(i?"Alternativo":"Principal",row.x+22,row.y+47,1,theme.muted);
            const bool current=session_core && strcmp(session_core,paths[i])==0;
            const char *status=!core_installed[i]?"Nao instalado":
                current && i==(int)preferred_core?"Em uso e preferido":
                current?"Em uso":i==(int)preferred_core?"Preferido":"";
            txt(status,row.x+row.w-22-ui_texto_largura(status,1),row.y+33,1,theme.accent);
        }
        txt("A escolha vale ao abrir o jogo novamente.",330,431,1,theme.muted);
        const char *const keys[][2]={{"@arrows-updown","Escolher"},{"A/Enter","Salvar"},{"B/Esc","Voltar"}};
        hints(r,330,568,keys,3,theme);
    } else if(page==QUICK_CONSOLE) {
        unsigned mask=core_ds_layout_mask();
        int current=core_ds_layout_current();
        int shown=0;
        for(int i=0;i<8;++i) {
            if(!(mask&(1u<<i))) continue;
            SDL_Rect tile={328+(shown%2)*318,214+(shown/2)*82,306,72};
            ++shown;
            bool on=i==layout_choice;
            ui_shapes_rounded(r,tile,18,on?theme.selected:theme.tile,0);
            if(on) ui_shapes_rounded(r,tile,18,theme.accent,2);
            layout_preview(r,i,tile.x+12,tile.y+6,theme);
            const char *label=layout_labels[i];
            int scale=ui_texto_largura(label,2)<=tile.w-112?2:1;
            txt(label,tile.x+100,tile.y+13,scale,theme.text);
            if(i==current) txt("Atual",tile.x+100,tile.y+44,1,theme.accent);
        }
        if(!shown) txt("Layouts indisponiveis",328,240,2,theme.muted);
        else txt("1: tela superior   2: tela inferior",330,546,1,theme.muted);
        const char *const keys[][2]={{"@arrows-leftright","Escolher"},{"A/Enter","Aplicar"},{"B/Esc","Voltar"}};
        hints(r,330,568,keys,3,theme);
    } else {
        for(unsigned i=1;i<=FOFITA_STATE_SLOTS;i++) {
            int x=191+(int)(i-1)*304;
            SDL_Rect card={x,214,282,325};
            bool on=i==chosen_slot;
            ui_shapes_rounded(r,card,20,on?theme.selected:theme.tile,0);
            if(on) ui_shapes_rounded(r,card,20,theme.accent,2);
            SDL_Rect image={x+14,228,254,143};
            if(previews[i-1] && slots[i-1]==STATE_IO_OK) {
                rect(r,image,theme.panel,true);
                SDL_RenderCopy(r,previews[i-1],NULL,&image);
            } else {
                ui_shapes_rounded(r,image,12,theme.panel,0);
                if(slots[i-1]==STATE_IO_EMPTY) {
                    dashed(r,image,theme.muted);
                    bar(r,image.x+image.w/2-1,image.y+image.h/2-12,3,25,theme.muted);
                    bar(r,image.x+image.w/2-12,image.y+image.h/2-1,25,3,theme.muted);
                } else
                    ui_texto_desenhar_centro("Sem miniatura",image.x+image.w/2,
                        image.y+image.h/2-ui_texto_altura(1)/2,1,theme.muted,(SDL_Color){0,0,0,0});
            }
            char slot_name[32];
            snprintf(slot_name,sizeof(slot_name),"Slot %u",i);
            txt(slot_name,x+16,387,2,theme.text);
            bool saved=slots[i-1]==STATE_IO_OK;
            const char *state=status_text(slots[i-1]);
            pill(r,x+card.w-12,382,state,saved && on?theme.accent:theme.panel,
                 (SDL_Color){0,0,0,0},saved && on?(SDL_Color){255,255,255,255}:theme.text);
            if(slot_dates[i-1][0]) txt(slot_dates[i-1],x+16,428,1,theme.muted);
            else if(slots[i-1]==STATE_IO_EMPTY) txt("Nenhum estado",x+16,428,1,theme.muted);
        }
        const char *const keys[][2]={{"@arrows-leftright","Escolher"},{"A/Enter",saving?"Salvar":"Carregar"},{"B/Esc","Voltar"}};
        hints(r,191,568,keys,3,theme);
    }

    if(page==QUICK_OVERWRITE) {
        SDL_Rect ask={328,480,624,120};
        ui_shapes_rounded(r,ask,20,theme.caution,0);
        ui_shapes_rounded(r,ask,20,theme.accent,2);
        ui_shapes_rounded(r,(SDL_Rect){ask.x+22,ask.y+22,44,44},22,theme.accent,0);
        if(!ui_shapes_icon(r,"diamond-exclamation",(SDL_Rect){ask.x+32,ask.y+32,24,24},(SDL_Color){255,255,255,255}))
            ui_texto_desenhar_centro("!",ask.x+44,ask.y+22+(44-ui_texto_altura(2))/2,2,
                (SDL_Color){255,255,255,255},(SDL_Color){0,0,0,0});
        txt("Sobrescrever o estado salvo?",ask.x+84,ask.y+28,2,theme.text);
        const char *const keys[][2]={{"A/Enter","Confirmar"},{"B/Esc","Cancelar"}};
        hints(r,ask.x+22,ask.y+80,keys,2,theme);
    }
    if(feedback[0] && page!=QUICK_OVERWRITE) {
        if(cards) pill(r,box.x+box.w-28,562,feedback,theme.tile,(SDL_Color){0,0,0,0},theme.text);
        else txt(feedback,330,602,1,theme.accent);
    }
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    SDL_RenderSetLogicalSize(r,0,0);
    SDL_RenderSetScale(r,1.0f,1.0f);
    SDL_RenderSetViewport(r,NULL);
}
