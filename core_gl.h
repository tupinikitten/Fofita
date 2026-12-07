#ifndef FOFITA_CORE_GL_H
#define FOFITA_CORE_GL_H

#include <SDL2/SDL.h>
#include "libretro.h"

typedef struct {
    SDL_Window *window;
    SDL_GLContext context;
    bool switched;
} CoreGLCurrent;

bool core_gl_request(struct retro_hw_render_callback *callback);
bool core_gl_enter(CoreGLCurrent *previous);
void core_gl_leave(const CoreGLCurrent *previous);
bool core_gl_prepare(const struct retro_game_geometry *geometry);
bool core_gl_fits(const struct retro_game_geometry *geometry);
void core_gl_capture(unsigned width, unsigned height);
void core_gl_present(void);
void core_gl_close(void);

#endif
