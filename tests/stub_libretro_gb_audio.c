#include "../libretro.h"
#include <string.h>

/* Reproduz a negociacao recente e o PCM de alta frequencia dos cores GB antigos. */
static retro_environment_t environment;
static retro_video_refresh_t video;
static retro_audio_sample_batch_t audio;
static unsigned sample_rate;
static const uint16_t frame[160*144];
static const int16_t samples[8192*2];

unsigned retro_api_version(void) { return RETRO_API_VERSION; }
void retro_set_environment(retro_environment_t callback) { environment=callback; }
void retro_set_video_refresh(retro_video_refresh_t callback) { video=callback; }
void retro_set_audio_sample(retro_audio_sample_t callback) { (void)callback; }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t callback) { audio=callback; }
void retro_set_input_poll(retro_input_poll_t callback) { (void)callback; }
void retro_set_input_state(retro_input_state_t callback) { (void)callback; }
void retro_init(void) {}
void retro_deinit(void) {}
void retro_unload_game(void) {}

void retro_get_system_info(struct retro_system_info *info) {
    *info=(struct retro_system_info){
        .library_name="GB audio compatibility probe",
        .library_version="1",
        .valid_extensions="gb|gbc"
    };
}

bool retro_load_game(const struct retro_game_info *game) {
    if(!game || !game->path || !game->data || !game->size) return false;
    const char *ext=strrchr(game->path,'.');
    if(ext && strcmp(ext,".gbc")==0) {
        sample_rate=2097152;
        return true;
    }
    return environment(RETRO_ENVIRONMENT_GET_TARGET_SAMPLE_RATE,&sample_rate)
        && sample_rate==48000;
}

void retro_get_system_av_info(struct retro_system_av_info *info) {
    *info=(struct retro_system_av_info){{160,144,160,144,0.0f},{59.7275,sample_rate}};
}

void retro_run(void) {
    video(frame,160,144,160*sizeof(frame[0]));
    audio(samples,sample_rate==2097152?8192:800);
}
