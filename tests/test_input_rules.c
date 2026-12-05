#include <assert.h>
#include <stdio.h>
#include "../input_rules.h"
#include "../libretro.h"

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    assert(!input_stick_direction(0,true));
    assert(!input_stick_direction(0,false));
    assert(!input_stick_direction(15999,true));
    assert(!input_stick_direction(-15999,false));
    assert(input_stick_direction(16000,true));
    assert(input_stick_direction(-16000,false));
    assert(!input_stick_direction(-20000,true));
    assert(!input_stick_direction(20000,false));

    assert(input_analog_axis(0)==0);
    assert(input_analog_axis(4096)==0);
    assert(input_analog_axis(-4096)==0);
    assert(input_analog_axis(4097)>0);
    assert(input_analog_axis(-4097)<0);
    assert(input_analog_axis(32767)==32767);
    assert(input_analog_axis(-32768)==-32768);
    assert(input_analog_axis(16000)>0 && input_analog_axis(16000)<16000);
    assert(input_analog_axis(-16000)<0 && input_analog_axis(-16000)>-16000);

    assert(input_n64_cbutton(RETRO_DEVICE_ID_JOYPAD_X,0,-20000));
    assert(input_n64_cbutton(RETRO_DEVICE_ID_JOYPAD_A,0,20000));
    assert(input_n64_cbutton(RETRO_DEVICE_ID_JOYPAD_L,-20000,0));
    assert(input_n64_cbutton(RETRO_DEVICE_ID_JOYPAD_R,20000,0));
    assert(!input_n64_cbutton(RETRO_DEVICE_ID_JOYPAD_X,0,0));
    assert(!input_n64_cbutton(RETRO_DEVICE_ID_JOYPAD_B,32767,32767));

    Sint16 pos=0;
    assert(input_pointer_axis(100,100,257,&pos) && pos==-32767);
    assert(input_pointer_axis(228,100,257,&pos) && pos==0);
    assert(input_pointer_axis(356,100,257,&pos) && pos==32767);
    assert(!input_pointer_axis(99,100,257,&pos));
    assert(!input_pointer_axis(357,100,257,&pos));
    assert(!input_pointer_axis(100,100,1,&pos));
    assert(!input_pointer_axis(100,100,257,NULL));

    assert(input_gamepad_quick_menu(true,SDL_CONTROLLER_BUTTON_GUIDE));
    assert(!input_gamepad_quick_menu(false,SDL_CONTROLLER_BUTTON_GUIDE));
    assert(!input_gamepad_quick_menu(true,SDL_CONTROLLER_BUTTON_Y));
    assert(!input_gamepad_quick_menu(true,SDL_CONTROLLER_BUTTON_X));
    assert(!input_gamepad_quick_menu(true,SDL_CONTROLLER_BUTTON_START));

    /* B nunca fecha o jogo, mesmo quando os modificadores estao ativos. */
    assert(!input_gamepad_exit_combo(true,SDL_CONTROLLER_BUTTON_B,false,false));
    assert(!input_gamepad_exit_combo(true,SDL_CONTROLLER_BUTTON_B,true,true));
    assert(!input_gamepad_exit_combo(true,SDL_CONTROLLER_BUTTON_START,true,false));
    assert(!input_gamepad_exit_combo(true,SDL_CONTROLLER_BUTTON_BACK,false,true));
    assert(input_gamepad_exit_combo(true,SDL_CONTROLLER_BUTTON_START,true,true));
    assert(input_gamepad_exit_combo(true,SDL_CONTROLLER_BUTTON_BACK,true,true));
    assert(!input_gamepad_exit_combo(false,SDL_CONTROLLER_BUTTON_START,true,true));

    puts("B2.1: gamepad (B, Back+Start, analogico) OK");
    return 0;
}
