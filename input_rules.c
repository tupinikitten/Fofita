#include "input_rules.h"
#include "libretro.h"
#include <stdint.h>

Sint16 input_analog_axis(Sint16 axis) {
    int32_t value=axis;
    int32_t magnitude=value<0?-value:value;
    int32_t limit=value<0?32768:32767;
    if(magnitude<=FOFITA_ANALOG_DEADZONE) return 0;
    int32_t scaled=(magnitude-FOFITA_ANALOG_DEADZONE)*limit/(limit-FOFITA_ANALOG_DEADZONE);
    return (Sint16)(value<0?-scaled:scaled);
}

bool input_stick_direction(Sint16 axis, bool positive) {
    return positive ? axis >= FOFITA_STICK_DEADZONE
                    : axis <= -FOFITA_STICK_DEADZONE;
}

bool input_gamepad_exit_combo(bool in_game,
                              SDL_GameControllerButton just_pressed,
                              bool start_held, bool back_held) {
    if(!in_game || !start_held || !back_held) return false;
    return just_pressed == SDL_CONTROLLER_BUTTON_START ||
           just_pressed == SDL_CONTROLLER_BUTTON_BACK;
}

bool input_n64_cbutton(unsigned id, Sint16 x, Sint16 y) {
    switch(id) {
    case RETRO_DEVICE_ID_JOYPAD_X: return input_stick_direction(y,false);
    case RETRO_DEVICE_ID_JOYPAD_A: return input_stick_direction(y,true);
    case RETRO_DEVICE_ID_JOYPAD_L: return input_stick_direction(x,false);
    case RETRO_DEVICE_ID_JOYPAD_R: return input_stick_direction(x,true);
    default: return false;
    }
}

bool input_pointer_axis(int pixel, int origin, int extent, Sint16 *out) {
    if(!out || extent<2) return false;
    int64_t offset=(int64_t)pixel-origin;
    if(offset<0 || offset>=extent) return false;
    *out=(Sint16)(offset*65534/(extent-1)-32767);
    return true;
}

bool input_gamepad_quick_menu(bool in_game, SDL_GameControllerButton button) {
    return in_game && button==SDL_CONTROLLER_BUTTON_GUIDE;
}

/* Grade compacta de duas colunas: indices ausentes nao ocupam tiles. */
int input_layout_grid_move(unsigned mask,int current,SDL_Keycode key) {
    int items[8],count=0,pos=-1;
    for(int i=0;i<8;++i) if(mask&(1u<<i)) {
        if(i==current) pos=count;
        items[count++]=i;
    }
    if(!count) return -1;
    if(pos<0) return items[0];
    int next=pos;
    switch(key) {
    case SDLK_LEFT: next=(pos+count-1)%count; break;
    case SDLK_RIGHT: next=(pos+1)%count; break;
    case SDLK_UP:
        if(pos>=2) next=pos-2;
        else {
            next=pos;
            while(next+2<count) next+=2;
        }
        break;
    case SDLK_DOWN:
        next=pos+2<count?pos+2:pos%2;
        break;
    default: break;
    }
    return items[next];
}

/* Teclado digital em eixo nativo; teclas opostas neutralizam o eixo. */
Sint16 input_keyboard_analog(bool negative,bool positive,Sint16 physical) {
    if(negative && positive) return 0;
    if(negative) return -32768;
    if(positive) return 32767;
    return physical;
}
