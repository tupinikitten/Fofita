#define SDL_MAIN_HANDLED
#include "../core_gl.h"
#include "../video_audio.h"
#include <SDL2/SDL_opengl.h>
#include <assert.h>
#include <stdio.h>

static struct retro_hw_render_callback callback;
static unsigned resets, destroys, frames;
int formato_de_cor = SDL_PIXELFORMAT_RGB555;

void retro_video_refresh_cb(const void *data, unsigned width, unsigned height, size_t pitch) {
    const unsigned char *bytes = data;
    assert(formato_de_cor == SDL_PIXELFORMAT_RGBA32);
    assert(width == 2 && height == 2 && pitch == 8);
    assert(bytes[0] == 0 && bytes[2] == 255);
    assert(bytes[pitch] == 255 && bytes[pitch + 2] == 0);
    ++frames;
}

static void context_reset(void) {
    assert(SDL_GL_GetCurrentContext());
    assert(callback.get_current_framebuffer());
    ++resets;
}

static void context_destroy(void) {
    assert(SDL_GL_GetCurrentContext());
    ++destroys;
}

int main(void) {
    SDL_SetMainReady();
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    callback = (struct retro_hw_render_callback){
        .context_type = RETRO_HW_CONTEXT_VULKAN,
        .context_reset = context_reset,
        .context_destroy = context_destroy,
        .depth = true,
        .stencil = true,
        .bottom_left_origin = true,
        .version_major = 3,
        .version_minor = 3
    };
    assert(!core_gl_request(NULL));
    assert(!core_gl_request(&callback));
    callback.context_type = RETRO_HW_CONTEXT_OPENGL_CORE;
    SDL_GLContext previous = SDL_GL_GetCurrentContext();
    assert(core_gl_request(&callback));
    assert(SDL_GL_GetCurrentContext() == previous);

    struct retro_game_geometry geometry = {2, 2, 2, 2, 1.0f};
    struct retro_game_geometry too_large = {2, 2, 4097, 2, 1.0f};
    assert(!core_gl_prepare(&too_large));
    assert(core_gl_prepare(&geometry));
    assert(resets == 1);
    assert(core_gl_fits(&geometry) && !core_gl_fits(&too_large));

    CoreGLCurrent current;
    assert(core_gl_enter(&current));
    void (APIENTRYP clear_color)(GLfloat, GLfloat, GLfloat, GLfloat) =
        (void (APIENTRYP)(GLfloat, GLfloat, GLfloat, GLfloat))callback.get_proc_address("glClearColor");
    void (APIENTRYP clear)(GLbitfield) =
        (void (APIENTRYP)(GLbitfield))callback.get_proc_address("glClear");
    void (APIENTRYP enable)(GLenum) =
        (void (APIENTRYP)(GLenum))callback.get_proc_address("glEnable");
    void (APIENTRYP scissor)(GLint, GLint, GLsizei, GLsizei) =
        (void (APIENTRYP)(GLint, GLint, GLsizei, GLsizei))callback.get_proc_address("glScissor");
    assert(clear_color && clear && enable && scissor);
    clear_color(1.0f, 0.0f, 0.0f, 1.0f);
    clear(GL_COLOR_BUFFER_BIT);
    enable(GL_SCISSOR_TEST);
    scissor(0, 1, 2, 1);
    clear_color(0.0f, 0.0f, 1.0f, 1.0f);
    clear(GL_COLOR_BUFFER_BIT);

    core_gl_capture(3, 2);
    core_gl_leave(&current);
    core_gl_present();
    assert(!frames);
    assert(core_gl_enter(&current));
    core_gl_capture(2, 2);
    core_gl_leave(&current);
    core_gl_present();
    assert(frames == 1 && formato_de_cor == SDL_PIXELFORMAT_RGB555);
    assert(SDL_GL_GetCurrentContext() == previous);
    core_gl_close();
    core_gl_close();
    assert(destroys == 1);
    SDL_Quit();
    puts("Libretro OpenGL framebuffer, readback and cleanup OK");
    return 0;
}
