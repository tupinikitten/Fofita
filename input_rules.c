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
