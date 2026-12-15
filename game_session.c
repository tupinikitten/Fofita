#include "game_session.h"
#include <string.h>

static GameSessionState estado = GAME_SESSION_MENU;
static GameSessionError erro = GAME_SESSION_OK;
static CoreCapabilities recursos;
/* Somente uma sessao que inicializou o core com sucesso e dona dele. */
static bool core_ativo = false;
static unsigned state_slot=1;
#define SESSION_PATH_CAP 2048
static char sessao_core[SESSION_PATH_CAP];
static char sessao_jogo[SESSION_PATH_CAP];

/* Estados e capacidades sao exclusivos da sessao atualmente aberta.
   Nao sao gravados em configuracao, nem atualizados pela interface. */
GameSessionState game_session_state(void) { return estado; }
GameSessionError game_session_last_error(void) { return erro; }
const char *game_session_rom(void) {
    return estado==GAME_SESSION_PLAYING || estado==GAME_SESSION_PAUSED ? sessao_jogo : NULL;
}
bool game_session_matches(const char *core_path, const char *game_path) {
    return game_session_rom() && core_path && game_path &&
           strcmp(sessao_core,core_path)==0 &&
           strcmp(sessao_jogo,game_path)==0;
}
const CoreCapabilities *game_session_capabilities(void) { return &recursos; }
unsigned game_session_state_slot(void) { return state_slot; }
unsigned game_session_next_state_slot(void) {
    if(estado!=GAME_SESSION_PLAYING && estado!=GAME_SESSION_PAUSED) return state_slot;
    state_slot=state_slot%FOFITA_STATE_SLOTS+1;
    return state_slot;
}
static bool slot_valido(unsigned slot) {
    return slot>=1 && slot<=FOFITA_STATE_SLOTS;
}
StateIOResult game_session_save_state_slot(unsigned slot) {
    if((estado!=GAME_SESSION_PLAYING && estado!=GAME_SESSION_PAUSED) || !slot_valido(slot))
        return STATE_IO_UNSUPPORTED;
    return core_save_state(slot);
}
StateIOResult game_session_load_state_slot(unsigned slot) {
    if((estado!=GAME_SESSION_PLAYING && estado!=GAME_SESSION_PAUSED) || !slot_valido(slot))
        return STATE_IO_UNSUPPORTED;
    return core_load_state(slot);
}
StateIOResult game_session_state_slot_status(unsigned slot) {
    if((estado!=GAME_SESSION_PLAYING && estado!=GAME_SESSION_PAUSED) || !slot_valido(slot))
        return STATE_IO_UNSUPPORTED;
    return core_state_slot_status(slot);
}
bool game_session_state_thumbnail_path(unsigned slot, char *out, size_t cap) {
    if((estado!=GAME_SESSION_PLAYING && estado!=GAME_SESSION_PAUSED) ||
       !slot_valido(slot)) return false;
    return core_state_thumbnail_path(slot,out,cap);
}
StateIOResult game_session_save_state(void) {
    return game_session_save_state_slot(state_slot);
}
StateIOResult game_session_load_state(void) {
    return game_session_load_state_slot(state_slot);
}

bool game_session_start(const char *core_path, const char *game_path) {
    if(estado==GAME_SESSION_STARTING || estado==GAME_SESSION_PLAYING ||
       estado==GAME_SESSION_PAUSED || estado==GAME_SESSION_STOPPING) {
        erro=GAME_SESSION_ERROR_BUSY;
        return false;
    }
    recursos=(CoreCapabilities){0};
    if(!core_path || !core_path[0] || !game_path || !game_path[0]) {
        erro=GAME_SESSION_ERROR_ARGUMENT;
        estado=GAME_SESSION_ERROR;
        return false;
    }

    if(strlen(core_path)>=sizeof(sessao_core) ||
       strlen(game_path)>=sizeof(sessao_jogo)) {
        erro=GAME_SESSION_ERROR_ARGUMENT;
        estado=GAME_SESSION_ERROR;
        return false;
    }
    estado=GAME_SESSION_STARTING;
    erro=GAME_SESSION_OK;
    state_slot=1;

    if(!init_core(core_path)) {
        close_core(); /* Libera qualquer inicializacao parcial do loader. */
        erro=GAME_SESSION_ERROR_CORE;
        estado=GAME_SESSION_ERROR;
        return false;
    }
    core_ativo=true;
    if(!load_game(game_path)) {
        close_core();
        core_ativo=false;
        erro=GAME_SESSION_ERROR_GAME;
        estado=GAME_SESSION_ERROR;
        return false;
    }

    /* Registrar a identidade so apos confirmar que a ROM foi carregada. */
    strcpy(sessao_core,core_path);
    strcpy(sessao_jogo,game_path);
    const CoreCapabilities *encontrados=core_get_capabilities();
    if(encontrados) recursos=*encontrados;
    estado=GAME_SESSION_PLAYING;
    return true;
}

bool game_session_set_paused(bool paused) {
    if(paused && estado==GAME_SESSION_PLAYING) {
        estado=GAME_SESSION_PAUSED;
        return true;
    }
    if(!paused && estado==GAME_SESSION_PAUSED) {
        estado=GAME_SESSION_PLAYING;
        return true;
    }
    return (paused && estado==GAME_SESSION_PAUSED) ||
           (!paused && estado==GAME_SESSION_PLAYING);
}

void game_session_run_frame(void) {
    if(estado==GAME_SESSION_PLAYING) run_core();
}

void game_session_stop(void) {
    if(estado==GAME_SESSION_MENU) return;
    estado=GAME_SESSION_STOPPING;
    if(core_ativo) close_core();
    core_ativo=false;
    recursos=(CoreCapabilities){0};
    erro=GAME_SESSION_OK;
    estado=GAME_SESSION_MENU;
    state_slot=1;
    sessao_core[0]='\0';
    sessao_jogo[0]='\0';
}
