/* Ponta a ponta no Windows: nucleo libretro real (fceumm ou gambatte), ROM
   minima gerada aqui (sem conteudo de terceiros), video do Fofita e leitura
   do que chegou a janela. Executar na pasta do pacote.
   Uso: test_core <nes|gb|gbc> <nucleo> <dir_tmp> */
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "../video_audio.h"
#include "../ui_carousel.h"
#include "../ui_shapes.h"
#include "../game_favorites.h"
#include "../libretro_core.h"
#include "../shader_manager.h"
#include "../game_session.h"
#include "../ui_quick_menu.h"
#include "../ui_text.h"
#include "../state_thumbnail.h"
#include "test_util.h"
#include "test_grade.h"

bool em_menu = false; /* definido em mini_frontend.c no app */

/* Pinta o fundo com a cor 0x16 da paleta e entra em laco. */
static int gerar_rom_nes(const char *caminho) {
    static const unsigned char codigo[] = {
        0x78, 0xD8, 0xA2, 0xFF, 0x9A,             /* SEI CLD LDX #FF TXS */
        0xE8, 0x8E, 0x00, 0x20, 0x8E, 0x01, 0x20, /* INX; desliga PPU */
        0x2C, 0x02, 0x20, 0x10, 0xFB,             /* espera vblank */
        0x2C, 0x02, 0x20, 0x10, 0xFB,             /* espera vblank */
        0xA9, 0x3F, 0x8D, 0x06, 0x20,             /* endereco $3F00 */
        0xA9, 0x00, 0x8D, 0x06, 0x20,
        0xA9, 0x16, 0x8D, 0x07, 0x20,             /* cor de fundo */
        0xA9, 0x00, 0x8D, 0x06, 0x20, 0x8D, 0x06, 0x20,
        0x8D, 0x05, 0x20, 0x8D, 0x05, 0x20,
        0x2C, 0x02, 0x20, 0x10, 0xFB,
        0xA9, 0x0A, 0x8D, 0x01, 0x20              /* liga o fundo */
    };
    static unsigned char rom[16 + 16384 + 8192];
    memcpy(rom, "NES\x1a\x01\x01", 6);
    unsigned char *prg = rom + 16;
    memset(prg, 0xEA, 16384);
    memcpy(prg, codigo, sizeof(codigo));
    size_t fim = sizeof(codigo);
    unsigned alvo = 0xC000 + (unsigned)fim;
    prg[fim] = 0x4C; prg[fim + 1] = alvo & 255; prg[fim + 2] = alvo >> 8;
    prg[fim + 3] = 0x40; /* RTI para NMI/IRQ */
    unsigned rti = alvo + 3;
    prg[0x3FFA] = rti & 255; prg[0x3FFB] = rti >> 8;
    prg[0x3FFC] = 0x00;      prg[0x3FFD] = 0xC0;
    prg[0x3FFE] = rti & 255; prg[0x3FFF] = rti >> 8;
    FILE *f = fopen(caminho, "wb");
    if (!f) return 0;
    int ok = fwrite(rom, 1, sizeof(rom), f) == sizeof(rom);
    fclose(f);
    return ok;
}

/* Game Boy: limpa a VRAM e pinta o fundo inteiro com a cor 0 da paleta.
   GB usa BGP (cinza claro); GBC define a cor 0 da paleta 0 (azulada).
   O logo da Nintendo nao e incluido: o gambatte nao executa a boot ROM. */
static int gerar_rom_gb(const char *caminho, int colorido) {
    static const unsigned char inicio[] = {
        0xF3, 0x31, 0xFE, 0xFF,                   /* DI; LD SP,$FFFE */
        0xF0, 0x44, 0xFE, 0x90, 0x38, 0xFA,       /* espera LY >= 144 */
        0xAF, 0xE0, 0x40,                         /* desliga o LCD */
        0x21, 0x00, 0x80,                         /* HL = $8000 */
        0xAF, 0x22, 0x7C, 0xFE, 0xA0, 0x20, 0xF9  /* zera ate $9FFF */
    };
    static const unsigned char paleta_gb[] = {0x3E, 0x01, 0xE0, 0x47};
    static const unsigned char paleta_gbc[] = {
        0x3E, 0x80, 0xE0, 0x68,                   /* indice 0, auto-incremento */
        0x3E, 0x86, 0xE0, 0x69, 0x3E, 0x71, 0xE0, 0x69
    };
    static const unsigned char fim[] = {
        0x3E, 0x91, 0xE0, 0x40,                   /* liga LCD e fundo */
        0x18, 0xFE                                /* laco */
    };
    static unsigned char rom[32768];
    memset(rom, 0, sizeof(rom));
    rom[0x101] = 0xC3; rom[0x102] = 0x50; rom[0x103] = 0x01; /* JP $0150 */
    memcpy(rom + 0x134, "FOFITA", 6);
    rom[0x143] = colorido ? 0x80 : 0x00;
    size_t p = 0x150;
    memcpy(rom + p, inicio, sizeof(inicio)); p += sizeof(inicio);
    if (colorido) { memcpy(rom + p, paleta_gbc, sizeof(paleta_gbc)); p += sizeof(paleta_gbc); }
    else { memcpy(rom + p, paleta_gb, sizeof(paleta_gb)); p += sizeof(paleta_gb); }
    memcpy(rom + p, fim, sizeof(fim));
    unsigned char soma = 0;
    for (int i = 0x134; i <= 0x14C; ++i) soma = (unsigned char)(soma - rom[i] - 1);
    rom[0x14D] = soma;
    FILE *f = fopen(caminho, "wb");
    if (!f) return 0;
    int ok = fwrite(rom, 1, sizeof(rom), f) == sizeof(rom);
    fclose(f);
    return ok;
}

/* Roda o jogo e devolve a imagem apresentada na janela (RGBA). */
static unsigned char *capturar(const char *nucleo, const char *console,
                               const char *rom, int modo, int *w, int *h) {
    video_shader = modo;
    shader_limpar_falha();
    if (!init_core(nucleo) || !load_game(rom)) {
        VERIFICAR(0, "carregar nucleo/ROM");
        close_core();
        return NULL;
    }
    descartar_textura_jogo();
    configurar_video_jogo();
    for (int i = 0; i < 30; ++i) run_core();
    int jw = 0, jh = 0;
    if (!textura_jogo) { VERIFICAR(0, "nucleo nao entregou video"); close_core(); return NULL; }
    SDL_QueryTexture(textura_jogo, NULL, NULL, &jw, &jh);
    *w = jw * 3; *h = jh * 3;
    SDL_SetWindowSize(window, *w, *h);
    SDL_Event evento;
    for (int i = 0; i < 20; ++i) {
        while (SDL_PollEvent(&evento)) {}
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
        SDL_Delay(10);
    }
    unsigned char *px = malloc((size_t)*w * *h * 4);
    for (int i = 0; i < 60; ++i) {
        SDL_PumpEvents();
        run_core();
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        game_video_desenhar(console);
        if (i == 59) {
            int ow = 0, oh = 0;
            SDL_GetRendererOutputSize(renderer, &ow, &oh);
            VERIFICAR(ow == *w && oh == *h, "janela %dx%d", ow, oh);
            VERIFICAR(SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_RGBA32,
                                           px, *w * 4) == 0, "%s", SDL_GetError());
        }
        SDL_RenderPresent(renderer);
        limpar_audio();
    }
    VERIFICAR(!shader_falhou(), "shader falhou: %s", shader_ultimo_erro());
    close_core();
    descartar_textura_jogo();
    return px;
}

static int divergentes(const unsigned char *px, int w, int h, const unsigned char *cor,
                       int com_grade) {
    int ruins = 0;
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        const double tom[3] = {1.0, 0.9, 0.72};
        double linha = com_grade ? 1.0 - 0.5 * cobertura_grade(y,h/3,h) : 1.0;
        double coluna = com_grade ? 1.0 - 0.25 * cobertura_grade(x,w/3,w) : 1.0;
        for (int k = 0; k < 3; ++k) {
            int esperado = (int)(cor[k] * (com_grade ? tom[k] * linha * coluna : 1.0) + 0.5);
            if (abs(px[(y * w + x) * 4 + k] - esperado) > 3) { ++ruins; break; }
        }
    }
    return ruins;
}

/* Executar o backend e a Visual Engine juntos usando a mesma ROM real:
   o menu rapido deve preservar a sessao e salvar miniaturas sem overlays. */
static void testar_sessao_integrada(const char *nucleo,const char *console,const char *rom) {
    size_t n=0;
    const ConsoleConfig *all=console_registry_get_all(&n), *cfg=NULL;
    for(size_t i=0;i<n;++i) if(!strcmp(all[i].id,console)) cfg=&all[i];
    char *profile=SDL_GetPrefPath("TupiniKitten","Fofita");
    VERIFICAR(cfg && profile,"registro e perfil da sessao");
    if(!cfg || !profile) { SDL_free(profile); return; }
    video_shader=SHADER_SLANG_TESTE;
    shader_limpar_falha();
    bool started=game_session_start(nucleo,rom);
    VERIFICAR(started,"abrir sessao integrada");
    if(!started) { game_session_stop(); SDL_free(profile); return; }
    configurar_video_jogo();
    pausar_audio(false);
    for(int i=0;i<30;++i) game_session_run_frame();
    game_video_desenhar(console);
    VERIFICAR(textura_jogo && !shader_falhou(),"video e shader na sessao real");
    VERIFICAR(game_session_set_paused(true),"pausar jogo");
    pausar_audio(true);
    VERIFICAR(game_session_matches(nucleo,rom),"identidade da sessao preservada");
    for(unsigned slot=1;slot<=FOFITA_STATE_SLOTS;++slot) {
        VERIFICAR(game_session_save_state_slot(slot)==STATE_IO_OK,"salvar slot %u",slot);
        VERIFICAR(state_thumbnail_capture(slot),"miniatura do slot %u",slot);
        SDL_Texture *mini=state_thumbnail_load(slot,renderer);
        VERIFICAR(mini!=NULL,"carregar miniatura %u",slot);
        if(mini) SDL_DestroyTexture(mini);
    }
    VERIFICAR(ui_texto_init(renderer),"fonte do menu rapido");
    VERIFICAR(ui_shapes_icon(renderer,"gamepad",(SDL_Rect){0,0,34,34},
                             (SDL_Color){255,255,255,255}),"ícone de controle do pacote");
    ui_quick_menu_open(cfg,nucleo,profile);
    VERIFICAR(ui_quick_menu_is_open(),"menu rapido aberto sobre sessao pausada");
    ui_quick_menu_draw(renderer);
    VERIFICAR(ui_quick_menu_key(SDLK_RETURN)==UI_QUICK_RESUME,"continuar pelo menu rapido");
    ui_quick_menu_open(cfg,nucleo,profile);
    for(int i=0;i<3;++i) ui_quick_menu_key(SDLK_DOWN);
    VERIFICAR(ui_quick_menu_key(SDLK_RETURN)==UI_QUICK_NONE,"abrir configuração do console");
    VERIFICAR(ui_quick_menu_key(SDLK_RETURN)==UI_QUICK_REMAP,"acessar remapeamento do console ativo");
    VERIFICAR(game_session_set_paused(false),"retomar sessao");
    pausar_audio(false);
    game_session_run_frame();
    VERIFICAR(game_session_state()==GAME_SESSION_PLAYING && textura_jogo,"jogo continua");
    game_session_stop();
    descartar_textura_jogo();
    started=game_session_start(nucleo,rom);
    VERIFICAR(started,"reabrir jogo");
    if(started) {
        /* O frontend roda o primeiro quadro antes de consultar savestates. */
        game_session_run_frame();
        VERIFICAR(game_session_set_paused(true),"pausar jogo reaberto");
        for(unsigned slot=1;slot<=FOFITA_STATE_SLOTS;++slot) {
            StateIOResult status=game_session_state_slot_status(slot);
            VERIFICAR(status==STATE_IO_OK,"slot persistiu %u (%s)",slot,
                      state_io_description(status));
        }
        ui_quick_menu_open(cfg,nucleo,profile);
        ui_quick_menu_key(SDLK_DOWN);
        ui_quick_menu_key(SDLK_DOWN);
        ui_quick_menu_key(SDLK_RETURN);
        VERIFICAR(ui_quick_menu_key(SDLK_RETURN)==UI_QUICK_RESUME,"carregar slot pelo menu rapido");
    }
    ui_quick_menu_close();
    game_session_stop();
    ui_texto_fechar();
    descartar_textura_jogo();
    limpar_audio();
    pausar_audio(false);
    SDL_free(profile);
}

static void testar_favorito_menu_rapido(const char *nucleo) {
    const char *rom="roms/nes/fofita_test_favorito.nes";
    if(!gerar_rom_nes(rom)) {
        VERIFICAR(0,"criar ROM para teste de favoritos");
        return;
    }
    remove("fofita_favoritos.cfg");
    init_carousel();
    bool iniciou=game_session_start(nucleo,rom);
    VERIFICAR(iniciou,"iniciar jogo para menu rápido");
    if(iniciou) {
        VERIFICAR(game_session_set_paused(true),"pausar jogo para favoritar");
        const ConsoleConfig *nes=console_registry_find_by_extension(".nes");
        ui_quick_menu_open(nes,nucleo,NULL);
        for(int i=0;i<4;++i) ui_quick_menu_key(SDLK_DOWN);
        VERIFICAR(ui_quick_menu_key(SDLK_RETURN)==UI_QUICK_NONE &&
                  ui_quick_menu_is_open() && game_favorites_contains(rom),
                  "favoritar a ROM ativa no menu rápido");
        VERIFICAR(ui_quick_menu_key(SDLK_RETURN)==UI_QUICK_NONE &&
                  !game_favorites_contains(rom),"remover favorito no menu rápido");
        ui_quick_menu_close();
        game_session_stop();
    }
    fechar_carousel();
    remove(rom);
    remove("fofita_favoritos.cfg");
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "uso: %s nes|gb|gbc nucleo dir_tmp\n", argv[0]); return 2; }
    const char *console = argv[1], *nucleo = argv[2];
    VERIFICAR(!init_core(NULL), "core NULL rejeitado");
    VERIFICAR(!init_core("cores/../fceumm_libretro.dll"), "travessia rejeitada");
    VERIFICAR(!init_core("fceumm_libretro.dll"), "nome sem pasta rejeitado");
    VERIFICAR(!init_core("cores/ausente_fofita.dll"), "core ausente rejeitado");
    VERIFICAR(!init_core("C:/Windows/System32/kernel32.dll"), "caminho externo rejeitado");
    int nes = !strcmp(console, "nes"), gbc = !strcmp(console, "gbc");
    if (!nes && !gbc && strcmp(console, "gb")) return 2;
    SDL_SetMainReady();
    char rom[1024];
    snprintf(rom, sizeof(rom), "%s/fundo.%s", argv[3], console);
    if (!(nes ? gerar_rom_nes(rom) : gerar_rom_gb(rom, gbc))) return 2;
    bool sem_audio=argc==5 && strcmp(argv[4],"--sem-audio")==0;
    if(sem_audio && SDL_setenv("SDL_AUDIODRIVER","fofita-sem-dispositivo",1)!=0) return 2;
    if (!init_video_audio()) { fprintf(stderr, "%s\n", SDL_GetError()); return 2; }
    bool sonda_audio=argc==5 && strcmp(argv[4],"--sonda-audio")==0;
    if(sem_audio || sonda_audio) {
        VERIFICAR(game_session_start(nucleo,rom), "sessao inicia na sonda de audio");
        VERIFICAR(audio_core_disponivel()!=sem_audio, "estado esperado do dispositivo");
        pausar_audio(false);
        for(int i=0;i<3;++i) game_session_run_frame();
        VERIFICAR(textura_jogo!=NULL, "core produz quadro na sonda de audio");
        game_session_stop();
        remove(rom);
        fechar_video_audio();
        char label[64];
        snprintf(label,sizeof(label),"test_core %s %s",console,sem_audio?"sem audio":"sonda audio");
        return testes_resumo(label);
    }
    VERIFICAR(!load_game(rom), "ROM sem core rejeitada");
    close_core(); run_core();
    if(init_core(nucleo)) {
        VERIFICAR(!init_core(nucleo), "inicializacao duplicada rejeitada");
        VERIFICAR(!load_game(NULL), "ROM NULL rejeitada");
        VERIFICAR(!load_game(""), "caminho vazio rejeitado");
        char invalida[1024];
        snprintf(invalida,sizeof(invalida),"%s/invalida.bin",argv[3]);
        FILE *f=fopen(invalida,"wb");
        if(!f) return 2;
        fclose(f);
        VERIFICAR(!load_game(invalida), "ROM vazia rejeitada");
        f=fopen(invalida,"wb");
        if(!f) return 2;
        int grande=fseek(f,32L*1024L*1024L,SEEK_SET)==0 && fputc(0,f)!=EOF;
        if(fclose(f)!=0 || !grande) return 2;
        VERIFICAR(!load_game(invalida), "ROM acima do teto rejeitada");
        remove(invalida);
        VERIFICAR(load_game(rom), "ROM valida apos falhas");
        VERIFICAR(!load_game(rom), "segundo jogo simultaneo rejeitado");
        VERIFICAR(!init_core(nucleo), "core duplicado durante a partida rejeitado");
        VERIFICAR(!init_core("cores/ausente_fofita.dll"), "troca de core ativo rejeitada");
        descartar_textura_jogo();
        for (int i = 0; i < 3; ++i) run_core();
        VERIFICAR(textura_jogo != NULL, "partida preservada apos tentativa de troca");
        close_core(); close_core(); run_core();
        descartar_textura_jogo(); limpar_audio();
    } else VERIFICAR(0,"core para testes negativos");
    SDL_RendererInfo info;
    SDL_GetRendererInfo(renderer, &info);
    printf("SDL_Renderer padrao do app: %s\n", info.name);
    video_proporcao = 1;
    video_escala = 2;

    int w = 0, h = 0;
    unsigned char *base = capturar(nucleo, console, rom, SHADER_NENHUM, &w, &h);
    unsigned char cor[3] = {0};
    if (base) {
        memcpy(cor, base + ((h / 2) * w + w / 2) * 4, 3);
        printf("nucleo %s %dx%d, cor de fundo %d,%d,%d\n", console, w / 3, h / 3,
               cor[0], cor[1], cor[2]);
        /* A cor esperada confirma que a ROM de teste realmente executou. */
        if (nes)
            VERIFICAR(cor[0] > 60 && cor[0] > cor[1] && cor[0] > cor[2], "fundo avermelhado");
        else if (gbc)
            VERIFICAR(cor[2] > 120 && cor[2] > cor[1] && cor[1] > cor[0], "fundo azulado");
        else
            VERIFICAR(cor[0] > 100 && cor[0] < 230 && abs(cor[0] - cor[1]) < 12 &&
                      abs(cor[1] - cor[2]) < 12, "fundo cinza claro");
        VERIFICAR(divergentes(base, w, h, cor, 0) == 0, "sem shader: imagem uniforme");
    }
    /* Duas sessoes: tambem cobre fechar e reabrir o jogo com o shader. */
    for (int rodada = 0; rodada < 2; ++rodada) {
        int sw = 0, sh = 0;
        unsigned char *s = capturar(nucleo, console, rom, SHADER_SLANG_TESTE, &sw, &sh);
        if (s && base && sw == w && sh == h) {
            int ruins = divergentes(s, w, h, cor, 1);
            VERIFICAR(ruins == 0, "slang (sessao %d): %d pixels divergentes", rodada, ruins);
        } else VERIFICAR(0, "sem captura Slang");
        free(s);
    }
    int pw = 0, ph = 0;
    unsigned char *p = capturar(nucleo, console, rom, SHADER_PASSTHROUGH, &pw, &ph);
    if (p && pw == w && ph == h)
        VERIFICAR(divergentes(p, w, h, cor, 0) == 0, "passthrough alterou a imagem");
    else VERIFICAR(0, "sem captura passthrough");
    free(p);
    free(base);
    testar_sessao_integrada(nucleo,console,rom);
    if(nes) testar_favorito_menu_rapido(nucleo);
    remove(rom);
    fechar_video_audio();
    char nome[32];
    snprintf(nome, sizeof(nome), "test_core %s", console);
    return testes_resumo(nome);
}
