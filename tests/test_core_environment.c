#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
extern void core_options_select_profile(bool ds);
extern bool core_options_load_allowed(void);
extern bool core_options_game_ready(void);
#include "../libretro.h"
#include "../libretro_core.h"
#include "../video_audio.h"

/* Testa a callback real do loader sem depender de uma ROM ou DLL externa. */
extern bool retro_environment_cb(unsigned cmd, void *data);

/* Substitutos das callbacks SDL usadas por libretro_core.c. */
float proporcao_video = 0.0f;
int formato_de_cor = SDL_PIXELFORMAT_RGB555;
bool configurar_audio_core(int rate) { return rate>=8000 && rate<=FOFITA_AUDIO_CORE_MAX_HZ; }

void retro_video_refresh_cb(const void *data, unsigned width,
                            unsigned height, size_t pitch) {
    (void)data; (void)width; (void)height; (void)pitch;
}
void retro_audio_sample_cb(int16_t left, int16_t right) {
    (void)left; (void)right;
}
size_t retro_audio_sample_batch_cb(const int16_t *data, size_t frames) {
    (void)data;
    return frames;
}
void retro_input_poll_cb(void) {}
void input_set_n64_profile(bool enabled) { (void)enabled; }
void input_set_ds_profile(bool enabled) { (void)enabled; }
int16_t retro_input_state_cb(unsigned port, unsigned device,
                             unsigned index, unsigned id) {
    (void)port; (void)device; (void)index; (void)id;
    return 0;
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    assert(core_frame_rate()==60.0);
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO,NULL));
    unsigned rate=0;
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_TARGET_SAMPLE_RATE,&rate));
    assert(rate==48000);
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_GET_TARGET_SAMPLE_RATE,NULL));
    bool can_dupe = false;
    /* O Gambatte so aceita carregar ROMs quando esta consulta retorna
       true e preenche a variavel booleana com true. */
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_CAN_DUPE,
                                &can_dupe));
    assert(can_dupe);
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_GET_CAN_DUPE, NULL));

    unsigned version=99;
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION,&version));
    assert(version==2);
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION,NULL));
    char default_text[]="Scale; 1|2|3";
    struct retro_variable options[]={{"test_scale",default_text},{"test_mode","Mode; safe|fast"},{NULL,NULL}};
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_VARIABLES,options));
    default_text[7]='9'; /* frontend must own its copy */
    struct retro_variable query={"test_scale",NULL};
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(query.value && query.value[0]=='1' && query.value[1]=='\0');
    struct retro_variable duplicate[]={{"test_scale","Scale; 9"},{"test_scale","Mode; safe"},{NULL,NULL}};
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_VARIABLES,duplicate));
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(query.value[0]=='1');
    struct retro_variable malformed[]={{"test_scale","Scale; 2||3"},{NULL,NULL}};
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_VARIABLES,malformed));
    query.key="unknown";
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(!query.value);
    bool updated=true;
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE,&updated));
    assert(!updated);
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE,NULL));
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_VARIABLES,NULL));
    query.key="test_scale";
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(!query.value);
    struct retro_core_option_definition v1[]={
        {.key="modern",.desc="Mode",.values={{"one",NULL},{"two",NULL}},.default_value="two"},
        {0}
    };
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS,v1));
    query.key="modern";
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(query.value[0]=='t');
    v1[0].default_value="invalid";
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS,v1));
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(query.value[0]=='t');
    v1[0].default_value="one";
    struct retro_core_options_intl intl1={.us=v1};
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_INTL,&intl1));
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(query.value[0]=='o');
    struct retro_core_option_v2_definition v2[]={
        {.key="modern",.desc="Mode",.values={{"a",NULL},{"b",NULL}},.default_value="b"},
        {0}
    };
    struct retro_core_options_v2 opts2={.definitions=v2};
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2,&opts2));
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(query.value[0]=='b');
    struct retro_core_options_v2_intl intl2={.us=&opts2};
    v2[0].default_value="a";
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2_INTL,&intl2));
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(query.value[0]=='a');
    v2[0].default_value="missing";
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2,&opts2));
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(query.value[0]=='a');
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2,NULL));
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));

    core_options_select_profile(true);
    assert(core_options_load_allowed());
    assert(!core_options_game_ready());
    struct retro_variable ds[]={
        {"melonds_network_mode","Network; indirect|disabled"},
        {"melonds_mic_input","Mic; microphone|silence"},
        {"melonds_render_mode","Render; opengl|software"},
        {"melonds_touch_mode","Touch; auto|touch"},
        {"melonds_screen_layout1","Layout; left-right|top-bottom"},
        {NULL,NULL}
    };
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_VARIABLES,ds));
    assert(core_options_game_ready());
    const char *expected[]={"disabled","silence","software","touch","top-bottom"};
    for(int i=0;i<5;++i) {
        query.key=ds[i].key;
        assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
        assert(strcmp(query.value,expected[i])==0);
    }
    assert(core_ds_layout_mask()==((1u<<0)|(1u<<2)));
    assert(core_ds_layout_current()==0);
    assert(!core_ds_layout_set(99));
    assert(!core_ds_layout_set(4));
    assert(core_ds_layout_set(2));
    assert(core_ds_layout_current()==2);
    query.key="melonds_screen_layout1";
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(strcmp(query.value,"left-right")==0);
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE,&updated) && updated);
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE,&updated) && !updated);
    assert(core_ds_layout_set(2));
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE,&updated) && !updated);
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_VARIABLES,ds));
    assert(core_ds_layout_current()==2);
    assert(core_ds_layout_set(0));
    ds[0].value="Network; indirect|direct";
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_VARIABLES,ds));
    assert(!core_options_load_allowed());
    assert(!core_options_game_ready());
    query.key=ds[0].key;
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(strcmp(query.value,"disabled")==0);
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_VARIABLES,NULL));
    core_options_select_profile(false);
    assert(core_ds_layout_mask()==0);
    assert(core_ds_layout_current()==-1);
    assert(!core_ds_layout_set(2));
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_VARIABLES,ds));
    assert(retro_environment_cb(RETRO_ENVIRONMENT_GET_VARIABLE,&query));
    assert(strcmp(query.value,"indirect")==0);
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_VARIABLES,NULL));

    enum retro_pixel_format format = RETRO_PIXEL_FORMAT_RGB565;
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT,
                                &format));
    assert(formato_de_cor == SDL_PIXELFORMAT_RGB565);
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, NULL));
    format = (enum retro_pixel_format)99;
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format));
    assert(formato_de_cor == SDL_PIXELFORMAT_RGB565);
    struct retro_game_geometry geometry = {240,160,240,160,0.0f};
    assert(retro_environment_cb(RETRO_ENVIRONMENT_SET_GEOMETRY, &geometry));
    assert(proporcao_video == 1.5f);
    geometry.base_height = 0;
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_GEOMETRY, &geometry));
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_GEOMETRY, NULL));
    geometry.base_height=160;
    geometry.base_width=4097;
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_GEOMETRY, &geometry));
    geometry.base_width=240;
    geometry.aspect_ratio=17.0f;
    assert(!retro_environment_cb(RETRO_ENVIRONMENT_SET_GEOMETRY, &geometry));
    assert(proporcao_video == 1.5f);
    assert(!retro_environment_cb(999999U, &can_dupe));

    puts("B1: Gambatte GET_CAN_DUPE e callbacks de video OK");
    return 0;
}
