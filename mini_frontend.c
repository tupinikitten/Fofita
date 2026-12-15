#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <SDL2/SDL.h>
#include "video_audio.h"
#include "game_session.h"
#include "game_video.h"
#include "shader_manager.h"
#include "libretro_core.h"
#include "input.h"
#include "input_rules.h"
#include "input_bindings.h"
#include "input_latch.h"
#include "console_registry.h"
#include "core_paths.h"
#include "ui_carousel.h"
#include "ui_menu.h"
#include "ui_quick_menu.h"
#include "ui_shapes.h"
#include "ui_text.h"
#include "ui_overlay_palette.h"
#include "state_thumbnail.h"
#include "instance_guard_policy.h"
#include "app_paths.h"
#include "frame_clock.h"
#ifdef _WIN32
#include <windows.h>
#endif
#include <string.h>

/* true enquanto o menu esta na tela; input.c usa isto para nao repassar teclas ao jogo. */
bool em_menu = true;
/* Feedback provisório na barra de titulo, sem alterar o dashboard. */
static Uint32 titulo_estado_ate=0;
static char titulo_jogo[256];
/* Modal visivel no Dashboard: preserva jogo pausado ate confirmacao. */
static bool dialog_switch;
static bool dialog_yes=false;
static const ConsoleConfig *pending_console;
static const char *pending_core;
static const ConsoleConfig *active_console;
static const char *active_core;
static char *profile_root;
static char pending_rom[2048];
#ifdef _WIN32
static HANDLE instance_mutex=NULL;
/* 1 = permitido, 0 = segunda instancia, -1 = falha do guarda. */
static int single_instance_enter(void) {
    HANDLE candidate=CreateMutexA(NULL,TRUE,"Local\\TupiniKitten.Fofita.instance");
    DWORD last_error=candidate ? GetLastError() : 0;
    InstanceStartDecision decision=instance_guard_decide(
        candidate!=NULL,candidate && last_error==ERROR_ALREADY_EXISTS);
    if(decision!=INSTANCE_START_ALLOWED) {
        if(candidate) CloseHandle(candidate);
        MessageBoxA(NULL,
            decision==INSTANCE_ALREADY_RUNNING
                ? "O Fofita ja esta aberto. Use a janela existente."
                : "Nao foi possivel garantir uma unica instancia. O Fofita nao sera iniciado.",
            "Fofita",MB_OK|MB_ICONWARNING);
        return decision==INSTANCE_ALREADY_RUNNING ? 0 : -1;
    }
    instance_mutex=candidate;
    return 1;
}
static void single_instance_leave(void) {
    if(instance_mutex) { ReleaseMutex(instance_mutex); CloseHandle(instance_mutex); instance_mutex=NULL; }
}
#else
static int single_instance_enter(void) { return 1; }
static void single_instance_leave(void) {}
#endif
static const char *titulo_janela_jogo(void) {
    return audio_core_disponivel() ? "Fofita | Tab: Menu rapido"
        : "Fofita | Audio indisponivel | Tab: Menu rapido";
}
static void aviso_savestate(const char *texto) {
    SDL_SetWindowTitle(window,texto);
    titulo_estado_ate=SDL_GetTicks()+2600u;
}

/* Inicia uma ROM especifica, depois de validar que nao existe outro core. */
static bool iniciar_jogo_novo(const ConsoleConfig *console,const char *core,const char *rom) {
    if(!core || !rom || !core[0] || !rom[0]) return false;
    proporcao_video=0.0f;
    if(!game_session_start(core,rom)) {
        const char *fallback=NULL;
        GameSessionError erro=game_session_last_error();
        if(console && (strcmp(console->id,"gb")==0 || strcmp(console->id,"gbc")==0) &&
           (erro==GAME_SESSION_ERROR_CORE || erro==GAME_SESSION_ERROR_GAME))
            fallback=console_registry_core_opcao(console,core==console->caminho_core);
        if(!fallback || fallback==core || !game_session_start(fallback,rom)) {
            const char *detalhe=core_start_error();
            ui_menu_aviso(game_session_last_error()==GAME_SESSION_ERROR_ARGUMENT
                ? "Caminho do jogo muito longo"
                : detalhe ? detalhe : "Falha ao iniciar o jogo");
            return false;
        }
        core=fallback;
    }
    ui_menu_fechar_favoritos();
    active_console=console;
    active_core=core;
    input_bindings_select_console(console?console->id:NULL);
    const char *nome=rom;
    for(const char *p=rom;*p;++p) if(*p=='/' || *p=='\\') nome=p+1;
    snprintf(titulo_jogo,sizeof(titulo_jogo),"%s",nome);
    char *ext=strrchr(titulo_jogo,'.');
    if(ext && ext!=titulo_jogo) *ext='\0';
    ui_quick_menu_game_title(titulo_jogo);
    descartar_textura_jogo();
    shader_limpar_falha(); /* cada jogo tenta o shader escolhido novamente */
    limpar_audio();
    pausar_audio(false);
    configurar_video_jogo();
    input_latch_reset();
    em_menu=false;
    SDL_SetWindowTitle(window,titulo_janela_jogo());
    return true;
}

/* O cartucho atual retoma sem reabrir a ROM. Um cartucho diferente exige
   confirmacao no Dashboard, ao estilo do Switch. */
static bool iniciar_jogo_atual(void) {
    const ConsoleConfig *console=carousel_console_atual();
    const char *rom=obter_caminho_jogo_atual();
    const bool alternate=console && console->core_alternativo &&
        core_paths_core_preference(profile_root,console->id);
    const char *core=console_registry_core_preferido(console,alternate);
    if(!rom || !rom[0]) {
        ui_menu_aviso("Nenhum jogo para iniciar");
        return false;
    }
    if(game_session_state()==GAME_SESSION_PAUSED) {
        if(!game_session_matches(active_core,rom)) {
            if(!core) {
                ui_menu_aviso("Nenhum emulador instalado para este console");
                return false;
            }
            if(snprintf(pending_rom,sizeof(pending_rom),"%s",rom)>=(int)sizeof(pending_rom)) {
                ui_menu_aviso("Caminho do jogo muito longo");
                return false;
            }
            pending_console=console;
            pending_core=core;
            dialog_switch=true;
            dialog_yes=false;
            return false;
        }
        if(!game_session_set_paused(false)) {
            ui_menu_aviso("Nao foi possivel retomar a partida");
            return false;
        }
        ui_menu_fechar_favoritos();
        input_bindings_select_console(active_console?active_console->id:NULL);
        configurar_video_jogo();
        limpar_audio();
        pausar_audio(false);
        input_latch_reset();
        em_menu=false;
        ui_menu_jogo_pausado(NULL);
        SDL_SetWindowTitle(window,titulo_janela_jogo());
        return true;
    }
    if(!core) {
        ui_menu_aviso("Nenhum emulador instalado para este console");
        return false;
    }
    return iniciar_jogo_novo(console,core,rom);
}

/* Suspende em memoria, sem escrever savestate ou descarregar o core. */
static void voltar_ao_menu(void) {
    if(!game_session_set_paused(true)) return;
    ui_quick_menu_close();
    limpar_audio();
    pausar_audio(true);
    configurar_video_menu();
    input_latch_reset();
    em_menu=true;
    dialog_switch=false;
    ui_menu_focar_carrossel();
    ui_menu_jogo_pausado(titulo_jogo);
    if(shader_falhou())
        ui_menu_aviso("Shader indisponivel: imagem normal (ver fofita_shader.log)");
    SDL_SetWindowTitle(window,"Fofita | Jogo em pausa");
    titulo_estado_ate=0;
}

/* Fechamento explicito conserva o checkpoint SRAM e estados em disco. */
static void fechar_jogo_suspenso(void) {
    if(game_session_state()!=GAME_SESSION_PAUSED) return;
    game_session_stop();
    active_console=NULL;
    active_core=NULL;
    ui_menu_jogo_pausado(NULL);
    limpar_audio();
    pausar_audio(false);
    descartar_textura_jogo();
    proporcao_video=0.0f;
    input_latch_reset();
    SDL_SetWindowTitle(window,"Fofita");
    ui_menu_aviso("Jogo fechado; saves preservados");
}
static void confirmar_dialogo(void) {
    dialog_switch=false;
    if(!dialog_yes || game_session_state()!=GAME_SESSION_PAUSED) {
        ui_menu_aviso("Cancelado; a partida segue suspensa");
        return;
    }
    fechar_jogo_suspenso();
    iniciar_jogo_novo(pending_console,pending_core,pending_rom);
}
static const SDL_Rect dialog_cancel={352,395,282,56};
static const SDL_Rect dialog_accept={646,395,282,56};

static void desenhar_dialogo_dashboard(void) {
    if(!dialog_switch) return;
    UiOverlayPalette theme=ui_overlay_palette();
    SDL_Color no_shadow={0,0,0,0};
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer,theme.backdrop.r,theme.backdrop.g,
                           theme.backdrop.b,theme.backdrop.a);
    SDL_Rect backdrop={0,0,FOFITA_UI_W,FOFITA_UI_H};
    SDL_RenderFillRect(renderer,&backdrop);
    SDL_Rect panel={320,248,640,228};
    ui_shapes_rounded(renderer,(SDL_Rect){panel.x-4,panel.y+6,panel.w+8,panel.h+8},29,(SDL_Color){0,0,0,46},0);
    ui_shapes_rounded(renderer,(SDL_Rect){panel.x-2,panel.y+3,panel.w+4,panel.h+4},27,(SDL_Color){0,0,0,46},0);
    ui_shapes_rounded(renderer,panel,25,theme.panel,0);
    /* Icone de alerta: circulo suave com triangulo e exclamacao. */
    ui_shapes_rounded(renderer,(SDL_Rect){352,281,64,64},32,theme.selected,0);
    if(!ui_shapes_icon(renderer,"diamond-exclamation",(SDL_Rect){366,295,36,36},theme.accent)) {
        ui_shapes_triangle(renderer,384,295,368,327,400,327,theme.accent);
        ui_shapes_rounded(renderer,(SDL_Rect){383,305,3,12},1,theme.panel,0);
        ui_shapes_rounded(renderer,(SDL_Rect){383,320,3,3},1,theme.panel,0);
    }
    ui_texto_desenhar("Fechar o jogo atual?",434,289,2,theme.text,no_shadow);
    ui_texto_desenhar("Para abrir outro jogo, o atual será encerrado.",
                         434,325,1,theme.muted,no_shadow);
    ui_texto_desenhar("O progresso não salvo será perdido.",
                     434,350,1,theme.muted,no_shadow);
    SDL_Rect cancel=dialog_cancel, accept=dialog_accept;
    ui_shapes_rounded(renderer,cancel,28,dialog_yes?theme.tile:theme.selected,0);
    ui_shapes_rounded(renderer,accept,28,dialog_yes?theme.selected:theme.tile,0);
    ui_shapes_rounded(renderer,dialog_yes?accept:cancel,28,theme.accent,2);
    ui_texto_desenhar_centro("Cancelar",cancel.x+cancel.w/2,
        cancel.y+(cancel.h-ui_texto_altura(2))/2,2,theme.text,no_shadow);
    ui_texto_desenhar_centro("Fechar jogo",accept.x+accept.w/2,
        accept.y+(accept.h-ui_texto_altura(2))/2,2,theme.text,no_shadow);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}

/* Fica na propria janela SDL, sem criar outra instancia nem abrir pop-up nativo. */
static void abrir_menu_rapido(void) {
    if(em_menu || game_session_state()!=GAME_SESSION_PLAYING) return;
    if(!game_session_set_paused(true)) return;
    limpar_audio();
    pausar_audio(true);
    input_latch_reset();
    ui_quick_menu_open(active_console,active_core,profile_root);
}
static void receber_acao_rapida(UiQuickMenuAction acao) {
    if(acao==UI_QUICK_DASHBOARD || acao==UI_QUICK_REMAP) {
        voltar_ao_menu();
        if(acao==UI_QUICK_REMAP) ui_menu_abrir_controles(active_console);
    } else if(acao==UI_QUICK_RESUME) {
        game_session_set_paused(false);
        limpar_audio();
        pausar_audio(false);
        input_latch_reset();
    }
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    int guard_status=single_instance_enter();
    if(guard_status<=0) return guard_status==0 ? 0 : 1;
    if (!app_enter_install_directory()) {
#ifdef _WIN32
        MessageBoxA(NULL, "Nao foi possivel acessar a pasta do Fofita.", "Fofita", MB_OK|MB_ICONERROR);
#endif
        single_instance_leave();
        return 1;
    }
    if (!init_video_audio()) { single_instance_leave(); return 1; }

    input_bindings_initialize(); /* Carrega preferencia antes do primeiro jogo. */
    init_carousel();

    if (!ui_menu_init()) {
        fechar_carousel();
        fechar_video_audio();
        single_instance_leave();
        return 1;
    }

    profile_root=SDL_GetPrefPath("TupiniKitten","Fofita");
    bool rodando = true;
    SDL_Event event;
    SDL_GameController *controle = NULL;
    Uint32 repeticao_analogica = 0;
    /* SDL envia BUTTONDOWN uma unica vez para o D-pad. Repetimos enquanto
       a direcao estiver pressionada, como uma tecla segurada no PC. */
    int direcao_dpad = 0;
    Uint32 repetir_dpad_em = 0;
    if(SDL_NumJoysticks()>0 && SDL_IsGameController(0))
        controle=SDL_GameControllerOpen(0);
    ui_menu_controle_conectado(controle!=NULL);

    double deadline=0.0, previous_fps=0.0;
    const double clock_hz=(double)SDL_GetPerformanceFrequency();
    while (rodando) {
        while (SDL_PollEvent(&event)) {
            if(!em_menu && !ui_quick_menu_is_open()) input_latch_event(&event);
            /* A captura de botao deve receber o evento BRUTO: nao traduzir
               gamepad em Enter/Esc enquanto Configuracoes espera uma entrada. */
            if(em_menu && ui_menu_capturar_remapeamento(&event)) continue;
            if (event.type == SDL_QUIT) {
                rodando = false;
                continue;
            }
            /* Os shaders usam uma segunda janela, oculta. No SDL2 classico o
               SDL_QUIT so chega quando a ultima janela fecha: tratar o botao
               fechar da janela principal explicitamente. */
            if(event.type==SDL_WINDOWEVENT &&
               event.window.event==SDL_WINDOWEVENT_CLOSE &&
               event.window.windowID==SDL_GetWindowID(window)) {
                rodando = false;
                continue;
            }
            if(event.type==SDL_WINDOWEVENT &&
               (event.window.event==SDL_WINDOWEVENT_RESIZED ||
                event.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)) {
                atualizar_video_redimensionado();
                continue;
            }

            if (event.type == SDL_DROPFILE) {
                if (em_menu) ui_menu_wallpaper_solto(event.drop.file);
                SDL_free(event.drop.file);
                continue;
            }
            if(event.type==SDL_CONTROLLERDEVICEADDED) {
                if(!controle && SDL_IsGameController(event.cdevice.which))
                    controle=SDL_GameControllerOpen(event.cdevice.which);
                ui_menu_controle_conectado(controle!=NULL);
                continue;
            }
            if(event.type==SDL_CONTROLLERDEVICEREMOVED) {
                if(controle && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controle))==event.cdevice.which) {
                    SDL_GameControllerClose(controle);
                    controle=NULL;
                }
                ui_menu_controle_conectado(controle!=NULL);
                direcao_dpad=0;
                continue;
            }
            if(event.type==SDL_CONTROLLERBUTTONUP) {
                if((event.cbutton.button==SDL_CONTROLLER_BUTTON_DPAD_LEFT &&
                    direcao_dpad==-1) ||
                   (event.cbutton.button==SDL_CONTROLLER_BUTTON_DPAD_RIGHT &&
                    direcao_dpad==1)) direcao_dpad=0;
                continue;
            }
            if(event.type==SDL_MOUSEWHEEL) {
                if(em_menu) ui_menu_rolagem(event.wheel.y);
                continue;
            }
            if(event.type==SDL_MOUSEBUTTONDOWN && event.button.button==SDL_BUTTON_LEFT) {
                if(em_menu && dialog_switch) {
                    SDL_Point pt={event.button.x,event.button.y};
                    if(SDL_PointInRect(&pt,&dialog_cancel) || SDL_PointInRect(&pt,&dialog_accept)) {
                        dialog_yes=SDL_PointInRect(&pt,&dialog_accept);
                        confirmar_dialogo();
                    }
                    continue;
                }
                if(em_menu) {
                    /* SDL_RenderSetLogicalSize ja converte os eventos do mouse. */
                    MenuAcao a=ui_menu_clique(event.button.x,event.button.y);
                    if(a==MENU_ACAO_INICIAR_JOGO) iniciar_jogo_atual();
                }
                continue;
            }
            if(event.type==SDL_MOUSEMOTION) {
                if(em_menu && (event.motion.state & SDL_BUTTON_LMASK)) {
                    ui_menu_arrastar(event.motion.x,event.motion.y);
                }
                continue;
            }
            if(event.type==SDL_MOUSEBUTTONUP && event.button.button==SDL_BUTTON_LEFT) {
                ui_menu_soltar();
                continue;
            }
            SDL_Keycode tecla=SDLK_UNKNOWN;
            Uint16 mod=0;
            int repetir=0;
            if(event.type==SDL_KEYDOWN) {
                tecla=event.key.keysym.sym;
                mod=event.key.keysym.mod;
                repetir=event.key.repeat;
            } else if(event.type==SDL_CONTROLLERBUTTONDOWN) {
                /* Durante a partida, SDL entrega os botoes diretamente
                   ao core via input.c. NUNCA converter B em ESC aqui:
                   Zelda e Pokemon precisam de B em seus menus de jogo.
                   Para sair pelo gamepad, pressione Back+Start juntos. */
                if(!em_menu && ui_quick_menu_is_open()) {
                    /* O overlay consome A/B e direcional, sem enviar ao core. */
                } else if(!em_menu) {
                    if(input_gamepad_quick_menu(true,(SDL_GameControllerButton)event.cbutton.button)) {
                        abrir_menu_rapido();
                        continue;
                    }
                    if(controle &&
                       SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controle))==
                       event.cbutton.which &&
                       input_gamepad_exit_combo(
                           true,
                           (SDL_GameControllerButton)event.cbutton.button,
                           SDL_GameControllerGetButton(controle,SDL_CONTROLLER_BUTTON_START)!=0,
                           SDL_GameControllerGetButton(controle,SDL_CONTROLLER_BUTTON_BACK)!=0))
                        voltar_ao_menu();
                    continue;
                }
                if(em_menu && (event.cbutton.button==SDL_CONTROLLER_BUTTON_DPAD_LEFT ||
                   event.cbutton.button==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) {
                    direcao_dpad=event.cbutton.button==SDL_CONTROLLER_BUTTON_DPAD_LEFT?-1:1;
                    repetir_dpad_em=SDL_GetTicks()+270;
                }
                switch(event.cbutton.button) {
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT: tecla=SDLK_LEFT; break;
                case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: tecla=SDLK_RIGHT; break;
                case SDL_CONTROLLER_BUTTON_DPAD_UP: tecla=SDLK_UP; break;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN: tecla=SDLK_DOWN; break;
                case SDL_CONTROLLER_BUTTON_A: tecla=SDLK_RETURN; break;
                case SDL_CONTROLLER_BUTTON_B: tecla=SDLK_ESCAPE; break;
                case SDL_CONTROLLER_BUTTON_Y: tecla=game_session_state()==GAME_SESSION_PAUSED?SDLK_DELETE:SDLK_e; break;
                case SDL_CONTROLLER_BUTTON_X: tecla=SDLK_f; break; /* enquadramento */
                case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: tecla=SDLK_MINUS; break;
                case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: tecla=SDLK_EQUALS; break;
                case SDL_CONTROLLER_BUTTON_BACK: tecla=SDLK_r; break;
                case SDL_CONTROLLER_BUTTON_START: tecla=SDLK_TAB; break;
                case SDL_CONTROLLER_BUTTON_GUIDE: if(ui_quick_menu_is_open()) tecla=SDLK_TAB; break;
                default: break;
                }
            } else if(event.type==SDL_CONTROLLERAXISMOTION &&
                     (em_menu || ui_quick_menu_is_open()) &&
                     (event.caxis.axis==SDL_CONTROLLER_AXIS_LEFTX || event.caxis.axis==SDL_CONTROLLER_AXIS_LEFTY)) {
                if(SDL_GetTicks()-repeticao_analogica<170) continue;
                if(event.caxis.value>22000)
                    tecla=event.caxis.axis==SDL_CONTROLLER_AXIS_LEFTX?SDLK_RIGHT:SDLK_DOWN;
                else if(event.caxis.value< -22000)
                    tecla=event.caxis.axis==SDL_CONTROLLER_AXIS_LEFTX?SDLK_LEFT:SDLK_UP;
                if(tecla!=SDLK_UNKNOWN) repeticao_analogica=SDL_GetTicks();
            }
            if(tecla==SDLK_UNKNOWN) continue;
            if(repetir && tecla!=SDLK_LEFT && tecla!=SDLK_RIGHT &&
               tecla!=SDLK_UP && tecla!=SDLK_DOWN) continue;

            if(em_menu && tecla==SDLK_DELETE && game_session_state()==GAME_SESSION_PAUSED) {
                dialog_switch=false;
                fechar_jogo_suspenso();
                continue;
            }
            if(em_menu && dialog_switch) {
                if(tecla==SDLK_ESCAPE || tecla==SDLK_BACKSPACE) {
                    dialog_switch=false;
                    ui_menu_aviso("Cancelado; jogo segue suspenso");
                } else if(tecla==SDLK_LEFT) dialog_yes=false;
                else if(tecla==SDLK_RIGHT) dialog_yes=true;
                else if(tecla==SDLK_RETURN || tecla==SDLK_KP_ENTER || tecla==SDLK_x)
                    confirmar_dialogo();
                continue;
            }
            if (em_menu) {
                MenuAcao acao = ui_menu_tecla(tecla, mod);

                if (acao == MENU_ACAO_INICIAR_JOGO) iniciar_jogo_atual();
                else if (acao == MENU_ACAO_SAIR) rodando = false;
            } else if(ui_quick_menu_is_open()) {
                if(tecla==SDLK_TAB) {
                    ui_quick_menu_close();
                    receber_acao_rapida(UI_QUICK_RESUME);
                } else {
                    receber_acao_rapida(ui_quick_menu_key(tecla));
                }
            } else if(tecla==SDLK_TAB) {
                abrir_menu_rapido();
            } else if(tecla==SDLK_F5 || tecla==SDLK_F6 || tecla==SDLK_F8) {
                if(repetir) continue; /* atalhos so por novo toque */
                unsigned slot=game_session_state_slot();
                char mensagem[192];
                if(tecla==SDLK_F6) {
                    slot=game_session_next_state_slot();
                    snprintf(mensagem,sizeof(mensagem),"Fofita | Savestate slot %u/3 selecionado",slot);
                } else {
                    StateIOResult result=tecla==SDLK_F5
                        ? game_session_save_state() : game_session_load_state();
                    /* F5 e Menu Rapido compartilham a mesma miniatura do slot.
                       Falha na imagem nao invalida o savestate gravado. */
                    if(result==STATE_IO_OK && tecla==SDLK_F5)
                        state_thumbnail_capture(slot);
                    if(result==STATE_IO_OK && tecla==SDLK_F8) {
                        limpar_audio(); /* remove audio anterior ao estado restaurado */
                        input_latch_reset();
                    }
                    snprintf(mensagem,sizeof(mensagem),
                             "Fofita | Slot %u: %s - %s",slot,
                             tecla==SDLK_F5?"salvar":"carregar",
                             state_io_description(result));
                    printf("Savestate: slot %u, %s: %s\n",slot,
                           tecla==SDLK_F5?"salvar":"carregar",
                           state_io_description(result));
                }
                aviso_savestate(mensagem);
            } else if (tecla == SDLK_SPACE || tecla == SDLK_ESCAPE) {
                voltar_ao_menu();
            }
        }

        if(titulo_estado_ate && (Sint32)(SDL_GetTicks()-titulo_estado_ate)>=0) {
            titulo_estado_ate=0;
            SDL_SetWindowTitle(window,em_menu?"Fofita":titulo_janela_jogo());
        }

        bool playing=game_session_state()==GAME_SESSION_PLAYING && !em_menu;
        double fps=playing?core_frame_rate():60.0;
        double now=(double)SDL_GetPerformanceCounter()/clock_hz;
        if(!playing || fps!=previous_fps || deadline==0.0)
            deadline=now;
        previous_fps=playing?fps:0.0;
        int frames=playing?frame_clock_devidos(now,&deadline,fps):0;
        if(!playing) deadline=now+1.0/60.0;
        if (em_menu && controle && direcao_dpad &&
            SDL_GetTicks()>=repetir_dpad_em) {
            SDL_GameControllerButton botao=direcao_dpad<0
                ? SDL_CONTROLLER_BUTTON_DPAD_LEFT : SDL_CONTROLLER_BUTTON_DPAD_RIGHT;
            if (SDL_GameControllerGetButton(controle,botao)) {
                ui_menu_tecla(direcao_dpad<0?SDLK_LEFT:SDLK_RIGHT,0);
                repetir_dpad_em=SDL_GetTicks()+120;
            } else direcao_dpad=0;
        }

        if (!rodando) break;

        /* O fundo preto tambem preenche as barras do video em letterbox. */
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        if (em_menu) {
            ui_menu_desenhar();
            desenhar_dialogo_dashboard();
        } else {
            for(int i=0;i<frames;++i) game_session_run_frame();
            game_video_desenhar(active_console ? active_console->id : NULL);
            ui_quick_menu_draw(renderer);
        }

        SDL_RenderPresent(renderer);
        now=(double)SDL_GetPerformanceCounter()/clock_hz;
        while(deadline>now) {
            double ms=(deadline-now)*1000.0;
            if(ms>=2.0) SDL_Delay((Uint32)(ms-1.0));
            else SDL_Delay(0);
            now=(double)SDL_GetPerformanceCounter()/clock_hz;
        }
    }

    SDL_free(profile_root);
    if (controle) SDL_GameControllerClose(controle);
    game_session_stop();
    ui_menu_fechar();
    fechar_carousel();
    fechar_video_audio();
    single_instance_leave();
    return 0;
}
