#ifndef FOFITA_GAME_FAVORITES_H
#define FOFITA_GAME_FAVORITES_H

#include <stdbool.h>

/* A lista usa os caminhos relativos das ROMs e pertence à biblioteca local. */
bool game_favorites_load(const char *file);
void game_favorites_close(void);
bool game_favorites_contains(const char *rom);
bool game_favorites_toggle(const char *rom);

#endif
