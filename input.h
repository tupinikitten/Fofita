#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>
#include <stdbool.h>
void input_set_n64_profile(bool enabled);
void input_set_ds_profile(bool enabled);

void retro_input_poll_cb(void);
int16_t retro_input_state_cb(unsigned port, unsigned device, unsigned index, unsigned id);

int16_t input_joypad(unsigned id);
#endif