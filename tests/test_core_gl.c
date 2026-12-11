#define SDL_MAIN_HANDLED
#include "../core_gl.h"
#include "../video_audio.h"
#include <SDL2/SDL_opengl.h>
#include <stdlib.h>
#include <stdio.h>

/* Nao usar assert() no Windows: a CRT pode abrir uma caixa de dialogo
   invisivel no runner e bloquear a CI ate o timeout. Erro continua fatal. */
#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FALHOU test_core_gl:%d: %s (SDL: %s)\n", \
                __LINE__, #cond, SDL_GetError()); \
        fflush(stderr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static void etapa(const char *nome) {
    fprintf(stderr, "test_core_gl: %s\n", nome);
    fflush(stderr);
}

static struct retro_hw_render_callback callback;
static unsigned resets, destroys, frames;
int formato_de_cor = SDL_PIXELFORMAT_RGB555;

void retro_video_refresh_cb(const void *data, unsigned width, unsigned height, size_t pitch) {
    const unsigned char *bytes = data;
    CHECK(formato_de_cor == SDL_PIXELFORMAT_RGBA32);
    CHECK(width == 2 && height == 2 && pitch == 8);
    CHECK(bytes[0] == 0 && bytes[2] == 255);
    CHECK(bytes[pitch] == 255 && bytes[pitch + 2] == 0);
    ++frames;
}

static void context_reset(void) {
    CHECK(SDL_GL_GetCurrentContext());
    CHECK(callback.get_current_framebuffer());
    ++resets;
}

static void context_destroy(void) {
    CHECK(SDL_GL_GetCurrentContext());
    ++destroys;
}

int main(int argc, char **argv) {
    /* A sonda nao referencia funcoes GL estaticamente, por isso -lopengl32
       nao garante o carregamento do Mesa. No CI selecionar explicitamente
       a DLL ja preparada na copia de teste; o app continua usando o driver
       do usuario. */
    if (argc > 2) return 2;
    SDL_SetMainReady();
    etapa("inicializar SDL");
    CHECK(SDL_Init(SDL_INIT_VIDEO) == 0);
    if (argc == 2) {
        etapa("carregar biblioteca GL de teste");
        CHECK(SDL_GL_LoadLibrary(argv[1]) == 0);
    }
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
    CHECK(!core_gl_request(NULL));
    CHECK(!core_gl_request(&callback));
    callback.context_type = RETRO_HW_CONTEXT_OPENGL_CORE;
    SDL_GLContext previous = SDL_GL_GetCurrentContext();
    etapa("criar contexto GL 3.3");
    CHECK(core_gl_request(&callback));
    CHECK(SDL_GL_GetCurrentContext() == previous);

    struct retro_game_geometry geometry = {2, 2, 2, 2, 1.0f};
    struct retro_game_geometry too_large = {2, 2, 4097, 2, 1.0f};
    CHECK(!core_gl_prepare(&too_large));
    etapa("preparar framebuffer");
    CHECK(core_gl_prepare(&geometry));
    CHECK(resets == 1);
    CHECK(core_gl_fits(&geometry) && !core_gl_fits(&too_large));

    CoreGLCurrent current;
    CHECK(core_gl_enter(&current));
    void (APIENTRYP clear_color)(GLfloat, GLfloat, GLfloat, GLfloat) =
        (void (APIENTRYP)(GLfloat, GLfloat, GLfloat, GLfloat))callback.get_proc_address("glClearColor");
    void (APIENTRYP clear)(GLbitfield) =
        (void (APIENTRYP)(GLbitfield))callback.get_proc_address("glClear");
    void (APIENTRYP enable)(GLenum) =
        (void (APIENTRYP)(GLenum))callback.get_proc_address("glEnable");
    void (APIENTRYP scissor)(GLint, GLint, GLsizei, GLsizei) =
        (void (APIENTRYP)(GLint, GLint, GLsizei, GLsizei))callback.get_proc_address("glScissor");
    const GLubyte *(APIENTRYP get_string)(GLenum) =
        (const GLubyte *(APIENTRYP)(GLenum))callback.get_proc_address("glGetString");
    CHECK(clear_color && clear && enable && scissor && get_string);
    const GLubyte *version=get_string(GL_VERSION);
    CHECK(version != NULL);
    fprintf(stderr, "test_core_gl: OpenGL %s\n", (const char *)version);
    etapa("desenhar e capturar");
    clear_color(1.0f, 0.0f, 0.0f, 1.0f);
    clear(GL_COLOR_BUFFER_BIT);
    enable(GL_SCISSOR_TEST);
    scissor(0, 1, 2, 1);
    clear_color(0.0f, 0.0f, 1.0f, 1.0f);
    clear(GL_COLOR_BUFFER_BIT);

    core_gl_capture(3, 2);
    core_gl_leave(&current);
    core_gl_present();
    CHECK(!frames);
    CHECK(core_gl_enter(&current));
    core_gl_capture(2, 2);
    core_gl_leave(&current);
    core_gl_present();
    CHECK(frames == 1 && formato_de_cor == SDL_PIXELFORMAT_RGB555);
    CHECK(SDL_GL_GetCurrentContext() == previous);
    etapa("liberar contexto");
    core_gl_close();
    core_gl_close();
    CHECK(destroys == 1);
    if (argc == 2) SDL_GL_UnloadLibrary();
    SDL_Quit();
    puts("Libretro OpenGL framebuffer, readback and cleanup OK");
    return 0;
}
