/* Execucao REAL na GPU (ou em OpenGL por software no CI): Slang pelo
   librashader, passthrough e o caminho completo game_video -> SDL_Renderer.
   Uso: test_gpu <driver SDL_Renderer> <librashader> <preset.slangp> <dir_tmp>
   Codigo 77: driver de renderizacao indisponivel (teste pulado). */
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <stdlib.h>
#include <string.h>
#include "../shader_manager.h"
#include "../game_video.h"
#include "../video_config.h"
#include "test_util.h"
#include "test_grade.h"

SDL_Renderer *renderer; /* usado por game_video.c */
static SDL_Window *janela;
static const char *lib_path, *preset_ok;

typedef struct { int w, h, pitch; Uint32 fmt; unsigned char *dados; } Quadro;

/* Quatro quadrantes distintos: detecta inversao vertical ou horizontal e
   troca de canais. */
static void cor_fonte(int x, int y, int w, int h, int c[3]) {
    int direita = x >= w / 2, baixo = y >= h / 2;
    c[0] = (!direita && !baixo) || (direita && baixo) ? 255 : 0;
    c[1] = (direita && !baixo) || (direita && baixo) ? 255 : 0;
    c[2] = (!direita && baixo) || (direita && baixo) ? 255 : 0;
}

static Quadro criar_quadro(int w, int h, Uint32 fmt) {
    Quadro q = {w, h, (w + 7) * (int)SDL_BYTESPERPIXEL(fmt), fmt, NULL};
    unsigned char *rgba = malloc((size_t)w * h * 4);
    q.dados = malloc((size_t)q.pitch * h);
    memset(q.dados, 0x5A, (size_t)q.pitch * h);
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        int c[3];
        cor_fonte(x, y, w, h, c);
        unsigned char *p = rgba + (y * w + x) * 4;
        p[0] = c[0]; p[1] = c[1]; p[2] = c[2]; p[3] = 255;
    }
    SDL_ConvertPixels(w, h, SDL_PIXELFORMAT_RGBA32, rgba, w * 4, fmt, q.dados, q.pitch);
    free(rgba);
    return q;
}

/* modo 0: imagem original ampliada; 1: efeito do preset de teste.
   Retorna a quantidade de pixels fora da tolerancia. */
static int comparar(const unsigned char *px, int sw, int sh, int fw, int fh,
                    int modo, const char *rotulo) {
    int ruins = 0;
    for (int y = 0; y < sh; ++y) for (int x = 0; x < sw; ++x) {
        int c[3];
        /* O nearest pode escolher qualquer vizinho na fronteira exata. */
        if ((2*x+1)*fw == sw*(fw/2)*2 || (2*y+1)*fh == sh*(fh/2)*2) continue;
        cor_fonte((int)(((2.0*x+1)*fw)/(2*sw)),
                  (int)(((2.0*y+1)*fh)/(2*sh)), fw, fh, c);
        double fator[3] = {1, 1, 1};
        if (modo == 1) {
            double linha = 1.0 - 0.5 * cobertura_grade(y, fh, sh);
            double coluna = 1.0 - 0.25 * cobertura_grade(x, fw, sw);
            fator[0] = 1.0 * linha * coluna;
            fator[1] = 0.9 * linha * coluna;
            fator[2] = 0.72 * linha * coluna;
        }
        for (int k = 0; k < 3; ++k) {
            int esperado = (int)(c[k] * fator[k] + 0.5);
            if (abs(px[(y * sw + x) * 4 + k] - esperado) > 3) {
                if (!ruins)
                    fprintf(stderr, "%s: 1o desvio em %d,%d canal %d: %d (esperado %d)\n",
                            rotulo, x, y, k, px[(y * sw + x) * 4 + k], esperado);
                ++ruins;
                break;
            }
        }
    }
    return ruins;
}

static void slang_direto(int w, int h, Uint32 fmt, int escala) {
    Quadro q = criar_quadro(w, h, fmt);
    SDL_Window *jan_antes = SDL_GL_GetCurrentWindow();
    SDL_GLContext ctx_antes = SDL_GL_GetCurrentContext();
    const unsigned char *r = shader_slang_processar(q.dados, w, h, q.pitch, fmt,
                                                    w * escala, h * escala);
    VERIFICAR(r != NULL, "slang %dx%d %s: %s", w, h, SDL_GetPixelFormatName(fmt),
              shader_ultimo_erro());
    VERIFICAR(SDL_GL_GetCurrentContext() == ctx_antes &&
              (!ctx_antes || SDL_GL_GetCurrentWindow() == jan_antes),
              "contexto GL anterior nao foi restaurado");
    if (r) {
        char rotulo[120];
        snprintf(rotulo, sizeof(rotulo), "slang %dx%d %s %dx", w, h,
                 SDL_GetPixelFormatName(fmt), escala);
        int ruins = comparar(r, w * escala, h * escala, w, h, 1, rotulo);
        VERIFICAR(ruins == 0, "%s: %d pixels divergentes", rotulo, ruins);
        printf("  ok: %s\n", rotulo);
    }
    free(q.dados);
}

/* Fundo branco: evidencia batimentos da grade sem depender da ROM. */
static void testar_grade_fracionaria(void) {
    Quadro q = criar_quadro(160, 144, SDL_PIXELFORMAT_RGB565);
    memset(q.dados, 255, (size_t)q.pitch * q.h);
    const int tamanhos[][2] = {{536,480},{666,599},{940,846},{988,900},
                               {320,240},{127,113},{640,576}};
    for (size_t i = 0; i < sizeof(tamanhos)/sizeof(tamanhos[0]); ++i) {
        int w = tamanhos[i][0], h = tamanhos[i][1];
        const unsigned char *r = shader_slang_processar(q.dados, q.w, q.h, q.pitch, q.fmt, w, h);
        VERIFICAR(r != NULL, "grade %dx%d: %s", w, h, shader_ultimo_erro());
        if (!r) continue;
        int ruins = 0;
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            double f = (1.0 - 0.5*cobertura_grade(y,q.h,h)) *
                       (1.0 - 0.25*cobertura_grade(x,q.w,w));
            const double tom[] = {1.0,0.9,0.72};
            for (int k=0;k<3;++k) if (abs(r[(y*w+x)*4+k]-(int)(255*tom[k]*f+0.5))>3) {
                ++ruins; break;
            }
        }
        VERIFICAR(ruins == 0, "grade fracionaria %dx%d: %d pixels divergentes", w,h,ruins);
    }
    free(q.dados);
}

static void testar_falha_preset(const char *preset, const char *rotulo) {
    Quadro q = criar_quadro(160, 144, SDL_PIXELFORMAT_RGB565);
    shader_fechar();
    shader_limpar_falha();
    shader_slang_definir_caminhos(lib_path, preset);
    const void *r = shader_slang_processar(q.dados, q.w, q.h, q.pitch, q.fmt, 640, 576);
    VERIFICAR(r == NULL && shader_falhou() && shader_ultimo_erro()[0],
              "%s deveria falhar com mensagem", rotulo);
    printf("  falha controlada (%s): %s\n", rotulo, shader_ultimo_erro());
    shader_fechar();
    shader_limpar_falha();
    shader_slang_definir_caminhos(lib_path, preset_ok);
    free(q.dados);
}

static void escrever(const char *caminho, const char *texto) {
    FILE *f = fopen(caminho, "wb");
    VERIFICAR(f != NULL, "criar %s", caminho);
    if (f) { fputs(texto, f); fclose(f); }
}

static void testar_slang(const char *dir) {
    video_shader = SHADER_SLANG_TESTE;
    shader_slang_definir_caminhos(lib_path, preset_ok);
    const Uint32 formatos[] = {SDL_PIXELFORMAT_RGB555, SDL_PIXELFORMAT_RGB565,
                               SDL_PIXELFORMAT_ARGB8888};
    for (int i = 0; i < 3; ++i) slang_direto(160, 144, formatos[i], 4);
    slang_direto(160, 144, SDL_PIXELFORMAT_RGB565, 3);  /* muda so a saida */
    slang_direto(256, 240, SDL_PIXELFORMAT_RGB565, 3);  /* muda a entrada */
    slang_direto(160, 144, SDL_PIXELFORMAT_RGB565, 8);
    testar_grade_fracionaria();

    /* Muitos quadros seguidos: estabilidade e medida de referencia. */
    Quadro q = criar_quadro(256, 240, SDL_PIXELFORMAT_RGB565);
    Uint64 t0 = SDL_GetPerformanceCounter();
    int ok = 0;
    for (int i = 0; i < 700; ++i)
        ok += shader_slang_processar(q.dados, q.w, q.h, q.pitch, q.fmt, 768, 720) != NULL;
    printf("  700 quadros 256x240->768x720: %.2f ms/quadro\n",
           (SDL_GetPerformanceCounter() - t0) * 1000.0 / SDL_GetPerformanceFrequency() / 700);
    VERIFICAR(ok == 700, "quadros processados: %d", ok);
    free(q.dados);

    /* Ciclos de abrir/fechar jogo. */
    for (int i = 0; i < 5; ++i) {
        shader_fechar();
        slang_direto(160, 144, SDL_PIXELFORMAT_RGB565, 4);
    }

    char caminho[1024], shader[1024];
    snprintf(caminho, sizeof(caminho), "%s/nao_existe.slangp", dir);
    testar_falha_preset(caminho, "preset ausente");
    snprintf(caminho, sizeof(caminho), "%s/vazio.slangp", dir);
    escrever(caminho, "isto nao e um preset\n");
    testar_falha_preset(caminho, "preset invalido");
    snprintf(shader, sizeof(shader), "%s/quebrado.slang", dir);
    escrever(shader, "#version 450\n#pragma stage vertex\nvoid main(){ erro de sintaxe }\n"
                     "#pragma stage fragment\nvoid main(){}\n");
    snprintf(caminho, sizeof(caminho), "%s/quebrado.slangp", dir);
    escrever(caminho, "shaders = 1\nshader0 = quebrado.slang\n");
    testar_falha_preset(caminho, "shader com erro de sintaxe");
    slang_direto(160, 144, SDL_PIXELFORMAT_RGB565, 4); /* recuperacao */
}

static void testar_passthrough(void) {
    shader_fechar();
    shader_limpar_falha();
    video_shader = SHADER_PASSTHROUGH;
    const Uint32 formatos[] = {SDL_PIXELFORMAT_RGB555, SDL_PIXELFORMAT_RGB565,
                               SDL_PIXELFORMAT_ARGB8888};
    for (int i = 0; i < 3; ++i) {
        Quadro q = criar_quadro(160, 144, formatos[i]);
        int pitch = 0;
        const void *r = shader_processar(q.dados, q.w, q.h, q.pitch, q.fmt, &pitch);
        VERIFICAR(r != NULL, "passthrough: %s", shader_ultimo_erro());
        if (r) {
            unsigned char *rgba = malloc(160 * 144 * 4);
            SDL_ConvertPixels(160, 144, q.fmt, r, pitch, SDL_PIXELFORMAT_RGBA32, rgba, 640);
            VERIFICAR(comparar(rgba, 160, 144, 160, 144, 0, "passthrough") == 0,
                      "passthrough alterou a imagem");
            free(rgba);
        }
        free(q.dados);
    }
    shader_fechar();
}

/* Processa eventos e apresenta quadros, como o loop principal, ate o renderer
   ver o novo tamanho. O renderer "software" do sdl2-compat so atualiza o
   tamanho de saida depois de um SDL_RenderPresent. */
static void esperar_janela(int w, int h) {
    SDL_Event e;
    int ow = 0, oh = 0;
    for (int i = 0; i < 100; ++i) {
        while (SDL_PollEvent(&e)) {}
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
        SDL_GetRendererOutputSize(renderer, &ow, &oh);
        if (i >= 3 && ow == w && oh == h) return;
        SDL_Delay(10);
    }
    int jw = 0, jh = 0;
    SDL_GetWindowSize(janela, &jw, &jh);
    SDL_version v;
    SDL_GetVersion(&v);
    fprintf(stderr, "SDL %d.%d.%d: janela %dx%d, saida do renderer %dx%d\n",
            v.major, v.minor, v.patch, jw, jh, ow, oh);
}

/* Desenha como o loop principal e confere o que chegou ao SDL_Renderer. */
static void conferir_tela(int fw, int fh, int escala, int modo, const char *rotulo) {
    int w = fw * escala, h = fh * escala, ow = 0, oh = 0;
    SDL_SetWindowSize(janela, w, h);
    esperar_janela(w, h);
    SDL_GetRendererOutputSize(renderer, &ow, &oh);
    VERIFICAR(ow == w && oh == h, "%s: janela %dx%d (esperado %dx%d)", rotulo, ow, oh, w, h);
    if (ow != w || oh != h) return;
    int falhas_antes = testes_falhos;
    unsigned char *px = malloc((size_t)w * h * 4);
    for (int vez = 0; vez < 2; ++vez) { /* 2a vez: quadro repetido (dupe) */
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        if (vez) retro_video_refresh_cb(NULL, fw, fh, 0);
        game_video_desenhar("gb");
        VERIFICAR(SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_RGBA32, px, w * 4) == 0,
                  "ler tela: %s", SDL_GetError());
        int ruins = comparar(px, w, h, fw, fh, modo, rotulo);
        VERIFICAR(ruins == 0, "%s (vez %d): %d pixels divergentes", rotulo, vez, ruins);
        SDL_RenderPresent(renderer);
    }
    if (testes_falhos == falhas_antes) printf("  tela ok: %s\n", rotulo);
    free(px);
}

static void enviar_ao_video(int w, int h) {
    Quadro q = criar_quadro(w, h, SDL_PIXELFORMAT_RGB565);
    formato_de_cor = (int)q.fmt;
    retro_video_refresh_cb(q.dados, w, h, (size_t)q.pitch);
    /* O ponteiro do core deixa de valer apos o callback. */
    memset(q.dados, 0, (size_t)q.pitch * h);
    free(q.dados);
}

static void conferir_widescreen(const char *rotulo, int efeito, int modo) {
    video_proporcao = modo;
    SDL_SetWindowSize(janela,640,360);
    esperar_janela(640,360);
    SDL_SetRenderDrawColor(renderer,0,0,0,255);
    SDL_RenderClear(renderer);
    game_video_desenhar("gb");
    unsigned char px[4]={0};
    SDL_Rect ponto={5,250,1,1};
    VERIFICAR(SDL_RenderReadPixels(renderer,&ponto,SDL_PIXELFORMAT_RGBA32,px,4)==0 &&
              px[0]<10 && px[1]<10 && px[2]>60,
              "%s: lateral esquerda preenchida (%u,%u,%u)",rotulo,px[0],px[1],px[2]);
    ponto.x=635;
    VERIFICAR(SDL_RenderReadPixels(renderer,&ponto,SDL_PIXELFORMAT_RGBA32,px,4)==0 &&
              px[0]>60 && px[1]>60 && px[2]>60,"%s: lateral direita preenchida",rotulo);
    ponto.x=310; ponto.y=70;
    VERIFICAR(SDL_RenderReadPixels(renderer,&ponto,SDL_PIXELFORMAT_RGBA32,px,4)==0 &&
              px[0]>60 && px[1]<10 && px[2]<10,"%s: centro preservado",rotulo);
    if (efeito) VERIFICAR(!shader_falhou(),"%s: shader ativo",rotulo);
    VERIFICAR(SDL_GetRenderTarget(renderer)==NULL,"%s: alvo restaurado",rotulo);
    SDL_RenderPresent(renderer);
    video_proporcao = VIDEO_PROP_QUADRADOS;
}

/* Full-frame coverage: a white source cannot produce black holes with
   the current warm tint + grid preset, even at fractional wide sizes. */
static void testar_cobertura_wide(int modo) {
    video_proporcao=modo;
    video_shader=SHADER_SLANG_TESTE;
    Quadro q=criar_quadro(160,144,SDL_PIXELFORMAT_RGB565);
    memset(q.dados,255,(size_t)q.pitch*q.h);
    formato_de_cor=(int)q.fmt;
    retro_video_refresh_cb(q.dados,q.w,q.h,q.pitch);
    SDL_SetWindowSize(janela,640,360);
    esperar_janela(640,360);
    unsigned char *px=malloc(640u*360u*4u);
    VERIFICAR(px!=NULL,"buffer cobertura");
    if (px) {
        for(int i=0;i<3;i++) {
            retro_video_refresh_cb(q.dados,q.w,q.h,q.pitch);
            SDL_SetRenderDrawColor(renderer,0,0,0,255);
            SDL_RenderClear(renderer);
            game_video_desenhar("gb");
            int ok=SDL_RenderReadPixels(renderer,NULL,SDL_PIXELFORMAT_RGBA32,px,640*4)==0;
            int ruins=0;
            if(ok) for(int j=0;j<640*360;j++)
                if(px[j*4]<60 || px[j*4+1]<50 || px[j*4+2]<40) ++ruins;
            VERIFICAR(ok && !ruins && !shader_falhou(),"cobertura wide %d frame %d: %d pixels escuros",modo,i,ruins);
            SDL_RenderPresent(renderer);
        }
        free(px);
    }
    free(q.dados);
    video_proporcao=VIDEO_PROP_QUADRADOS;
    descartar_textura_jogo();
}

static void testar_pipeline(const char *dir) {
    video_proporcao = 1; /* pixels quadrados: escala exata */
    video_escala = 2;
    video_filtro = 0;
    shader_slang_definir_caminhos(lib_path, preset_ok);

    descartar_textura_jogo(); shader_limpar_falha();
    video_shader = SHADER_NENHUM;
    enviar_ao_video(160, 144);
    conferir_tela(160, 144, 4, 0, "sem shader");
    SDL_Texture *anterior = textura_jogo;
    Uint16 invalido = 0;
    retro_video_refresh_cb(&invalido, 160, 144, 2);
    retro_video_refresh_cb(&invalido, 0, 144, 2);
    retro_video_refresh_cb(&invalido, 5000, 144, 10000);
    retro_video_refresh_cb(&invalido, 160, 144, SIZE_MAX);
    VERIFICAR(textura_jogo == anterior, "quadros invalidos preservam textura");
    conferir_tela(160, 144, 4, 0, "apos quadros invalidos");
    Quadro outro = criar_quadro(160,144,SDL_PIXELFORMAT_ARGB8888);
    formato_de_cor = (int)outro.fmt;
    retro_video_refresh_cb(outro.dados,160,144,(size_t)outro.pitch);
    free(outro.dados);
    Uint32 fmt_real = 0;
    VERIFICAR(SDL_QueryTexture(textura_jogo,&fmt_real,NULL,NULL,NULL)==0 && fmt_real==SDL_PIXELFORMAT_ARGB8888, "mudanca de formato sem mudar resolucao");
    conferir_tela(160,144,4,0,"apos mudanca de formato");
    video_filtro = VIDEO_FILTRO_NITIDO;
    conferir_widescreen("adaptativo nitido",0,VIDEO_PROP_ADAPTATIVO);
    conferir_widescreen("convencional nitido",0,VIDEO_PROP_CONVENCIONAL);
    video_filtro = VIDEO_FILTRO_SUAVE;
    conferir_widescreen("adaptativo suave",0,VIDEO_PROP_ADAPTATIVO);
    conferir_widescreen("convencional suave",0,VIDEO_PROP_CONVENCIONAL);
    video_filtro = VIDEO_FILTRO_SHARP;
    conferir_widescreen("adaptativo sharp",0,VIDEO_PROP_ADAPTATIVO);
    conferir_widescreen("convencional sharp",0,VIDEO_PROP_CONVENCIONAL);
    conferir_tela(160, 144, 4, 0, "sharp inteiro");
    SDL_SetWindowSize(janela, 535, 482);
    esperar_janela(535, 482);
    SDL_SetRenderDrawColor(renderer,0,0,0,255);
    SDL_RenderClear(renderer);
    game_video_desenhar("gb");
    VERIFICAR(SDL_GetRenderTarget(renderer)==NULL, "sharp restaurou alvo");
    unsigned char px[4] = {0};
    SDL_Rect amostra={100,100,1,1};
    VERIFICAR(SDL_RenderReadPixels(renderer,&amostra,SDL_PIXELFORMAT_RGBA32,px,4)==0 && px[0]>250 && px[1]<5, "sharp preserva interior vermelho");
    amostra.x=267;
    VERIFICAR(SDL_RenderReadPixels(renderer,&amostra,SDL_PIXELFORMAT_RGBA32,px,4)==0, "sharp le transicao");
    printf("  sharp fracionario borda: %u,%u,%u\n",px[0],px[1],px[2]);
    if (SDL_RenderTargetSupported(renderer))
        VERIFICAR(px[0]>70 && px[0]<185 && px[1]>70 && px[1]<185, "sharp interpola borda central: %u,%u",px[0],px[1]);
    SDL_RenderPresent(renderer);
    video_filtro = VIDEO_FILTRO_NITIDO;

    descartar_textura_jogo(); shader_limpar_falha();
    video_shader = SHADER_SLANG_TESTE;
    enviar_ao_video(160, 144);
    conferir_tela(160, 144, 4, 1, "slang 4x");
    conferir_widescreen("adaptativo slang",1,VIDEO_PROP_ADAPTATIVO);
    conferir_widescreen("convencional slang",1,VIDEO_PROP_CONVENCIONAL);
    video_filtro = VIDEO_FILTRO_SHARP;
    conferir_widescreen("adaptativo slang com preferencia sharp",1,VIDEO_PROP_ADAPTATIVO);
    conferir_widescreen("convencional slang com preferencia sharp",1,VIDEO_PROP_CONVENCIONAL);
    video_filtro = VIDEO_FILTRO_NITIDO;
    conferir_tela(160, 144, 3, 1, "slang apos redimensionar");
    enviar_ao_video(256, 240); /* core muda a resolucao durante o jogo */
    conferir_tela(256, 240, 3, 1, "slang apos mudar resolucao");

    descartar_textura_jogo(); shader_limpar_falha();
    char caminho[1024];
    snprintf(caminho, sizeof(caminho), "%s/nao_existe.slangp", dir);
    shader_slang_definir_caminhos(lib_path, caminho);
    enviar_ao_video(160, 144);
    conferir_tela(160, 144, 4, 0, "fallback com preset quebrado");
    VERIFICAR(shader_falhou(), "falha deve ser sinalizada ao menu");

    descartar_textura_jogo(); shader_limpar_falha();
    shader_slang_definir_caminhos(lib_path, preset_ok);
    enviar_ao_video(160, 144);
    conferir_tela(160, 144, 4, 1, "slang no jogo seguinte");

    descartar_textura_jogo(); shader_limpar_falha();
    video_shader = SHADER_PASSTHROUGH;
    enviar_ao_video(160, 144);
    conferir_tela(160, 144, 4, 0, "passthrough na tela");
    descartar_textura_jogo();
}

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "uso: %s driver lib preset dir_tmp\n", argv[0]); return 2; }
    const char *driver = argv[1];
    lib_path = argv[2];
    preset_ok = argv[3];
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { fprintf(stderr, "%s\n", SDL_GetError()); return 2; }
    int indice = -1;
    for (int i = 0; i < SDL_GetNumRenderDrivers(); ++i) {
        SDL_RendererInfo info;
        if (!SDL_GetRenderDriverInfo(i, &info) && !strcmp(info.name, driver)) indice = i;
    }
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, driver);
    janela = SDL_CreateWindow("teste", 40, 40, 640, 576, SDL_WINDOW_SHOWN | SDL_WINDOW_BORDERLESS);
    if (janela && indice >= 0) renderer = SDL_CreateRenderer(janela, indice, 0);
    SDL_RendererInfo info;
    if (!renderer || SDL_GetRendererInfo(renderer, &info) || strcmp(info.name, driver)) {
        printf("PULADO: renderer %s indisponivel (%s)\n", driver, SDL_GetError());
        return 77;
    }
    printf("SDL_Renderer: %s\n", info.name);
    testar_slang(argv[4]);
    testar_passthrough();
    testar_pipeline(argv[4]);
    testar_cobertura_wide(VIDEO_PROP_CONVENCIONAL);
    testar_cobertura_wide(VIDEO_PROP_ADAPTATIVO);
    /* No Atari, um preset LCD global nao deve alterar o quadro do core. */
    shader_slang_definir_caminhos(lib_path,NULL);
    video_proporcao=VIDEO_PROP_QUADRADOS;
    video_filtro=VIDEO_FILTRO_NITIDO;
    SDL_SetWindowSize(janela,640,576);
    esperar_janela(640,576);
    SDL_Rect ponto_atari={160,144,1,1};
    unsigned char atari_original[4]={0}, atari_lcd[4]={0};
    video_shader=SHADER_NENHUM;
    enviar_ao_video(160,144);
    game_video_desenhar("atari2600");
    VERIFICAR(SDL_RenderReadPixels(renderer,&ponto_atari,SDL_PIXELFORMAT_RGBA32,atari_original,4)==0 &&
              atari_original[0]>100,"Atari: quadro original visivel");
    const int lcd_modes[]={SHADER_DMG_ORIGINAL,SHADER_GBC_LCD};
    for(size_t i=0;i<sizeof(lcd_modes)/sizeof(lcd_modes[0]);++i) {
        video_shader=lcd_modes[i];
        enviar_ao_video(160,144);
        game_video_desenhar("atari2600");
        VERIFICAR(SDL_RenderReadPixels(renderer,&ponto_atari,SDL_PIXELFORMAT_RGBA32,atari_lcd,4)==0 &&
                  memcmp(atari_original,atari_lcd,4)==0,"Atari: sem filtro LCD %d",video_shader);
    }
    for (int modo=SHADER_DMG_ORIGINAL;modo<=SHADER_DMG_CLASSICO;++modo) {
        descartar_textura_jogo(); shader_limpar_falha(); video_shader=modo;
        VERIFICAR(shader_dmg_definir(modo,(DmgAjustes){0,40,10}),"ajuste inicial DMG");
        VERIFICAR(!shader_dmg_definir(modo,(DmgAjustes){101,40,10}),"rejeitar ajuste invalido");
        VERIFICAR(shader_dmg_obter(modo).ghost==0,"valor valido preservado");
        enviar_ao_video(160,144);
        SDL_SetWindowSize(janela,640,576); esperar_janela(640,576);
        for(int i=0;i<4;i++) {
            if(i==2) VERIFICAR(shader_dmg_definir(modo,(DmgAjustes){10,80,20}),"ajuste runtime DMG");
            SDL_SetRenderDrawColor(renderer,0,0,0,255);
            SDL_RenderClear(renderer); game_video_desenhar("gb");
            unsigned char pixel[4]={0};
            SDL_Rect amostra={320,288,1,1};
            VERIFICAR(SDL_RenderReadPixels(renderer,&amostra,SDL_PIXELFORMAT_RGBA32,pixel,4)==0,
                      "Brickboy leitura do quadro");
            SDL_RenderPresent(renderer);
        }
        VERIFICAR(!shader_falhou(),"Brickboy preset %d: %s",modo,shader_ultimo_erro());
    }
    descartar_textura_jogo();
    video_shader=SHADER_GBC_LCD; shader_limpar_falha();
    enviar_ao_video(160,144);
    game_video_desenhar("gbc");
    VERIFICAR(!shader_falhou(),"LCD GBC: %s",shader_ultimo_erro());
    descartar_textura_jogo();
    shader_slang_definir_caminhos(NULL, NULL);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(janela);
    SDL_Quit();
    return testes_resumo("test_gpu");
}
