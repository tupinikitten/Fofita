#include "libretro_core.h"
#include "video_audio.h" // Usamos isto para ligar o áudio e o vídeo
#include "libretro.h"
#include "frame_clock.h"
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <string.h>
#include <wchar.h>
#include <math.h>

/* Teto conservador para os cores atuais NES/GB/GBC; rever ao ampliar consoles. */
#define ROM_MAX_BYTES (32L * 1024L * 1024L)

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
static void (*core_get_av_info)(struct retro_system_av_info *);
static double fps_core = 60.0;
double core_fps(void) { return fps_core; }

HMODULE core_dll = NULL;

/* Os dados da ROM precisam continuar validos enquanto o jogo estiver carregado. */
static void *rom_data = NULL;
static int jogo_carregado = 0;
static int core_inicializado = 0;

static void limpar_funcoes(void) {
    core_set_environment=NULL; core_set_video=NULL; core_set_audio=NULL;
    core_set_audio_batch=NULL; core_set_input_poll=NULL; core_set_input_state=NULL;
    core_init=NULL; core_load_game=NULL; core_unload_game=NULL;
    core_run_ptr=NULL; core_deinit=NULL; core_get_av_info=NULL;
}

extern void retro_input_poll_cb(void);
extern int16_t retro_input_state_cb(unsigned port, unsigned device, unsigned index, unsigned id);

bool retro_environment_cb(unsigned cmd, void *data) {
    if(cmd == RETRO_ENVIRONMENT_GET_CAN_DUPE) {
        if(!data) return false;
        *(bool*)data = true;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_GEOMETRY) {
        const struct retro_game_geometry *geometria =
            (const struct retro_game_geometry *)data;
        if (!geometria || !geometria->base_width || !geometria->base_height ||
            geometria->base_width>4096 || geometria->base_height>4096 ||
            !isfinite(geometria->aspect_ratio) || geometria->aspect_ratio<0.0f ||
            geometria->aspect_ratio>16.0f) return false;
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

/* Somente nomes de core na pasta cores ao lado do executavel.
   Nao usar CWD/PATH como fallback. Caminho Unicode para perfis do Windows. */
static HMODULE carregar_core(const char *path) {
    if (!path || strncmp(path,"cores/",6)!=0) return NULL;
    const char *nome=path+6;
    size_t n=strlen(nome);
    if(n<5 || n>128 || strcmp(nome+n-4,".dll")!=0) return NULL;
    for(size_t i=0;i<n-4;++i) {
        unsigned char c=(unsigned char)nome[i];
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
             (c>='0'&&c<='9')||c=='_'||c=='-')) return NULL;
    }
    wchar_t *full=calloc(32768,sizeof(*full));
    if(!full) return NULL;
    DWORD len=GetModuleFileNameW(NULL,full,32768);
    HMODULE dll=NULL;
    if(len && len<32768) {
        wchar_t *sep=wcsrchr(full,L'\\');
        if(sep && (size_t)(sep-full)+7+n<32768) {
            wchar_t *dst=sep+1;
            const wchar_t prefix[]=L"cores\\";
            for(size_t i=0;i<6;++i) *dst++=prefix[i];
            for(size_t i=0;i<=n;++i) *dst++=(wchar_t)(unsigned char)nome[i];
            dll=LoadLibraryExW(full,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
                LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        }
    }
    free(full);
    return dll;
}
bool init_core(const char* core_path) {
    if(core_dll) return false;
    core_dll = carregar_core(core_path);
    if (!core_dll) {
        printf("Erro ao carregar a DLL do nucleo.\n");
        return false;
    }

    unsigned (*api_version)(void)=(unsigned (*)(void))GetProcAddress(core_dll,"retro_api_version");
    if(!api_version || api_version()!=RETRO_API_VERSION) {
        FreeLibrary(core_dll); core_dll=NULL; limpar_funcoes();
        printf("Versao da API libretro incompativel.\n");
        return false;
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
    core_get_av_info = (void (*)(struct retro_system_av_info *))GetProcAddress(core_dll,"retro_get_system_av_info");

    if (!core_set_environment || !core_set_video || !core_set_audio || !core_set_audio_batch ||
        !core_set_input_poll || !core_set_input_state || !core_init || !core_load_game ||
        !core_unload_game || !core_run_ptr || !core_deinit || !core_get_av_info) {
        printf("Erro: %s nao parece ser um nucleo libretro valido.\n", core_path);
        FreeLibrary(core_dll);
        core_dll = NULL;
        limpar_funcoes();
        return false;
    }

    core_set_environment(retro_environment_cb);
    core_set_video(retro_video_refresh_cb);
    core_set_audio(retro_audio_sample_cb);
    core_set_audio_batch(retro_audio_sample_batch_cb);
    core_set_input_poll(retro_input_poll_cb);
    core_set_input_state(retro_input_state_cb);

    formato_de_cor=SDL_PIXELFORMAT_RGB555;
    proporcao_video=0.0f;
    core_init();
    core_inicializado=1;
    return true;
}

bool load_game(const char* game_path) {
    if(!core_inicializado || !core_load_game || !game_path || !*game_path || jogo_carregado) return false;
    struct retro_game_info info = {0};
    info.path = game_path;

    FILE *file = fopen(info.path, "rb");
    if (!file) {
        printf("Nao foi possivel encontrar a ROM!\n");
        return false;
    }

    if(fseek(file,0,SEEK_END)!=0) { fclose(file); return false; }
    long tamanho=ftell(file);
    if (tamanho <= 0 || tamanho > ROM_MAX_BYTES || fseek(file,0,SEEK_SET)!=0) {
        fclose(file);
        printf("A ROM esta vazia, ilegivel ou excede 32 MiB.\n");
        return false;
    }

    rom_data = malloc((size_t)tamanho);
    if (!rom_data) {
        fclose(file);
        printf("Memoria insuficiente para carregar a ROM.\n");
        return false;
    }

    size_t lidos = fread(rom_data, 1, (size_t)tamanho, file);
    fclose(file);

    if (lidos != (size_t)tamanho) {
        free(rom_data);
        rom_data = NULL;
        printf("Falha ao ler a ROM.\n");
        return false;
    }

    info.data = rom_data;
    info.size = (size_t)tamanho;

    if (!core_load_game(&info)) {
        free(rom_data);
        rom_data = NULL;
        printf("O nucleo recusou a ROM.\n");
        return false;
    }

    jogo_carregado = 1;
    struct retro_system_av_info av = {0};
    core_get_av_info(&av);
    fps_core = frame_fps_valido(av.timing.fps);
    configurar_taxa_audio(av.timing.sample_rate);
    SDL_Log("Core: %.3f FPS, audio %.1f Hz",fps_core,av.timing.sample_rate);
    return true;
}

void run_core(void) {
    if (core_inicializado && jogo_carregado && core_run_ptr) core_run_ptr();
}

/* Descarrega o jogo atual (se houver) e libera a memoria da ROM. */
void unload_game(void) {
    if (jogo_carregado && core_unload_game) core_unload_game();
    jogo_carregado = 0;
    free(rom_data);
    rom_data = NULL;
}

void close_core(void) {
    unload_game();
    if (core_inicializado && core_deinit && core_dll) core_deinit();
    core_inicializado=0;
    if (core_dll) FreeLibrary(core_dll);
    core_dll = NULL;
    limpar_funcoes();
    fps_core = 60.0;
}
