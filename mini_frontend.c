#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <SDL2/SDL.h>
#include "video_audio.h"
#include "game_session.h"
#include "input.h"
#include "input_rules.h"
#include "input_bindings.h"
#include "input_latch.h"
#include "console_registry.h"
#include "ui_carousel.h"
#include "ui_menu.h"

/* true enquanto o menu esta na tela; input.c usa isto para nao repassar teclas ao jogo. */
bool em_menu = true;
/* Feedback provisório na barra de titulo, sem alterar o dashboard. */
static Uint32 titulo_estado_ate=0;
/* Exclusivo do Dashboard: duas confirmacoes para fechar jogo suspenso. */
static Uint32 confirmar_fechamento_ate=0;
static void aviso_savestate(const char *texto) {
    SDL_SetWindowTitle(window,texto);
    titulo_estado_ate=SDL_GetTicks()+2600u;
}

/*
 * Desenha o frame do Libretro sem alterar sua proporcao.
 * Em telas mais largas/altas que o jogo, centraliza a imagem e deixa
 * barras pretas nas areas restantes (letterbox/pillarbox).
 */
static void desenhar_jogo_com_proporcao(void) {
    if (!textura_jogo) return;

    int janela_w = 0, janela_h = 0;
    int jogo_w = 0, jogo_h = 0;
    SDL_GetRendererOutputSize(renderer, &janela_w, &janela_h);
    SDL_QueryTexture(textura_jogo, NULL, NULL, &jogo_w, &jogo_h);

    if (janela_w <= 0 || janela_h <= 0 || jogo_w <= 0 || jogo_h <= 0)
        return;

    float proporcao = proporcao_video > 0.0f
        ? proporcao_video
        : (float)jogo_w / (float)jogo_h;
    int destino_w = janela_w;
    int destino_h = (int)(destino_w / proporcao + 0.5f);

    if (destino_h > janela_h) {
        destino_h = janela_h;
        destino_w = (int)(destino_h * proporcao + 0.5f);
    }
    SDL_Rect destino = {
        (janela_w - destino_w) / 2,
        (janela_h - destino_h) / 2,
        destino_w,
        destino_h
    };

    SDL_RenderCopy(renderer, textura_jogo, NULL, &destino);
}

/* Carrega o nucleo do console selecionado e a ROM em foco. */
static bool iniciar_jogo_atual(void) {
    const ConsoleConfig *console = ui_menu_console_atual();
    const char *rom = obter_caminho_jogo_atual();

    if (!console || !console->caminho_core || !rom) {
        ui_menu_aviso("Nenhum jogo para iniciar");
        return false;
    }

    /* O mesmo cartucho volta para a mesma instancia do core: nao
       recarregar a ROM, nem aplicar SRAM/savestate implicitamente. */
    if(game_session_state()==GAME_SESSION_PAUSED) {
        if(!game_session_matches(console->caminho_core,rom)) {
            ui_menu_aviso("Ha jogo em pausa. Use Delete/Y para fechar antes.");
            return false;
        }
        if(!game_session_set_paused(false)) {
            ui_menu_aviso("Nao foi possivel retomar a partida");
            return false;
        }
        configurar_video_jogo();
        limpar_audio();
        pausar_audio(false);
        input_latch_reset();
        confirmar_fechamento_ate=0;
        em_menu=false;
        SDL_SetWindowTitle(window,"Fofita");
        return true;
    }

    proporcao_video = 0.0f;
    if (!game_session_start(console->caminho_core,rom)) {
        if(game_session_last_error()==GAME_SESSION_ERROR_CORE)
            ui_menu_aviso("Falha ao carregar o nucleo do console");
        else
            ui_menu_aviso("Falha ao abrir a ROM");
        return false;
    }

    descartar_textura_jogo();
    limpar_audio();
    pausar_audio(false);
    configurar_video_jogo();
    input_latch_reset();
    em_menu = false;
    return true;
}

/* Volta ao Dashboard com a instancia do core e ROM ainda em memoria.
   Somente a acao explicita de fechar libera o jogo. */
static void voltar_ao_menu(void) {
    if(!game_session_set_paused(true)) return;
    limpar_audio();
    pausar_audio(true);
    configurar_video_menu();
    input_latch_reset();
    em_menu=true;
    confirmar_fechamento_ate=0;
    ui_menu_focar_carrossel();
    ui_menu_aviso("Jogo em pausa: Enter/A retoma; Delete/Y fecha");
    SDL_SetWindowTitle(window,"Fofita | Jogo em pausa");
    titulo_estado_ate=0;
}

/* Fechamento real: close_core preserva o comportamento de checkpoint SRAM.
   Nenhum slot de savestate e apagado. */
static void fechar_jogo_suspenso(void) {
    if(game_session_state()!=GAME_SESSION_PAUSED) return;
    game_session_stop();
    limpar_audio();
    pausar_audio(false);
    descartar_textura_jogo();
    proporcao_video=0.0f;
    input_latch_reset();
    confirmar_fechamento_ate=0;
    SDL_SetWindowTitle(window,"Fofita");
    ui_menu_aviso("Jogo fechado; estados salvos preservados");
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    if (!init_video_audio()) return 1;

    input_bindings_initialize(); /* Carrega preferencia antes do primeiro jogo. */
    init_carousel();

    if (!ui_menu_init()) {
        fechar_carousel();
        fechar_video_audio();
        return 1;
    }

    bool rodando = true;
    Uint32 iniciar_apos = 0;
    SDL_Event event;
    SDL_GameController *controle = NULL;
    Uint32 repeticao_analogica = 0;
    if(SDL_NumJoysticks()>0 && SDL_IsGameController(0))
        controle=SDL_GameControllerOpen(0);
    ui_menu_controle_conectado(controle!=NULL);

    while (rodando) {
        while (SDL_PollEvent(&event)) {
            if(!em_menu) input_latch_event(&event);
            /* A captura de botao deve receber o evento BRUTO: nao traduzir
               gamepad em Enter/Esc enquanto Configuracoes espera uma entrada. */
            if(em_menu && ui_menu_capturar_remapeamento(&event)) continue;
            if (event.type == SDL_QUIT) {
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
                continue;
            }
            if(event.type==SDL_MOUSEWHEEL) {
                if(em_menu) ui_menu_rolagem(event.wheel.y);
                continue;
            }
            if(event.type==SDL_MOUSEBUTTONDOWN && event.button.button==SDL_BUTTON_LEFT) {
                if(em_menu) {
                    /* Com logical size, mouse chega em pixels da janela.
                       Converter antes da deteccao dos botoes do dashboard. */
                    float lx=0.0f,ly=0.0f;
                    SDL_RenderWindowToLogical(renderer,event.button.x,event.button.y,&lx,&ly);
                    MenuAcao a=ui_menu_clique((int)lx,(int)ly);
                    if(a==MENU_ACAO_INICIAR_JOGO) {
                        ui_menu_animar_slot();
                        iniciar_apos=SDL_GetTicks()+380;
                    }
                }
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
                if(!em_menu) {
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
                switch(event.cbutton.button) {
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT: tecla=SDLK_LEFT; break;
                case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: tecla=SDLK_RIGHT; break;
                case SDL_CONTROLLER_BUTTON_DPAD_UP: tecla=SDLK_UP; break;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN: tecla=SDLK_DOWN; break;
                case SDL_CONTROLLER_BUTTON_A: tecla=SDLK_RETURN; break;
                case SDL_CONTROLLER_BUTTON_B: tecla=SDLK_ESCAPE; break;
                case SDL_CONTROLLER_BUTTON_START: tecla=SDLK_TAB; break;
                case SDL_CONTROLLER_BUTTON_Y: tecla=SDLK_DELETE; break;
                default: break;
                }
            } else if(event.type==SDL_CONTROLLERAXISMOTION && em_menu &&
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

            if (em_menu) {
                /* Duplo Delete/Y confirma fechar o jogo em pausa.
                   Esc/B cancela; nenhum outro jogo substitui a sessao. */
                if(confirmar_fechamento_ate &&
                   (Sint32)(SDL_GetTicks()-confirmar_fechamento_ate)>=0)
                    confirmar_fechamento_ate=0;
                if(tecla==SDLK_ESCAPE && confirmar_fechamento_ate) {
                    confirmar_fechamento_ate=0;
                    ui_menu_aviso("Fechamento cancelado; jogo permanece em pausa");
                    continue;
                }
                if(tecla==SDLK_DELETE && game_session_state()==GAME_SESSION_PAUSED) {
                    if(confirmar_fechamento_ate) {
                        fechar_jogo_suspenso();
                    } else {
                        confirmar_fechamento_ate=SDL_GetTicks()+6000u;
                        ui_menu_aviso("Fechar jogo? Delete/Y confirma; Esc/B cancela");
                    }
                    continue;
                }
                MenuAcao acao = ui_menu_tecla(tecla, mod);

                if (acao == MENU_ACAO_INICIAR_JOGO) {
                    ui_menu_animar_slot();
                    iniciar_apos=SDL_GetTicks()+380;
                }
                else if (acao == MENU_ACAO_SAIR) rodando = false;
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
            SDL_SetWindowTitle(window,"Fofita");
        }
        if (confirmar_fechamento_ate &&
            (Sint32)(SDL_GetTicks()-confirmar_fechamento_ate)>=0)
            confirmar_fechamento_ate=0;
        if (em_menu && iniciar_apos && SDL_GetTicks()>=iniciar_apos) {
            iniciar_apos=0;
            iniciar_jogo_atual();
        }

        /* O fundo preto tambem preenche as barras do video em letterbox. */
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        if (em_menu) {
            ui_menu_desenhar();
        } else {
            game_session_run_frame();
            desenhar_jogo_com_proporcao();
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    if (controle) SDL_GameControllerClose(controle);
    game_session_stop();
    ui_menu_fechar();
    fechar_carousel();
    fechar_video_audio();
    return 0;
}
