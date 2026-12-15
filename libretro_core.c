#include "libretro_core.h"
#include "input.h"
#include <string.h>
#include "video_audio.h" // Usamos isto para ligar o áudio e o vídeo
#include "libretro.h"
#include "core_content.h"
#include "core_gl.h"
#include "core_paths.h"
#include "app_paths.h"
#include "save_manager.h"
#include "state_store.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <windows.h>
#include <wchar.h>

void (*core_set_environment)(retro_environment_t);
void (*core_set_video)(retro_video_refresh_t);
void (*core_set_audio)(retro_audio_sample_t);
void (*core_set_audio_batch)(retro_audio_sample_batch_t);
void (*core_set_input_poll)(retro_input_poll_t);
void (*core_set_input_state)(retro_input_state_t);
void (*core_init)(void);
bool (*core_load_game)(const struct retro_game_info*);
void (*core_unload_game)(void);
void (*core_run_ptr)(void);
void (*core_deinit)(void);

HMODULE core_dll = NULL;

/* Mantem o buffer da ROM e o caminho validos enquanto o core esta aberto.
   Cores need_fullpath recebem apenas um caminho, nunca um buffer completo. */
static CoreContent conteudo;
static bool precisa_caminho_completo = false;
static bool core_inicializado = false;
static void (*api_get_system_info)(struct retro_system_info*) = NULL;
static int jogo_carregado = 0;
static void (*api_get_av_info)(struct retro_system_av_info*) = NULL;
static double core_fps=60.0;
static const char *start_error;
const char *core_start_error(void) { return start_error; }

static bool start_failed(const char *message) {
    start_error=message;
    fprintf(stderr,"%s\n",message);
    return false;
}

double core_frame_rate(void) { return core_fps; }
static const char *configure_av(const struct retro_system_av_info *av) {
    if(!av || !isfinite(av->timing.fps) || av->timing.fps<10.0 || av->timing.fps>240.0)
        return "Taxa de quadros do nucleo invalida";
    if(!av->geometry.base_width || !av->geometry.base_height ||
       av->geometry.base_width>4096 || av->geometry.base_height>4096 ||
       !core_gl_fits(&av->geometry) ||
       !isfinite(av->geometry.aspect_ratio) || av->geometry.aspect_ratio<0.0f ||
       av->geometry.aspect_ratio>16.0f)
        return "Geometria de video do nucleo invalida";
    const double hz=av->timing.sample_rate;
    const int rate=isfinite(hz) && hz>=8000.0 && hz<=FOFITA_AUDIO_CORE_MAX_HZ
        ? (int)(hz+0.5) : 0;
    if(!configurar_audio_core(rate))
        fprintf(stderr,"Saida de audio indisponivel (%.3f Hz); continuando sem som.\n",hz);
    core_fps=av->timing.fps;
    proporcao_video=av->geometry.aspect_ratio>0.0f?av->geometry.aspect_ratio:
        (float)av->geometry.base_width/av->geometry.base_height;
    return NULL;
}
/* Funcoes opcionais: nao tornam invalido um core que nao as exporta.
   Os recursos reais sao consultados somente depois de carregar o jogo. */
static size_t (*api_serialize_size)(void) = NULL;
static bool (*api_serialize)(void*,size_t) = NULL;
static bool (*api_unserialize)(const void*,size_t) = NULL;
static void *(*api_get_memory_data)(unsigned) = NULL;
static size_t (*api_get_memory_size)(unsigned) = NULL;
static void (*api_cheat_reset)(void) = NULL;
static void (*api_cheat_set)(unsigned,bool,const char*) = NULL;
static CoreCapabilities capacidades;
static SaveRamSession sram_atual;
static char nome_core_atual[256];
static char caminho_core_atual[1024];
static StateStore states_atual;
static bool estado_tem_quadro = false;
static Uint32 ultimo_checkpoint_sram = 0;

/* Consulta a regiao Libretro em cada checkpoint: o core pode mudar os
   ponteiros entre jogos ou durante a execucao. Nunca salvar depois de
   retro_unload_game(), pois nesse momento a SRAM ja pode ser invalida. */
static void salvar_sram_se_modificada(void) {
    if(!sram_atual.active) return;
    if(!api_get_memory_data || !api_get_memory_size) return;
    size_t size=api_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    void *ram=api_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    if(!ram || size!=sram_atual.size) {
        fprintf(stderr,"Aviso: regiao SRAM do core mudou; salvamento desativado nesta sessao.\n");
        save_ram_end(&sram_atual);
        return;
    }
    if(!save_ram_checkpoint(&sram_atual,ram,size))
        fprintf(stderr,"Aviso: falha ao gravar SRAM; arquivo anterior preservado.\n");
}



const CoreCapabilities *core_get_capabilities(void) {
    return &capacidades;
}

static void atualizar_capacidades(void) {
    capacidades = (CoreCapabilities){0};
    if(!jogo_carregado) return;
    if(api_serialize_size && api_serialize && api_unserialize) {
        size_t size = api_serialize_size();
        if(size > 0 && size <= FOFITA_STATE_MAX_BYTES) {
            capacidades.save_states_available = true;
            capacidades.save_state_bytes = size;
        }
    }
    if(api_get_memory_data && api_get_memory_size) {
        size_t size = api_get_memory_size(RETRO_MEMORY_SAVE_RAM);
        if(size > 0 && api_get_memory_data(RETRO_MEMORY_SAVE_RAM)) {
            capacidades.save_ram_available = true;
            capacidades.save_ram_bytes = size;
        }
    }
    /* Apenas indica a presenca dos callbacks, nao suporte a cada codigo. */
    capacidades.cheat_api_present = api_cheat_reset && api_cheat_set;
}

extern void retro_input_poll_cb(void);
extern int16_t retro_input_state_cb(unsigned port, unsigned device, unsigned index, unsigned id);

/* Negociacao de defaults dos protocolos v0, v1 e v2.
   Copiar strings, nunca guardar ponteiros pertencentes ao core. */
#define CORE_OPTION_LIMIT 256u
#define CORE_OPTION_KEY_CAP 128u
#define CORE_OPTION_VALUE_CAP 256u
#define CORE_OPTION_LEGACY_CAP 16384u
typedef struct {
    char key[CORE_OPTION_KEY_CAP];
    char value[CORE_OPTION_VALUE_CAP];
} CoreOptionDefault;
static CoreOptionDefault option_defaults[CORE_OPTION_LIMIT];
static CoreOptionDefault option_pending[CORE_OPTION_LIMIT];
static size_t option_count;
static bool ds_options_profile;
static bool ds_policy_failed;
static bool options_changed;
static unsigned ds_layout_index;
static unsigned ds_layout_mask, ds_layout_pending;
static const char *const ds_layouts[]={
    "top-bottom","bottom-top","left-right","right-left",
    "top","bottom","hybrid-top","hybrid-bottom"
};
#define DS_LAYOUT_COUNT (sizeof(ds_layouts)/sizeof(ds_layouts[0]))
#define DS_LAYOUT_KEY "melonds_screen_layout1"
static unsigned layout_bit(const char *value,size_t len) {
    for(unsigned i=0;i<DS_LAYOUT_COUNT;++i)
        if(strlen(ds_layouts[i])==len && !memcmp(value,ds_layouts[i],len))
            return 1u<<i;
    return 0;
}
static const struct { const char *key; const char *value; } ds_policy[]={
    {"melonds_network_mode","disabled"},
    {"melonds_mic_input","silence"},
    {"melonds_render_mode","software"},
    {"melonds_touch_mode","touch"},
    {"melonds_screen_layout1","top-bottom"}
};
/* Chamado antes de retro_set_environment, nunca inferir pelo nome da ROM. */
void core_options_select_profile(bool ds) {
    ds_options_profile=ds;
    ds_policy_failed=false;
    ds_layout_index=0;
    ds_layout_mask=ds_layout_pending=0;
    options_changed=false;
}
static const char *policy_value(const char *key) {
    if(ds_options_profile && strcmp(key,DS_LAYOUT_KEY)==0)
        return ds_layouts[ds_layout_index];
    if(ds_options_profile)
        for(size_t i=0;i<sizeof(ds_policy)/sizeof(ds_policy[0]);++i)
            if(strcmp(key,ds_policy[i].key)==0) return ds_policy[i].value;
    return NULL;
}
static bool ds_policy_ready(void) {
    if(!ds_options_profile) return true;
    if(ds_policy_failed) return false;
    for(size_t j=0;j<sizeof(ds_policy)/sizeof(ds_policy[0]);++j) {
        bool found=false;
        for(size_t i=0;i<option_count;++i)
            if(strcmp(option_defaults[i].key,ds_policy[j].key)==0 &&
               strcmp(option_defaults[i].value,policy_value(ds_policy[j].key))==0) found=true;
        if(!found) return false;
    }
    return true;
}

/* melonDS DS 1.4.0 registra opcoes dentro de retro_load_game.
   Ausencia inicial nao e falha; incompatibilidade explicita continua fatal. */
bool core_options_load_allowed(void) {
    return !ds_options_profile || !ds_policy_failed;
}
bool core_options_game_ready(void) { return ds_policy_ready(); }

static size_t bounded_length(const char *s,size_t cap) {
    size_t n=0;
    if(!s) return cap;
    while(n<cap && s[n]) ++n;
    return n;
}
static bool valid_option_key(const char *s,size_t len) {
    if(!len || len>=CORE_OPTION_KEY_CAP) return false;
    for(size_t i=0;i<len;++i) {
        unsigned char ch=(unsigned char)s[i];
        if(!((ch>='a' && ch<='z') || (ch>='A' && ch<='Z') ||
             (ch>='0' && ch<='9') || ch=='_' || ch=='-'))
            return false;
    }
    return true;
}
static void clear_option_defaults(void) {
    option_count=0;
    ds_layout_mask=ds_layout_pending=0;
    options_changed=false;
    memset(option_defaults,0,sizeof(option_defaults));
    memset(option_pending,0,sizeof(option_pending));
}
static bool register_legacy_options(const struct retro_variable *vars) {
    if(!vars) { clear_option_defaults(); return true; }
    ds_layout_pending=0;
    size_t count=0;
    for(;count<CORE_OPTION_LIMIT;++count) {
        const struct retro_variable *var=&vars[count];
        if(!var->key) {
            if(var->value) return false;
            if(option_count && count!=option_count) return false;
            memcpy(option_defaults,option_pending,count*sizeof(option_defaults[0]));
            option_count=count;
            ds_layout_mask=ds_layout_pending;
            return true;
        }
        size_t key_len=bounded_length(var->key,CORE_OPTION_KEY_CAP);
        if(!valid_option_key(var->key,key_len) || !var->value) return false;
        for(size_t j=0;j<count;++j)
            if(strcmp(option_pending[j].key,var->key)==0) return false;
        size_t len=bounded_length(var->value,CORE_OPTION_LEGACY_CAP);
        if(!len || len>=CORE_OPTION_LEGACY_CAP) return false;
        const char *sep=memchr(var->value,';',len);
        if(!sep || sep==var->value) return false;
        const char *first=sep+1;
        if(first<var->value+len && *first==' ') ++first;
        size_t remaining=(size_t)(var->value+len-first);
        const char *pipe=memchr(first,'|',remaining);
        size_t n=pipe?(size_t)(pipe-first):remaining;
        if(!n || n>=CORE_OPTION_VALUE_CAP) return false;
        /* Validar tambem as alternativas antes de aceitar a declaracao. */
        size_t part=0;
        for(size_t i=0;i<remaining;++i) {
            if(first[i]=='|') {
                if(!part) return false;
                part=0;
            } else if(++part>=CORE_OPTION_VALUE_CAP) return false;
        }
        if(!part) return false;
        const char *required=policy_value(var->key);
        if(required) {
            bool found=false;
            size_t required_len=strlen(required);
            const char *begin=first;
            for(size_t i=0;i<=remaining;++i) {
                if(i==remaining || first[i]=='|') {
                    if(strcmp(var->key,DS_LAYOUT_KEY)==0)
                        ds_layout_pending |= layout_bit(begin,(size_t)(first+i-begin));
                    if((size_t)(first+i-begin)==required_len &&
                       memcmp(begin,required,required_len)==0) found=true;
                    if(i<remaining) begin=first+i+1;
                }
            }
            if(!found) { ds_policy_failed=true; return false; }
            first=required;
            n=required_len;
        }
        memcpy(option_pending[count].key,var->key,key_len+1);
        memcpy(option_pending[count].value,first,n);
        option_pending[count].value[n]='\0';
    }
    return false; /* lista sem terminador dentro do limite */
}
/* Armazenar apenas os defaults nesta etapa; nenhuma categoria/UI anunciada. */
static bool stage_modern_option(size_t i,const char *key,
        const struct retro_core_option_value *values,const char *def) {
    size_t k=bounded_length(key,CORE_OPTION_KEY_CAP);
    if(!valid_option_key(key,k)) return false;
    for(size_t j=0;j<i;++j)
        if(strcmp(option_pending[j].key,key)==0) return false;
    if(!def) def=values[0].value;
    size_t n=bounded_length(def,CORE_OPTION_VALUE_CAP);
    if(!n || n>=CORE_OPTION_VALUE_CAP) return false;
    bool found=false;
    for(size_t j=0;j<RETRO_NUM_CORE_OPTION_VALUES_MAX;++j) {
        const char *value=values[j].value;
        if(!value) break;
        size_t len=bounded_length(value,CORE_OPTION_VALUE_CAP);
        if(!len || len>=CORE_OPTION_VALUE_CAP) return false;
        if(ds_options_profile && strcmp(key,DS_LAYOUT_KEY)==0)
            ds_layout_pending |= layout_bit(value,len);
        if(strcmp(value,def)==0) found=true;
    }
    if(!found) return false;
    const char *required=policy_value(key);
    if(required) {
        found=false;
        for(size_t j=0;j<RETRO_NUM_CORE_OPTION_VALUES_MAX && values[j].value;++j)
            if(strcmp(values[j].value,required)==0) found=true;
        if(!found) { ds_policy_failed=true; return false; }
        def=required;
        n=strlen(required);
    }
    memcpy(option_pending[i].key,key,k+1);
    memcpy(option_pending[i].value,def,n+1);
    return true;
}
static bool commit_modern_options(size_t count) {
    if(option_count && count!=option_count) return false;
    memcpy(option_defaults,option_pending,count*sizeof(option_defaults[0]));
    option_count=count;
    ds_layout_mask=ds_layout_pending;
    return true;
}
static bool register_v1_options(const struct retro_core_option_definition *defs) {
    if(!defs) { clear_option_defaults(); return true; }
    ds_layout_pending=0;
    for(size_t i=0;i<CORE_OPTION_LIMIT;++i) {
        if(!defs[i].key) return commit_modern_options(i);
        if(!stage_modern_option(i,defs[i].key,defs[i].values,defs[i].default_value))
            return false;
    }
    return false;
}
static bool register_v2_options(const struct retro_core_options_v2 *opts) {
    if(!opts) { clear_option_defaults(); return true; }
    if(!opts->definitions) return false;
    const struct retro_core_option_v2_definition *defs=opts->definitions;
    ds_layout_pending=0;
    for(size_t i=0;i<CORE_OPTION_LIMIT;++i) {
        if(!defs[i].key) return commit_modern_options(i);
        if(!stage_modern_option(i,defs[i].key,defs[i].values,defs[i].default_value))
            return false;
    }
    return false;
}
/* API estreita para o Menu Rapido: somente layouts anunciados pelo DS.
   Chamar na thread de emulacao, entre frames. */
unsigned core_ds_layout_mask(void) {
    return ds_policy_ready() && ds_options_profile ? ds_layout_mask : 0;
}
int core_ds_layout_current(void) {
    return core_ds_layout_mask() ? (int)ds_layout_index : -1;
}
bool core_ds_layout_set(unsigned index) {
    if(index>=DS_LAYOUT_COUNT || !(core_ds_layout_mask() & (1u<<index)))
        return false;
    if(index==ds_layout_index) return true;
    for(size_t i=0;i<option_count;++i) {
        if(strcmp(option_defaults[i].key,DS_LAYOUT_KEY)!=0) continue;
        /* Se houver sessao real, gravar antes de alterar valor ativo. */
        if(core_dll && !core_paths_ds_layout_save(index)) return false;
        strcpy(option_defaults[i].value,ds_layouts[index]);
        ds_layout_index=index;
        options_changed=true;
        return true;
    }
    return false;
}
bool retro_environment_cb(unsigned cmd, void *data) {
    if(cmd==RETRO_ENVIRONMENT_GET_PREFERRED_HW_RENDER) {
        if(!core_dll || !data) return false;
        *(enum retro_hw_context_type *)data=RETRO_HW_CONTEXT_OPENGL_CORE;
        return true;
    }
    if(cmd==RETRO_ENVIRONMENT_SET_HW_RENDER)
        return core_dll && core_gl_request(data);
    if(cmd==RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION) {
        if(!data) return false;
        *(unsigned*)data=2; /* defaults modernos; categorias nao suportadas */
        return true;
    }
    if(cmd==RETRO_ENVIRONMENT_SET_VARIABLES)
        return register_legacy_options((const struct retro_variable*)data);
    if(cmd==RETRO_ENVIRONMENT_SET_CORE_OPTIONS)
        return register_v1_options((const struct retro_core_option_definition*)data);
    if(cmd==RETRO_ENVIRONMENT_SET_CORE_OPTIONS_INTL) {
        const struct retro_core_options_intl *opts=data;
        return opts ? (opts->us && register_v1_options(opts->us)) : register_v1_options(NULL);
    }
    if(cmd==RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2) {
        register_v2_options((const struct retro_core_options_v2*)data);
        return false; /* v2: retorno indica suporte a categorias, nao registro */
    }
    if(cmd==RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2_INTL) {
        const struct retro_core_options_v2_intl *opts=data;
        if(!opts) register_v2_options(NULL);
        else if(opts->us) register_v2_options(opts->us);
        return false;
    }
    if(cmd==RETRO_ENVIRONMENT_GET_VARIABLE) {
        struct retro_variable *var=(struct retro_variable*)data;
        if(!var) return false;
        var->value=NULL;
        size_t n=bounded_length(var->key,CORE_OPTION_KEY_CAP);
        if(!valid_option_key(var->key,n)) return false;
        for(size_t i=0;i<option_count;++i)
            if(strcmp(option_defaults[i].key,var->key)==0) {
                var->value=option_defaults[i].value;
                return true;
            }
        return false;
    }
    if(cmd==RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE) {
        if(!data) return false;
        *(bool*)data=options_changed;
        options_changed=false;
        return true;
    }
    /* Gambatte exige confirmar que o frontend aceita reutilizar o quadro
       anterior. video_audio.c ja preserva a textura quando data == NULL.
       Sem esta resposta o Gambatte rejeita TODAS as ROMs na inicializacao. */
    if(cmd == RETRO_ENVIRONMENT_GET_CAN_DUPE) {
        if(!data) return false;
        *(bool*)data = true;
        return true;
    }
    if(cmd == RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY) {
        if(!data) return false;
        const char *dir=core_paths_system_dir();
        if(!dir) return false;
        *(const char**)data=dir;
        return true;
    }
    if(cmd == RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY) {
        if(!data) return false;
        const char *dir=core_paths_save_dir();
        if(!dir) return false;
        *(const char**)data=dir;
        return true;
    }
    if(cmd==RETRO_ENVIRONMENT_GET_TARGET_SAMPLE_RATE) {
        if(!data) return false;
        *(unsigned*)data=FOFITA_AUDIO_TARGET_HZ;
        return true;
    }
    if(cmd==RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO)
        return jogo_carregado && !configure_av(data);
    if (cmd == RETRO_ENVIRONMENT_SET_GEOMETRY) {
        const struct retro_game_geometry *geometria =
            (const struct retro_game_geometry *)data;
        if (!geometria || !geometria->base_width || !geometria->base_height ||
            geometria->base_width>4096 || geometria->base_height>4096 ||
            !isfinite(geometria->aspect_ratio) || geometria->aspect_ratio < 0.0f ||
            geometria->aspect_ratio>16.0f)
            return false;
        proporcao_video = geometria->aspect_ratio > 0.0f
            ? geometria->aspect_ratio
            : (geometria->base_height > 0
                ? (float)geometria->base_width / (float)geometria->base_height
                : 0.0f);
        return true;
    }

    if (cmd == RETRO_ENVIRONMENT_SET_PIXEL_FORMAT) {
        if (!data) return false;
        enum retro_pixel_format *fmt = (enum retro_pixel_format *)data;
        if (*fmt == RETRO_PIXEL_FORMAT_XRGB8888) { formato_de_cor = SDL_PIXELFORMAT_ARGB8888; return true; }
        else if (*fmt == RETRO_PIXEL_FORMAT_RGB565) { formato_de_cor = SDL_PIXELFORMAT_RGB565; return true; }
        else if (*fmt == RETRO_PIXEL_FORMAT_0RGB1555) { formato_de_cor = SDL_PIXELFORMAT_RGB555; return true; }
        return false;
    }
    return false; 
}

static void core_video_refresh(const void *data, unsigned width,
                               unsigned height, size_t pitch) {
    if(data==RETRO_HW_FRAME_BUFFER_VALID)
        core_gl_capture(width,height);
    else
        retro_video_refresh_cb(data,width,height,pitch);
}

/* Somente nomes de core na pasta cores ao lado do executavel.
   Nao usar CWD/PATH como fallback. Caminho Unicode para perfis do Windows. */
static HMODULE carregar_core(const char *path) {
    wchar_t *full=app_core_absolute_path(path);
    if(!full) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return NULL;
    }
    HMODULE dll=LoadLibraryExW(full,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
        LOAD_LIBRARY_SEARCH_SYSTEM32);
    DWORD error=dll ? ERROR_SUCCESS : GetLastError();
    free(full);
    if(!dll) SetLastError(error);
    return dll;
}
bool init_core(const char* core_path) {
    /* O dono da sessao deve fechar o core explicitamente antes de trocar. */
    if(core_dll || !core_path || !core_path[0]) return false;
    start_error=NULL;
    clear_option_defaults();
    capacidades = (CoreCapabilities){0};
    precisa_caminho_completo = false;
    core_inicializado = false;
    save_ram_end(&sram_atual);
    state_store_clear(&states_atual);
    nome_core_atual[0]='\0';
    caminho_core_atual[0]='\0';
    estado_tem_quadro=false;
    ultimo_checkpoint_sram=0;
    core_paths_clear();
    core_dll = carregar_core(core_path);
    if (!core_dll) {
        DWORD error=GetLastError();
        if(error==ERROR_BAD_EXE_FORMAT)
            return start_failed("DLL do nucleo incompativel com o Windows do Fofita");
        if(error==ERROR_MOD_NOT_FOUND || error==ERROR_FILE_NOT_FOUND)
            return start_failed("DLL do nucleo ou dependencia ausente");
        return start_failed("Windows nao conseguiu carregar a DLL do nucleo");
    }

    core_set_environment = (void (*)(retro_environment_t))GetProcAddress(core_dll, "retro_set_environment");
    core_set_video = (void (*)(retro_video_refresh_t))GetProcAddress(core_dll, "retro_set_video_refresh");
    core_set_audio = (void (*)(retro_audio_sample_t))GetProcAddress(core_dll, "retro_set_audio_sample");
    core_set_audio_batch = (void (*)(retro_audio_sample_batch_t))GetProcAddress(core_dll, "retro_set_audio_sample_batch");
    core_set_input_poll = (void (*)(retro_input_poll_t))GetProcAddress(core_dll, "retro_set_input_poll");
    core_set_input_state = (void (*)(retro_input_state_t))GetProcAddress(core_dll, "retro_set_input_state");
    core_init = (void (*)(void))GetProcAddress(core_dll, "retro_init");
    core_load_game = (bool (*)(const struct retro_game_info*))GetProcAddress(core_dll, "retro_load_game");
    core_unload_game = (void (*)(void))GetProcAddress(core_dll, "retro_unload_game");
    core_run_ptr = (void (*)(void))GetProcAddress(core_dll, "retro_run");
    core_deinit = (void (*)(void))GetProcAddress(core_dll, "retro_deinit");
    api_get_system_info = (void (*)(struct retro_system_info*))GetProcAddress(
        core_dll, "retro_get_system_info");

    api_get_av_info=(void (*)(struct retro_system_av_info*))GetProcAddress(core_dll,"retro_get_system_av_info");
    unsigned (*api_version)(void) = (unsigned (*)(void))GetProcAddress(
        core_dll, "retro_api_version");
    if (!api_version || api_version() != RETRO_API_VERSION ||
        !core_unload_game || !core_set_environment || !core_set_video || !core_set_audio || !core_set_audio_batch ||
        !core_set_input_poll || !core_set_input_state || !core_init || !core_load_game ||
        !core_run_ptr || !core_deinit || !api_get_system_info || !api_get_av_info) {
        FreeLibrary(core_dll);
        core_dll = NULL;
        return start_failed("Nucleo Libretro invalido ou incompativel");
    }

    /* SDL_GetPrefPath cria uma pasta gravavel por usuario; o core recebe
       system/ (BIOS) e saves/ independentes do diretorio da instalacao. */
    char *pref_path=SDL_GetPrefPath("TupiniKitten","Fofita");
    bool caminhos_prontos=pref_path && core_paths_init(pref_path);
    SDL_free(pref_path);
    if(!caminhos_prontos) {
        FreeLibrary(core_dll);
        core_dll=NULL;
        return start_failed("Pasta de BIOS e saves indisponivel");
    }

    /* Consultar metadados antes de retro_init() conforme API Libretro. */
    struct retro_system_info info={0};
    api_get_system_info(&info);
    precisa_caminho_completo=info.need_fullpath;

    /* Carregar os simbolos opcionais depois da validacao dos obrigatorios. */
    api_serialize_size = (size_t (*)(void))GetProcAddress(core_dll,"retro_serialize_size");
    api_serialize = (bool (*)(void*,size_t))GetProcAddress(core_dll,"retro_serialize");
    api_unserialize = (bool (*)(const void*,size_t))GetProcAddress(core_dll,"retro_unserialize");
    api_get_memory_data = (void *(*)(unsigned))GetProcAddress(core_dll,"retro_get_memory_data");
    api_get_memory_size = (size_t (*)(unsigned))GetProcAddress(core_dll,"retro_get_memory_size");
    api_cheat_reset = (void (*)(void))GetProcAddress(core_dll,"retro_cheat_reset");
    api_cheat_set = (void (*)(unsigned,bool,const char*))GetProcAddress(core_dll,"retro_cheat_set");

    const char *profile_name=core_path;
    for(const char *p=core_path; *p; ++p)
        if(*p=='/' || *p=='\\') profile_name=p+1;
    core_options_select_profile(_stricmp(profile_name,"melondsds_libretro.dll")==0);
    formato_de_cor=SDL_PIXELFORMAT_RGB555;
    core_set_environment(retro_environment_cb);
    if(!core_options_load_allowed()) {
        close_core();
        return start_failed("Opcoes do nucleo incompativeis");
    }
    core_set_video(core_video_refresh);
    core_set_audio(retro_audio_sample_cb);
    core_set_audio_batch(retro_audio_sample_batch_cb);
    core_set_input_poll(retro_input_poll_cb);
    const char *input_basename=core_path;
    for(const char *p=core_path; *p; ++p)
        if(*p=='/' || *p=='\\') input_basename=p+1;
    input_set_n64_profile(strcmp(input_basename,"n64emu_libretro.dll")==0 ||
                          strcmp(input_basename,"mupen64plus_next_libretro.dll")==0);
    input_set_ds_profile(strcmp(input_basename,"melondsds_libretro.dll")==0);
    core_set_input_state(retro_input_state_cb);

    core_init();
    core_inicializado = true;
    if(!core_options_load_allowed()) {
        close_core();
        return start_failed("Opcoes do nucleo incompativeis");
    }
    /* Para isolar saves por implementacao, nao por versao da DLL. */
    const char *basename=core_path;
    for(const char *p=core_path; *p; ++p)
        if(*p=='/' || *p=='\\') basename=p+1;
    snprintf(nome_core_atual,sizeof(nome_core_atual),"%s",basename);
    snprintf(caminho_core_atual,sizeof(caminho_core_atual),"%s",core_path);
    return true;
}

/* Preserva o limite de ROMs pequenas implementado originalmente para NES/GB/GBC. */
static size_t core_rom_limit(void) {
    const char *const small_rom_cores[] = {
        "fceumm_libretro.dll", "nestopia_libretro.dll",
        "gambatte_libretro.dll", "sameboy_libretro.dll"
    };
    for(size_t i=0;i<sizeof(small_rom_cores)/sizeof(small_rom_cores[0]);++i)
        if(_stricmp(nome_core_atual,small_rom_cores[i])==0)
            return 32u * 1024u * 1024u;
    return 0;
}

bool load_game(const char* game_path) {
    if(!core_dll || !core_inicializado || !core_load_game ||
       jogo_carregado || !game_path || !game_path[0])
        return false;

    start_error=NULL;
    if(!core_options_load_allowed()) return start_failed("Opcoes do nucleo incompativeis");
    if(!core_content_open(&conteudo,game_path,precisa_caminho_completo,core_rom_limit()))
        return start_failed("Arquivo da ROM inacessivel, vazio ou acima do limite");

    struct retro_game_info info={0};
    info.path=conteudo.path;
    info.data=conteudo.data;
    info.size=conteudo.size;
    if(!core_load_game(&info)) {
        core_content_release(&conteudo);
        return start_failed("O nucleo recusou a ROM");
    }

    jogo_carregado = 1;
    if(!core_options_game_ready()) {
        unload_game();
        return start_failed("Opcoes obrigatorias do nucleo indisponiveis");
    }
    /* Aplicar preferencia apenas apos registro tardio; core recebe update
       antes/durante os primeiros frames, sem regravar o arquivo. */
    unsigned stored_layout;
    if(ds_options_profile && core_paths_ds_layout_load(&stored_layout) &&
       (core_ds_layout_mask() & (1u<<stored_layout))) {
        for(size_t i=0;i<option_count;++i)
            if(strcmp(option_defaults[i].key,DS_LAYOUT_KEY)==0) {
                strcpy(option_defaults[i].value,ds_layouts[stored_layout]);
                ds_layout_index=stored_layout;
                options_changed=true;
                break;
            }
    }
    struct retro_system_av_info av={0};
    api_get_av_info(&av);
    if(!core_gl_prepare(&av.geometry)) {
        unload_game();
        return start_failed("Framebuffer OpenGL do nucleo indisponivel");
    }
    printf("Core AV: %ux%u, %.3f fps, %.3f Hz\n",av.geometry.base_width,
           av.geometry.base_height,av.timing.fps,av.timing.sample_rate);
    const char *av_error=configure_av(&av);
    if(av_error) {
        unload_game();
        return start_failed(av_error);
    }
    atualizar_capacidades();
    estado_tem_quadro=false;

    /* Savestates usam outra pasta e identificacao por bytes ROM/core.
       Nenhuma falha aqui impede que o jogo ou o SRAM funcionem. */
    if(api_serialize_size && api_serialize && api_unserialize &&
       !state_store_init(&states_atual,core_paths_state_dir(),
                         caminho_core_atual,game_path)) {
        capacidades.save_states_available=false;
        capacidades.save_state_bytes=0;
        fprintf(stderr,"Aviso: savestates indisponiveis (diretorio ou fingerprint).\n");
    }

    /* Restaurar SRAM somente apos retro_load_game, quando o core anuncia
       tamanho e ponteiro validos. Falhas no save nao bloqueiam o jogo. */
    if(capacidades.save_ram_available) {
        void *ram=api_get_memory_data(RETRO_MEMORY_SAVE_RAM);
        size_t size=api_get_memory_size(RETRO_MEMORY_SAVE_RAM);
        SaveRamStartResult result=save_ram_begin(
            &sram_atual,core_paths_save_dir(),nome_core_atual,game_path,
            ram,size);
        if(result==SAVE_RAM_RESTORED)
            printf("SRAM: progresso restaurado.\n");
        else if(result==SAVE_RAM_BLOCKED)
            fprintf(stderr,"Aviso: SRAM existente invalida ou inacessivel; nao sera sobrescrita.\n");
    }
    ultimo_checkpoint_sram=SDL_GetTicks();
    return true;
}

void run_core(void) {
    if(!jogo_carregado || !core_run_ptr || !ds_policy_ready()) return;
    CoreGLCurrent previous;
    if(!core_gl_enter(&previous)) return;
    core_run_ptr();
    core_gl_leave(&previous);
    core_gl_present();
    if(!estado_tem_quadro) {
        estado_tem_quadro=true;
        /* Alguns cores so anunciam o tamanho depois do primeiro frame. */
        if(states_atual.active) atualizar_capacidades();
    }

    /* Periodico (~30 s em tempo real), somente se SRAM mudou. */
    Uint32 agora=SDL_GetTicks();
    if((Uint32)(agora-ultimo_checkpoint_sram)>=30000u) {
        salvar_sram_se_modificada();
        ultimo_checkpoint_sram=agora;
    }
}

/* Savestates nao sao SRAM: nunca escrever nesses slots automaticamente.
   O salvamento so e feito por uma acao explicita do usuario. */
StateIOResult core_save_state(unsigned slot) {
    if(!jogo_carregado || !estado_tem_quadro || !states_atual.active ||
       !api_serialize_size || !api_serialize || !api_unserialize ||
       slot<1 || slot>FOFITA_STATE_SLOTS)
        return STATE_IO_UNSUPPORTED;

    size_t size=api_serialize_size();
    if(!size || size>FOFITA_STATE_MAX_BYTES) return STATE_IO_UNSUPPORTED;
    void *bytes=malloc(size);
    if(!bytes) return STATE_IO_ERROR;
    StateIOResult result=STATE_IO_ERROR;
    CoreGLCurrent previous;
    if(core_gl_enter(&previous)) {
        bool serialized=api_serialize(bytes,size);
        core_gl_leave(&previous);
        if(serialized) result=state_store_write(&states_atual,slot,bytes,size);
    }
    free(bytes);
    return result;
}

StateIOResult core_load_state(unsigned slot) {
    if(!jogo_carregado || !estado_tem_quadro || !states_atual.active ||
       !api_serialize_size || !api_serialize || !api_unserialize ||
       slot<1 || slot>FOFITA_STATE_SLOTS)
        return STATE_IO_UNSUPPORTED;

    size_t size=api_serialize_size();
    if(!size || size>FOFITA_STATE_MAX_BYTES) return STATE_IO_UNSUPPORTED;
    void *bytes=malloc(size);
    if(!bytes) return STATE_IO_ERROR;
    /* Nao chamar unserialize se arquivo nao passou todas verificacoes. */
    StateIOResult result=state_store_read(&states_atual,slot,bytes,size);
    if(result==STATE_IO_OK) {
        CoreGLCurrent previous;
        if(!core_gl_enter(&previous)) result=STATE_IO_ERROR;
        else {
            if(!api_unserialize(bytes,size)) result=STATE_IO_INCOMPATIBLE;
            core_gl_leave(&previous);
        }
    }
    free(bytes);
    return result;
}

/* B3.3: verifica o arquivo uma vez ao abrir/atualizar o seletor visual.
   Leitura valida tamanho, fingerprints e checksum sem executar unserialize. */
StateIOResult core_state_slot_status(unsigned slot) {
    if(!jogo_carregado || !estado_tem_quadro || !states_atual.active ||
       !api_serialize_size || !api_serialize || !api_unserialize ||
       slot<1 || slot>FOFITA_STATE_SLOTS)
        return STATE_IO_UNSUPPORTED;
    size_t size=api_serialize_size();
    if(!size || size>FOFITA_STATE_MAX_BYTES) return STATE_IO_UNSUPPORTED;
    void *buffer=malloc(size);
    if(!buffer) return STATE_IO_ERROR;
    StateIOResult result=state_store_read(&states_atual,slot,buffer,size);
    free(buffer);
    return result;
}

bool core_state_file_path(unsigned slot, char *out, size_t cap) {
    return jogo_carregado && state_store_slot_path(&states_atual,slot,out,cap);
}

bool core_state_thumbnail_path(unsigned slot, char *out, size_t cap) {
    if(!jogo_carregado || !states_atual.active) return false;
    return state_store_thumbnail_path(&states_atual,slot,out,cap);
}

/* Descarrega o jogo atual (se houver) e libera a memoria da ROM. */
void unload_game(void) {
    if(jogo_carregado) salvar_sram_se_modificada();
    save_ram_end(&sram_atual);
    state_store_clear(&states_atual);
    estado_tem_quadro=false;
    ultimo_checkpoint_sram=0;
    if (jogo_carregado && core_unload_game) {
        CoreGLCurrent previous;
        if(core_gl_enter(&previous)) core_unload_game();
        core_gl_leave(&previous);
    }
    jogo_carregado = 0;
    capacidades = (CoreCapabilities){0};
    core_content_release(&conteudo);
}

void close_core(void) {
    unload_game();
    core_gl_close();
    if (core_inicializado && core_deinit && core_dll) core_deinit();
    if (core_dll) FreeLibrary(core_dll);
    core_dll = NULL;
    clear_option_defaults();
    core_options_select_profile(false);
    core_inicializado = false;
    nome_core_atual[0]='\0';
    caminho_core_atual[0]='\0';
    precisa_caminho_completo = false;
    api_get_system_info = NULL;
    api_get_av_info = NULL;
    core_fps=60.0;
    core_paths_clear();
    core_run_ptr = NULL;
    core_deinit = NULL;
    core_init = NULL;
    core_load_game = NULL;
    core_unload_game = NULL;
    core_set_environment = NULL;
    core_set_video = NULL;
    core_set_audio = NULL;
    core_set_audio_batch = NULL;
    core_set_input_poll = NULL;
    core_set_input_state = NULL;
    input_set_n64_profile(false);
    input_set_ds_profile(false);
    api_serialize_size = NULL;
    api_serialize = NULL;
    api_unserialize = NULL;
    api_get_memory_data = NULL;
    api_get_memory_size = NULL;
    api_cheat_reset = NULL;
    api_cheat_set = NULL;
    capacidades = (CoreCapabilities){0};
}
