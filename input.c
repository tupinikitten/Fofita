#include "input.h"
#include <SDL2/SDL.h>
#include <stdbool.h>
#include "libretro.h"
#include "input_rules.h"
#include "input_bindings.h"
#include "input_latch.h"
#include "video_audio.h"

extern bool em_menu;
static bool n64_profile, ds_profile;
void input_set_ds_profile(bool enabled) { ds_profile=enabled; }
void input_set_n64_profile(bool enabled) { n64_profile=enabled; } 

void retro_input_poll_cb(void) {
    SDL_PumpEvents();
    /* Congela pulsos da fila SDL para o quadro inteiro, garantindo que
       um toque rapido nao seja perdido entre SDL_PollEvent e retro_run. */
    input_latch_begin_frame();
}

static SDL_GameController *first_gamepad(void) {
    SDL_GameController *pad=NULL;
    for(int j=0;j<SDL_NumJoysticks();++j) {
        if(SDL_IsGameController(j)) {
            pad=SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(j));
            if(pad) break;
        }
    }
    return pad;
}

static bool keyboard_action(InputBindAction action) {
    if(!window || SDL_GetKeyboardFocus()!=window) return false;
    const Uint8 *keyboard=SDL_GetKeyboardState(NULL);
    SDL_Scancode scancode=input_bindings_keyboard(action);
    if(scancode<=SDL_SCANCODE_UNKNOWN || scancode>=SDL_NUM_SCANCODES) return false;
    return (keyboard && keyboard[scancode]) || input_latch_key(scancode);
}

static int16_t input_joypad_mapped(unsigned id, bool n64) {
    /* O mesmo mapa e usado para qualquer core: NES, GB/GBC e futuros.
       O remapeamento nao interfere com foco/atalhos do dashboard. */
    static const unsigned ids[INPUT_BIND_COUNT]={
        RETRO_DEVICE_ID_JOYPAD_UP, RETRO_DEVICE_ID_JOYPAD_DOWN,
        RETRO_DEVICE_ID_JOYPAD_LEFT, RETRO_DEVICE_ID_JOYPAD_RIGHT,
        RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B,
        RETRO_DEVICE_ID_JOYPAD_START, RETRO_DEVICE_ID_JOYPAD_SELECT,
        RETRO_DEVICE_ID_JOYPAD_X, RETRO_DEVICE_ID_JOYPAD_Y,
        RETRO_DEVICE_ID_JOYPAD_L, RETRO_DEVICE_ID_JOYPAD_R
    };
    int action=-1;
    for(int a=0;a<INPUT_BIND_COUNT;++a)
        if(id==ids[a]) { action=a; break; }
    if(action<0) return 0;

    /* No N64 as setas do teclado representam o stick; o D-pad fisico
       continua independente. Nao enviar os mesmos eventos duas vezes. */
    if(!(n64 && action>=INPUT_BIND_UP && action<=INPUT_BIND_RIGHT) &&
       keyboard_action((InputBindAction)action)) return 1;

    SDL_GameController *pad=first_gamepad();
    if(!pad) return 0;
    SDL_GameControllerButton button=input_bindings_gamepad((InputBindAction)action);
    if(button!=SDL_CONTROLLER_BUTTON_INVALID &&
       (SDL_GameControllerGetButton(pad,button) ||
        input_latch_button(SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)),button)))
        return 1;

    if(n64) return 0; /* stick esquerdo nao duplica o D-pad */

    /* Analógico esquerdo permanece um segundo direcional, independente
       do botao fisico escolhido para UP/DOWN/LEFT/RIGHT. */
    Sint16 ax=SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTX);
    Sint16 ay=SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTY);
    switch(action) {
    case INPUT_BIND_UP: return input_stick_direction(ay,false);
    case INPUT_BIND_DOWN: return input_stick_direction(ay,true);
    case INPUT_BIND_LEFT: return input_stick_direction(ax,false);
    case INPUT_BIND_RIGHT: return input_stick_direction(ax,true);
    default: return 0;
    }
}

int16_t input_joypad(unsigned id) { return input_joypad_mapped(id,false); }

int16_t retro_input_state_cb(unsigned port, unsigned device, unsigned index, unsigned id) {
    if(em_menu || port!=0) return 0;
    if(device==RETRO_DEVICE_POINTER) {
        if(!ds_profile || index!=0 || !window || SDL_GetMouseFocus()!=window)
            return 0;
        SDL_Rect rect;
        int mx,my,ww=0,wh=0,rw=0,rh=0;
        Uint32 buttons=SDL_GetMouseState(&mx,&my);
        SDL_GetWindowSize(window,&ww,&wh);
        if(ww<=0 || wh<=0 || mx<0 || my<0 || mx>=ww || my>=wh ||
           !game_video_rect(&rect) ||
           SDL_GetRendererOutputSize(renderer,&rw,&rh)!=0 || rw<=0 || rh<=0) return 0;
        Sint16 x,y;
        if(!input_pointer_axis((int)((int64_t)mx*rw/ww),rect.x,rect.w,&x) ||
           !input_pointer_axis((int)((int64_t)my*rh/wh),rect.y,rect.h,&y)) return 0;
        switch(id) {
        case RETRO_DEVICE_ID_POINTER_X: return x;
        case RETRO_DEVICE_ID_POINTER_Y: return y;
        case RETRO_DEVICE_ID_POINTER_PRESSED: return (buttons & SDL_BUTTON_LMASK)!=0;
        default: return 0;
        }
    }
    if(device==RETRO_DEVICE_ANALOG) {
        if((index!=RETRO_DEVICE_INDEX_ANALOG_LEFT &&
            index!=RETRO_DEVICE_INDEX_ANALOG_RIGHT) ||
           (id!=RETRO_DEVICE_ID_ANALOG_X && id!=RETRO_DEVICE_ID_ANALOG_Y))
            return 0;
        SDL_GameController *pad=first_gamepad();
        SDL_GameControllerAxis axis;
        if(index==RETRO_DEVICE_INDEX_ANALOG_LEFT)
            axis=id==RETRO_DEVICE_ID_ANALOG_X?SDL_CONTROLLER_AXIS_LEFTX:SDL_CONTROLLER_AXIS_LEFTY;
        else
            axis=id==RETRO_DEVICE_ID_ANALOG_X?SDL_CONTROLLER_AXIS_RIGHTX:SDL_CONTROLLER_AXIS_RIGHTY;
        Sint16 physical=pad?input_analog_axis(SDL_GameControllerGetAxis(pad,axis)):0;
        if(n64_profile && index==RETRO_DEVICE_INDEX_ANALOG_LEFT) {
            bool horizontal=id==RETRO_DEVICE_ID_ANALOG_X;
            bool negative=keyboard_action(horizontal?INPUT_BIND_LEFT:INPUT_BIND_UP);
            bool positive=keyboard_action(horizontal?INPUT_BIND_RIGHT:INPUT_BIND_DOWN);
            return input_keyboard_analog(negative,positive,physical);
        }
        return physical;
    }
    if(device!=RETRO_DEVICE_JOYPAD || index!=0) return 0;

    if(n64_profile) {
        SDL_GameController *pad=first_gamepad();
        switch(id) {
        case RETRO_DEVICE_ID_JOYPAD_X:
        case RETRO_DEVICE_ID_JOYPAD_A:
        case RETRO_DEVICE_ID_JOYPAD_L:
        case RETRO_DEVICE_ID_JOYPAD_R:
            if(!pad) return 0;
            return input_n64_cbutton(id,
                SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_RIGHTX),
                SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_RIGHTY));
        case RETRO_DEVICE_ID_JOYPAD_L2:
            return pad && input_stick_direction(SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT),true);
        case RETRO_DEVICE_ID_JOYPAD_B: id=RETRO_DEVICE_ID_JOYPAD_A; break;
        case RETRO_DEVICE_ID_JOYPAD_Y: id=RETRO_DEVICE_ID_JOYPAD_B; break;
        case RETRO_DEVICE_ID_JOYPAD_SELECT: id=RETRO_DEVICE_ID_JOYPAD_L; break;
        case RETRO_DEVICE_ID_JOYPAD_R2: id=RETRO_DEVICE_ID_JOYPAD_R; break;
        default: break;
        }
    }

    return input_joypad_mapped(id,n64_profile);
}
