#include "core_gl.h"
#include "video_audio.h"

#include <SDL2/SDL_opengl.h>
#include <stdlib.h>
#include <string.h>

enum { CORE_GL_MAX_DIMENSION = 4096 };

static SDL_Window *gl_window;
static SDL_GLContext gl_context;
static struct retro_hw_render_callback hw;
static bool reset_called;
static GLuint framebuffer;
static unsigned target_width, target_height;
static unsigned frame_width, frame_height;
static unsigned char *pixels;

static PFNGLBINDFRAMEBUFFERPROC bind_framebuffer;
static PFNGLBINDBUFFERPROC bind_buffer;
static void (APIENTRYP get_integer)(GLenum, GLint *);
static void (APIENTRYP read_buffer)(GLenum);
static void (APIENTRYP pixel_store)(GLenum, GLint);
static void (APIENTRYP read_pixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);

static uintptr_t current_framebuffer(void) {
    return framebuffer;
}

static retro_proc_address_t get_proc_address(const char *name) {
    return (retro_proc_address_t)SDL_GL_GetProcAddress(name);
}

bool core_gl_enter(CoreGLCurrent *previous) {
    *previous = (CoreGLCurrent){0};
    if (!gl_context) return true;
    previous->window = SDL_GL_GetCurrentWindow();
    previous->context = SDL_GL_GetCurrentContext();
    if (previous->context == gl_context) return true;
    previous->switched = SDL_GL_MakeCurrent(gl_window, gl_context) == 0;
    return previous->switched;
}

void core_gl_leave(const CoreGLCurrent *previous) {
    if (previous->switched)
        SDL_GL_MakeCurrent(previous->window, previous->context);
}

bool core_gl_request(struct retro_hw_render_callback *callback) {
    if (!callback || gl_context || !callback->context_reset) return false;
    const bool core_profile = callback->context_type == RETRO_HW_CONTEXT_OPENGL_CORE;
    if (!core_profile && callback->context_type != RETRO_HW_CONTEXT_OPENGL)
        return false;

    const unsigned major = core_profile ? callback->version_major : 3;
    const unsigned minor = core_profile ? callback->version_minor : 3;
    if (major < 3 || major > 4 || minor > 6) return false;

    SDL_Window *previous_window = SDL_GL_GetCurrentWindow();
    SDL_GLContext previous_context = SDL_GL_GetCurrentContext();
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, core_profile ?
                        SDL_GL_CONTEXT_PROFILE_CORE : SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, (int)major);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, (int)minor);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,
                        callback->debug_context ? SDL_GL_CONTEXT_DEBUG_FLAG : 0);
    gl_window = SDL_CreateWindow("Fofita Libretro OpenGL", SDL_WINDOWPOS_UNDEFINED,
                                SDL_WINDOWPOS_UNDEFINED, 1, 1,
                                SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL);
    if (gl_window) gl_context = SDL_GL_CreateContext(gl_window);
    SDL_GL_ResetAttributes();
    if (!gl_context) {
        if (gl_window) SDL_DestroyWindow(gl_window);
        gl_window = NULL;
        return false;
    }

    if (SDL_GL_MakeCurrent(previous_window, previous_context) != 0) {
        core_gl_close();
        return false;
    }
    callback->get_current_framebuffer = current_framebuffer;
    callback->get_proc_address = get_proc_address;
    hw = *callback;
    return true;
}

static bool create_target(unsigned width, unsigned height) {
    PFNGLGENFRAMEBUFFERSPROC gen_framebuffers =
        (PFNGLGENFRAMEBUFFERSPROC)get_proc_address("glGenFramebuffers");
    PFNGLGENRENDERBUFFERSPROC gen_renderbuffers =
        (PFNGLGENRENDERBUFFERSPROC)get_proc_address("glGenRenderbuffers");
    PFNGLBINDRENDERBUFFERPROC bind_renderbuffer =
        (PFNGLBINDRENDERBUFFERPROC)get_proc_address("glBindRenderbuffer");
    PFNGLRENDERBUFFERSTORAGEPROC storage =
        (PFNGLRENDERBUFFERSTORAGEPROC)get_proc_address("glRenderbufferStorage");
    PFNGLFRAMEBUFFERRENDERBUFFERPROC attach =
        (PFNGLFRAMEBUFFERRENDERBUFFERPROC)get_proc_address("glFramebufferRenderbuffer");
    PFNGLCHECKFRAMEBUFFERSTATUSPROC status =
        (PFNGLCHECKFRAMEBUFFERSTATUSPROC)get_proc_address("glCheckFramebufferStatus");
    bind_framebuffer = (PFNGLBINDFRAMEBUFFERPROC)get_proc_address("glBindFramebuffer");
    bind_buffer = (PFNGLBINDBUFFERPROC)get_proc_address("glBindBuffer");
    get_integer = (void (APIENTRYP)(GLenum, GLint *))get_proc_address("glGetIntegerv");
    read_buffer = (void (APIENTRYP)(GLenum))get_proc_address("glReadBuffer");
    pixel_store = (void (APIENTRYP)(GLenum, GLint))get_proc_address("glPixelStorei");
    read_pixels = (void (APIENTRYP)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *))
        get_proc_address("glReadPixels");
    if (!gen_framebuffers || !gen_renderbuffers || !bind_renderbuffer || !storage ||
        !attach || !status || !bind_framebuffer || !bind_buffer ||
        !get_integer || !read_buffer || !pixel_store || !read_pixels)
        return false;

    GLint max_size = 0;
    get_integer(GL_MAX_RENDERBUFFER_SIZE, &max_size);
    if (max_size < (GLint)width || max_size < (GLint)height) return false;

    GLuint color = 0;
    gen_framebuffers(1, &framebuffer);
    gen_renderbuffers(1, &color);
    if (!framebuffer || !color) return false;
    bind_framebuffer(GL_FRAMEBUFFER, framebuffer);
    bind_renderbuffer(GL_RENDERBUFFER, color);
    storage(GL_RENDERBUFFER, GL_RGBA8, (GLsizei)width, (GLsizei)height);
    attach(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, color);
    if (hw.depth) {
        GLuint depth = 0;
        gen_renderbuffers(1, &depth);
        if (!depth) return false;
        bind_renderbuffer(GL_RENDERBUFFER, depth);
        storage(GL_RENDERBUFFER, hw.stencil ? GL_DEPTH24_STENCIL8 : GL_DEPTH_COMPONENT24,
                (GLsizei)width, (GLsizei)height);
        attach(GL_FRAMEBUFFER, hw.stencil ? GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT,
               GL_RENDERBUFFER, depth);
    }
    return status(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

bool core_gl_prepare(const struct retro_game_geometry *geometry) {
    if (!gl_context) return true;
    if (!geometry || framebuffer) return false;
    const unsigned width = geometry->max_width;
    const unsigned height = geometry->max_height;
    if (!width || !height || width < geometry->base_width || height < geometry->base_height ||
        width > CORE_GL_MAX_DIMENSION || height > CORE_GL_MAX_DIMENSION)
        return false;

    CoreGLCurrent previous;
    if (!core_gl_enter(&previous)) return false;
    bool ready = create_target(width, height);
    if (ready) {
        pixels = malloc(((size_t)height + 1) * width * 4);
        ready = pixels != NULL;
    }
    if (ready) {
        target_width = width;
        target_height = height;
        reset_called = true;
        hw.context_reset();
    }
    core_gl_leave(&previous);
    return ready;
}

bool core_gl_fits(const struct retro_game_geometry *geometry) {
    return !reset_called ||
        (geometry->base_width <= target_width && geometry->base_height <= target_height &&
         geometry->max_width <= target_width && geometry->max_height <= target_height);
}

void core_gl_capture(unsigned width, unsigned height) {
    if (!reset_called || SDL_GL_GetCurrentContext() != gl_context ||
        !width || !height || width > target_width || height > target_height)
        return;

    GLint old_fbo, old_pbo, old_read_buffer;
    const GLenum pack_names[] = {GL_PACK_ALIGNMENT, GL_PACK_ROW_LENGTH,
                                 GL_PACK_SKIP_PIXELS, GL_PACK_SKIP_ROWS};
    GLint saved_pack[sizeof(pack_names) / sizeof(pack_names[0])];
    get_integer(GL_READ_FRAMEBUFFER_BINDING, &old_fbo);
    get_integer(GL_PIXEL_PACK_BUFFER_BINDING, &old_pbo);
    bind_framebuffer(GL_READ_FRAMEBUFFER, framebuffer);
    get_integer(GL_READ_BUFFER, &old_read_buffer);
    read_buffer(GL_COLOR_ATTACHMENT0);
    bind_buffer(GL_PIXEL_PACK_BUFFER, 0);
    for (size_t i = 0; i < sizeof(pack_names) / sizeof(pack_names[0]); ++i) {
        get_integer(pack_names[i], &saved_pack[i]);
        pixel_store(pack_names[i], i == 0 ? 1 : 0);
    }
    read_pixels(0, 0, (GLsizei)width, (GLsizei)height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    for (size_t i = 0; i < sizeof(pack_names) / sizeof(pack_names[0]); ++i)
        pixel_store(pack_names[i], saved_pack[i]);
    read_buffer((GLenum)old_read_buffer);
    bind_buffer(GL_PIXEL_PACK_BUFFER, (GLuint)old_pbo);
    bind_framebuffer(GL_READ_FRAMEBUFFER, (GLuint)old_fbo);
    frame_width = width;
    frame_height = height;
}

void core_gl_present(void) {
    if (!frame_width) return;
    const size_t pitch = (size_t)frame_width * 4;
    if (hw.bottom_left_origin) {
        unsigned char *scratch = pixels + (size_t)target_height * target_width * 4;
        for (unsigned y = 0; y < frame_height / 2; ++y) {
            unsigned char *top = pixels + y * pitch;
            unsigned char *bottom = pixels + (frame_height - 1 - y) * pitch;
            memcpy(scratch, top, pitch);
            memcpy(top, bottom, pitch);
            memcpy(bottom, scratch, pitch);
        }
    }
    const int saved_format = formato_de_cor;
    formato_de_cor = SDL_PIXELFORMAT_RGBA32;
    retro_video_refresh_cb(pixels, frame_width, frame_height, pitch);
    formato_de_cor = saved_format;
    frame_width = 0;
}

void core_gl_close(void) {
    if (!gl_context) return;
    CoreGLCurrent previous;
    if (core_gl_enter(&previous) && reset_called && hw.context_destroy)
        hw.context_destroy();
    core_gl_leave(&previous);
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(gl_window);
    free(pixels);
    pixels = NULL;
    gl_context = NULL;
    gl_window = NULL;
    reset_called = false;
    framebuffer = 0;
    frame_width = frame_height = 0;
    target_width = target_height = 0;
    hw = (struct retro_hw_render_callback){0};
}
