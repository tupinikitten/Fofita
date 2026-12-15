#include "../video_audio.h"
#include "../libretro.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>

extern SDL_AudioDeviceID dispositivo_audio;

static void expect_pixel(Uint32 pixel, const SDL_PixelFormat *format,
                         Uint8 red, Uint8 green, Uint8 blue) {
    Uint8 actual_red, actual_green, actual_blue;
    SDL_GetRGB(pixel, format, &actual_red, &actual_green, &actual_blue);
    assert(actual_red == red && actual_green == green && actual_blue == blue);
}

static void test_video(void) {
    SDL_Surface *screen = SDL_CreateRGBSurfaceWithFormat(0, 4, 4, 32, SDL_PIXELFORMAT_ARGB8888);
    assert(screen);
    renderer = SDL_CreateSoftwareRenderer(screen);
    assert(renderer);
    assert(!copiar_frame_jogo_atual());

    const Uint16 frame[] = {0xf800, 0x07e0, 0, 0x001f, 0xffff, 0};
    formato_de_cor = SDL_PIXELFORMAT_RGB565;
    retro_video_refresh_cb(frame, 2, 2, 6);
    SDL_Surface *snapshot = copiar_frame_jogo_atual();
    assert(snapshot && snapshot->w == 2 && snapshot->h == 2);
    expect_pixel(((Uint32 *)snapshot->pixels)[0], snapshot->format, 255, 0, 0);
    expect_pixel(((Uint32 *)((Uint8 *)snapshot->pixels + snapshot->pitch))[0],
                 snapshot->format, 0, 0, 255);
    SDL_FreeSurface(snapshot);

    SDL_Texture *old_texture = textura_jogo;
    retro_video_refresh_cb(NULL, 2, 2, 0);
    retro_video_refresh_cb(RETRO_HW_FRAME_BUFFER_VALID, 2, 2, 0);
    retro_video_refresh_cb(frame, 2, 2, 2);
    retro_video_refresh_cb(frame, UINT_MAX, 2, 6);
    assert(textura_jogo == old_texture);

    const Uint8 rgba[] = {
        0, 0, 255, 255, 0, 255, 0, 255,
        255, 0, 0, 255, 255, 255, 255, 255
    };
    formato_de_cor = SDL_PIXELFORMAT_RGBA32;
    retro_video_refresh_cb(rgba, 2, 2, 8);
    Uint32 texture_format = SDL_PIXELFORMAT_UNKNOWN;
    assert(SDL_QueryTexture(textura_jogo, &texture_format, NULL, NULL, NULL) == 0);
    assert(texture_format == SDL_PIXELFORMAT_RGBA32);
    assert(SDL_RenderCopy(renderer, textura_jogo, NULL, NULL) == 0);
    SDL_RenderPresent(renderer);
    expect_pixel(((Uint32 *)screen->pixels)[0], screen->format, 0, 0, 255);

    retro_video_refresh_cb(rgba, 2, 1, 8);
    SDL_Rect rect;
    assert(game_video_rect(&rect));
    assert(rect.x == 0 && rect.y == 1 && rect.w == 4 && rect.h == 2);
    descartar_textura_jogo();
    assert(!copiar_frame_jogo_atual() && !game_video_rect(&rect));
    SDL_DestroyRenderer(renderer);
    renderer = NULL;
    SDL_FreeSurface(screen);
}

static void test_audio(void) {
    static const int16_t samples[12001 * 2] = {1000, -1000};
    assert(!configurar_audio_core(7999));
    assert(!configurar_audio_core(FOFITA_AUDIO_CORE_MAX_HZ+1));
    assert(configurar_audio_core(48000));
    assert(SDL_GetAudioDeviceStatus(dispositivo_audio) == SDL_AUDIO_PAUSED);
    assert(retro_audio_sample_batch_cb(samples, 12) == 12);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 0);
    assert(retro_audio_sample_batch_cb(NULL, 12) == 0);
    assert(retro_audio_sample_batch_cb(samples, 192001) == 0);

    pausar_audio(false);
    /* Manter a fila estável durante as asserções de tamanho. */
    SDL_PauseAudioDevice(dispositivo_audio, 1);
    retro_audio_sample_cb(1000, -1000);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 4);
    assert(retro_audio_sample_batch_cb(samples, 11999) == 11999);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 48000);
    assert(retro_audio_sample_batch_cb(samples, 1) == 1);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 48000);
    limpar_audio();
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 0);
    assert(retro_audio_sample_batch_cb(samples, 12001) == 12001);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 0);

    assert(retro_audio_sample_batch_cb(samples, 1024) == 1024);
    pausar_audio(false);
    const Uint32 start = SDL_GetTicks();
    while (SDL_GetQueuedAudioSize(dispositivo_audio) && SDL_GetTicks() - start < 1500)
        SDL_Delay(5);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 0);
    pausar_audio(true);
    assert(configurar_audio_core(44100));
    assert(SDL_GetAudioDeviceStatus(dispositivo_audio) == SDL_AUDIO_PAUSED);
    assert(retro_audio_sample_batch_cb(samples, 1) == 1);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 0);
    assert(configurar_audio_core(32768));
    assert(audio_core_disponivel());
    pausar_audio(false);
    SDL_PauseAudioDevice(dispositivo_audio, 1);
    assert(retro_audio_sample_batch_cb(samples, 4096) == 4096);
    Uint32 converted=SDL_GetQueuedAudioSize(dispositivo_audio);
    assert(converted > 4096 * 4 && converted <= 24000);
    for(int i=0;i<8;++i)
        assert(retro_audio_sample_batch_cb(samples, 4096) == 4096);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) <= 48000);
    limpar_audio();
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 0);
    pausar_audio(true);
    assert(retro_audio_sample_batch_cb(samples, 4096) == 4096);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 0);

    assert(configurar_audio_core(2097152));
    assert(audio_core_disponivel());
    pausar_audio(false);
    SDL_PauseAudioDevice(dispositivo_audio, 1);
    for(int i=0;i<8;++i)
        assert(retro_audio_sample_batch_cb(samples, 8192) == 8192);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) > 0);
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) <= 48000);
    assert(!configurar_audio_core(0));
    assert(!audio_core_disponivel());
    assert(SDL_GetQueuedAudioSize(dispositivo_audio) == 0);
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    assert(SDL_setenv("SDL_AUDIODRIVER", "dummy", 1) == 0);
    assert(SDL_Init(SDL_INIT_AUDIO) == 0);
    test_video();
    test_audio();
    fechar_video_audio();
    puts("Libretro: quadro SDL, mudanca de formato/resolucao, fila de audio e pausa OK");
    return 0;
}
