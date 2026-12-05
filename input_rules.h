#ifndef FOFITA_INPUT_RULES_H
#define FOFITA_INPUT_RULES_H

#include <stdbool.h>
#include <SDL2/SDL.h>

/* D-pad virtual gerado pelo stick esquerdo, com deadzone contra drift.
   Todas as direcoes em jogos continuam disponiveis pelo D-pad fisico. */
#define FOFITA_STICK_DEADZONE 16000
bool input_stick_direction(Sint16 axis, bool positive);
bool input_n64_cbutton(unsigned id, Sint16 x, Sint16 y);
bool input_pointer_axis(int pixel, int origin, int extent, Sint16 *out);
/* Deadzone independente do D-pad virtual; preserva alcance int16 completo. */
#define FOFITA_ANALOG_DEADZONE 4096
Sint16 input_analog_axis(Sint16 axis);
Sint16 input_keyboard_analog(bool negative,bool positive,Sint16 physical);

/* B e um botao do JOGO, nao atalho do dashboard. Sair usando Back+Start.
   O teclado preserva ESC/Espaco como atalhos de retorno. */
bool input_gamepad_exit_combo(bool in_game,
                              SDL_GameControllerButton just_pressed,
                              bool start_held, bool back_held);

/* Guide ja e reservado pelo remapeamento; Y pertence ao jogo. */
bool input_gamepad_quick_menu(bool in_game, SDL_GameControllerButton button);

/* Navegacao em grade de layouts anunciados (bits 0..7), -1 se vazia. */
int input_layout_grid_move(unsigned mask,int current,SDL_Keycode key);

#endif
