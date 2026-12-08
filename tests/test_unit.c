/* Testes sem GPU: proporcao, configuracao, conversao de pixels e falhas
   controladas. Uso: test_unit <dir_temporario> <stub_abi_errada> <stub_incompleto> */
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdlib.h>
#include <string.h>
#include "../video_math.h"
#include "../frame_clock.h"
#include "../video_config.h"
#include "../shader_manager.h"
#include "../margem_arte.h"
#include "test_util.h"

static void destino(int jw, int jh, int gw, int gh, const char *id, float core,
                    int modo, int escala, int x, int y, int w, int h) {
    SDL_Rect r = {0};
    int ok = video_calcular_destino(jw, jh, gw, gh, id, core, modo, escala, &r);
    VERIFICAR(ok && r.x == x && r.y == y && r.w == w && r.h == h,
              "%s %dx%d em %dx%d modo=%d escala=%d -> %d,%d %dx%d (esperado %d,%d %dx%d)",
              id ? id : "?", gw, gh, jw, jh, modo, escala, r.x, r.y, r.w, r.h, x, y, w, h);
}

static void testar_margem_arte(void) {
    enum { W = 40, H = 30 };
    static unsigned char px[W * H * 4];
    int x, y, w, h;
    memset(px, 0, sizeof(px));
    for (int j = 0; j < H; ++j) for (int i = 0; i < W; ++i) px[(j * W + i) * 4 + 3] = 255;
    VERIFICAR(margem_arte_caixa(px, W, H, W * 4, &x, &y, &w, &h) && x == 0 && y == 0 && w == W && h == H,
              "arte opaca fica inteira");
    for (int i = 0; i < W; ++i) { px[(1 * W + i) * 4 + 3] = 0; px[0 * W * 4 + i * 4 + 3] = 0; }
    for (int j = 0; j < H; ++j) px[(j * W + (W - 1)) * 4 + 3] = 100;
    VERIFICAR(margem_arte_caixa(px, W, H, W * 4, &x, &y, &w, &h) && x == 0 && y == 2 && w == W - 1 && h == H - 2,
              "margens transparentes e suavizada removidas (%d,%d %dx%d)", x, y, w, h);
    /* cantos arredondados nao contam como margem */
    memset(px, 0, sizeof(px));
    for (int j = 0; j < H; ++j) for (int i = 0; i < W; ++i) px[(j * W + i) * 4 + 3] = 255;
    for (int j = 0; j < 3; ++j) for (int i = 0; i < 3 - j; ++i) { px[(j * W + i) * 4 + 3] = 0; px[(j * W + W - 1 - i) * 4 + 3] = 0; }
    VERIFICAR(margem_arte_caixa(px, W, H, W * 4, &x, &y, &w, &h) && y == 0 && w == W,
              "cantos arredondados preservados");
    memset(px, 0, sizeof(px));
    VERIFICAR(margem_arte_caixa(px, W, H, W * 4, &x, &y, &w, &h) && w >= W / 2 && h >= H / 2,
              "arte vazia limitada a 25%% por lado");
    VERIFICAR(!margem_arte_caixa(NULL, W, H, W * 4, &x, &y, &w, &h) && !margem_arte_caixa(px, 0, H, 0, &x, &y, &w, &h),
              "argumentos invalidos");
}

static void testar_relogio(void) {
    double p=10.0;
    VERIFICAR(frame_clock_devidos(9.99,&p,60)==0,"nao antecipar frame");
    VERIFICAR(frame_clock_devidos(10.0,&p,60)==1,"primeiro frame");
    VERIFICAR(fabs(p-(10.0+1.0/60))<1e-9,"periodo 60");
    VERIFICAR(frame_clock_devidos(11.0,&p,60)==3 && p>11.0,"recuperacao limitada");
    p=0;
    VERIFICAR(frame_clock_devidos(0,&p,50)==1 && fabs(p-0.02)<1e-9,"PAL 50 Hz");
    VERIFICAR(frame_fps_valido(NAN)==60 && frame_fps_valido(0)==60,"fps invalido");
}

static void testar_proporcao(void) {
    /* Ajuste livre (2): proporcao original do console. */
    destino(1280, 720, 256, 240, "nes", 0, 0, 2, 160, 0, 960, 720);
    destino(1920, 1080, 160, 144, "gb", 0, 0, 2, 360, 0, 1200, 1080);
    destino(1920, 1080, 160, 144, "gbc", 0, 0, 2, 360, 0, 1200, 1080);
    /* Pixels quadrados usam a resolucao nativa. */
    destino(1280, 720, 256, 240, "nes", 0, 1, 2, 256, 0, 768, 720);
    /* Escala inteira. */
    destino(1280, 720, 160, 144, "gb", 0, 0, 1, 240, 0, 800, 720);
    destino(1920, 1080, 160, 144, "gb", 0, 0, 1, 400, 36, 1120, 1008);
    /* Automatico: usa inteira somente se aproveitar ao menos 90%. */
    destino(1920, 1080, 160, 144, "gb", 0, 0, 0, 400, 36, 1120, 1008);
    destino(1000, 800, 256, 240, "nes", 0, 0, 0, 20, 40, 960, 720);
    /* Abaixo de 90% o automatico mantem o ajuste livre. */
    destino(1000, 700, 160, 144, "gb", 0, 0, 0, 111, 0, 778, 700);
    /* Janela estreita: barras em cima e embaixo. */
    destino(600, 900, 256, 240, "nes", 0, 0, 2, 0, 225, 600, 450);
    /* Console desconhecido: usa a proporcao do core, senao a nativa. */
    destino(1000, 500, 100, 100, "arcade", 2.0f, 0, 2, 0, 0, 1000, 500);
    destino(1000, 500, 100, 100, NULL, 0, 0, 2, 250, 0, 500, 500);
    SDL_Rect r;
    VERIFICAR(!video_calcular_destino(0, 720, 160, 144, "gb", 0, 0, 0, &r), "janela 0");
    VERIFICAR(!video_calcular_destino(1280, 720, 160, 0, "gb", 0, 0, 0, &r), "jogo 0");
    SDL_Rect original = {160,0,960,720}, amplo;
    VERIFICAR(video_destino_adaptativo(1280,&original,&amplo) && amplo.x==0 && amplo.w==1280 && amplo.h==720,"adaptativo 720p");
    VERIFICAR(video_destino_adaptativo(2560,&original,&amplo) && amplo.x==640 && amplo.w==1280,"limite 16:9");
    VERIFICAR(!video_destino_adaptativo(960,&original,&amplo),"sem espaco lateral");
    VERIFICAR(video_adaptativo_x(0,0.75f)==0 && video_adaptativo_x(1,0.75f)==1 &&
              video_adaptativo_x(0.5f,0.75f)==0.5f,"extremos e centro");
    VERIFICAR(video_adaptativo_x(0.75f,0.75f)>0.5f+0.5f*(0.75f*0.5f+0.25f*0.125f) && video_adaptativo_x(0.75f,0.75f)<0.75f,"curva entre adaptativo antigo e uniforme");
    float anterior = 0;
    for (int i=1;i<=64;i++) {
        float atual = video_adaptativo_x((float)i/64,0.75f);
        VERIFICAR(atual>anterior && atual<=1,"malha monotona");
        anterior=atual;
    }
    /* Inclui GB (10:9) e NES (4:3) expandidos para 16:9.
       Escala local normalizada: centro >= 0.86, bordas <= 1.27. */
    const float razoes[] = {0.625f,0.75f};
    for (int r=0;r<2;r++) {
        float prev=0;
        for(int i=1;i<=64;i++) {
            float x=video_adaptativo_x((float)i/64,razoes[r]);
            float escala=(x-prev)*64;
            VERIFICAR(escala>=0.86f && escala<=1.27f,"limite de deformacao local");
            VERIFICAR(fabs(x+video_adaptativo_x(1.0f-(float)i/64,razoes[r])-1)<1e-5,"simetria");
            prev=x;
        }
    }
    /* Janela minima nunca produz dimensao zero. */
    VERIFICAR(video_calcular_destino(1, 1, 256, 240, "nes", 0, 0, 0, &r) &&
              r.w >= 1 && r.h >= 1, "janela 1x1");
}

static void testar_config(const char *dir) {
    VideoPrefs p;
    video_config_padroes(&p);
    VERIFICAR(video_config_ler_linha(&p, "video_escala=2\n") && p.escala == 2, "escala");
    video_config_ler_linha(&p, "video_escala=9\n");
    video_config_ler_linha(&p, "video_escala=abc\n");
    VERIFICAR(p.escala == 2, "escala invalida deve ser ignorada");
    video_config_ler_linha(&p, "video_filtro=1\r\n");
    VERIFICAR(p.filtro == 1, "linha CRLF");
    video_config_ler_linha(&p, "video_filtro=2\n");
    VERIFICAR(p.filtro == VIDEO_FILTRO_SHARP, "sharp bilinear");
    video_config_ler_linha(&p, "video_filtro=3\n");
    VERIFICAR(p.filtro == VIDEO_FILTRO_SHARP, "filtro invalido ignorado");
    video_config_ler_linha(&p, "video_proporcao=2\n");
    VERIFICAR(p.proporcao == 0, "4:3 forcado antigo migra para original");
    video_config_ler_linha(&p, "video_proporcao=1");
    VERIFICAR(p.proporcao == VIDEO_PROP_ORIGINAL, "pixels quadrados migram para original");
    video_config_ler_linha(&p,"video_proporcao=3\n");
    VERIFICAR(p.proporcao==VIDEO_PROP_ORIGINAL,"adaptativo suspenso migra para original");
    video_config_ler_linha(&p,"video_proporcao=4\n");
    VERIFICAR(p.proporcao==VIDEO_PROP_CONVENCIONAL,"convencional");
    video_config_ler_linha(&p,"video_proporcao=99\n");
    VERIFICAR(p.proporcao==VIDEO_PROP_ORIGINAL,"proporcao invalida");
    video_config_ler_linha(&p, "video_shader=1\n");
    VERIFICAR(p.shader == SHADER_PASSTHROUGH, "config antiga de passthrough");
    video_config_ler_linha(&p, "video_shader=2\n");
    VERIFICAR(p.shader == SHADER_SLANG_TESTE, "slang");
    video_config_ler_linha(&p, "video_shader=5\n");
    VERIFICAR(p.shader == SHADER_DMG_POCKET && shader_temporal(p.shader), "preset DMG persistido");
    video_config_ler_linha(&p, "video_shader=6\n");
    VERIFICAR(p.shader == SHADER_DMG_CLASSICO && shader_temporal(p.shader), "quarta variante DMG");
    video_config_ler_linha(&p, "video_shader=7\n");
    VERIFICAR(p.shader == SHADER_GBC_LCD && !shader_temporal(p.shader), "GBC persistido sem historico");
    video_config_ler_linha(&p, "video_shader=8\n");
    VERIFICAR(p.shader == SHADER_NENHUM, "shader desconhecido desativa");
    p.shader = 2;
    video_config_ler_linha(&p, "video_shader=lixo\n");
    VERIFICAR(p.shader == SHADER_NENHUM, "shader ilegivel desativa");
    VERIFICAR(!video_config_ler_linha(&p, "oculto=nes\n"), "chave alheia");

    char caminho[1024];
    snprintf(caminho, sizeof(caminho), "%s/cfg_teste.cfg", dir);
    VERIFICAR(p.dmg[0].ghost==20 && p.dmg[1].grade==62 && p.dmg[2].sombra==34,"defaults de arquivo antigo");
    video_config_ler_linha(&p,"video_dmg0_ghost=0");
    video_config_ler_linha(&p,"video_dmg0_ghost=-1");
    video_config_ler_linha(&p,"video_dmg0_ghost=101");
    video_config_ler_linha(&p,"video_dmg0_ghost=99999999999999999999999999");
    video_config_ler_linha(&p,"video_dmg0_ghost=50\ntexto");
    video_config_ler_linha(&p,"video_dmg0_ghost=abc");
    VERIFICAR(p.dmg[0].ghost==0 && p.dmg[1].ghost==20,"limites, parser e isolamento DMG");
    VERIFICAR(!video_config_ler_linha(&p,"video_dmg9_ghost=50"),"indice invalido");
    video_config_ler_linha(&p,"video_dmg2_grade=100\r\n");
    VERIFICAR(p.dmg[2].grade==100,"limite superior e CRLF");
    VERIFICAR(!video_dmg_validos((DmgAjustes){0,101,0}),"validacao de estrutura");
    video_dmg_padroes(p.dmg);
    VERIFICAR(p.dmg[0].ghost==20 && p.dmg[2].grade==62,"reset");
    VideoPrefs gravado, lido;
    video_config_padroes(&gravado);
    gravado.escala=1; gravado.filtro=VIDEO_FILTRO_SHARP;
    gravado.proporcao=VIDEO_PROP_CONVENCIONAL; gravado.shader=SHADER_SLANG_TESTE;
    gravado.dmg[1]=(DmgAjustes){0,100,12};
     gravado.dmg[3]=(DmgAjustes){5,77,19};
     VERIFICAR(!shader_temporal(SHADER_GBC_LCD) && shader_usa_slang(SHADER_GBC_LCD),"GBC estatico");
    FILE *f = fopen(caminho, "w");
    VERIFICAR(f != NULL, "criar %s", caminho);
    if (!f) return;
    VERIFICAR(video_config_gravar(f, &gravado) == 0, "gravar");
    fclose(f);
    video_config_padroes(&lido);
    f = fopen(caminho, "r");
    char linha[256];
    while (f && fgets(linha, sizeof(linha), f)) video_config_ler_linha(&lido, linha);
    if (f) fclose(f);
    remove(caminho);
    VERIFICAR(gravado.escala==lido.escala && gravado.filtro==lido.filtro &&
              gravado.proporcao==lido.proporcao && gravado.shader==lido.shader,
              "ida e volta da configuracao");
    for(int i=0;i<DMG_VARIANTES;++i)
        VERIFICAR(gravado.dmg[i].ghost==lido.dmg[i].ghost &&
                  gravado.dmg[i].grade==lido.dmg[i].grade &&
                  gravado.dmg[i].sombra==lido.dmg[i].sombra,"persistencia variante %d",i);
}

static void testar_gbc_config(const char *dir) {
    VideoPrefs p;
    video_config_padroes(&p);
    VERIFICAR(p.gbc_variante==0 && p.gbc[0].luz==50 && p.gbc[0].cor==75 &&
              p.gbc[1].grade==30 && p.gbc[2].luz==80,"defaults GBC de arquivo antigo");
    VERIFICAR(video_config_ler_linha(&p,"video_gbc_variante=2\n") && p.gbc_variante==2,"variante GBC");
    video_config_ler_linha(&p,"video_gbc_variante=3\n");
    video_config_ler_linha(&p,"video_gbc_variante=-1\n");
    VERIFICAR(p.gbc_variante==2,"variante GBC invalida ignorada");
    video_config_ler_linha(&p,"video_gbc1_luz=0\n");
    video_config_ler_linha(&p,"video_gbc1_cor=101\n");
    video_config_ler_linha(&p,"video_gbc1_grade=-5\n");
    video_config_ler_linha(&p,"video_gbc1_transl=abc\n");
    video_config_ler_linha(&p,"video_gbc1_transl=99999999999999999999\n");
    VERIFICAR(p.gbc[1].luz==0 && p.gbc[1].cor==50 && p.gbc[1].grade==30 && p.gbc[1].transl==30,
              "limites e parser GBC");
    VERIFICAR(p.gbc[0].luz==50 && p.gbc[2].luz==80,"isolamento entre variantes GBC");
    VERIFICAR(!video_config_ler_linha(&p,"video_gbc9_luz=50\n"),"indice GBC invalido");
    video_config_ler_linha(&p,"video_gbc2_transl=100\r\n");
    VERIFICAR(p.gbc[2].transl==100,"limite superior e CRLF GBC");
    VERIFICAR(!video_gbc_validos((GbcAjustes){0,0,101,0}) && video_gbc_validos((GbcAjustes){0,100,0,100}),
              "validacao GBC");
    video_gbc_padroes(p.gbc);
    VERIFICAR(p.gbc[2].luz==80 && p.gbc[0].transl==50,"reset GBC");

    VideoPrefs gravado, lido;
    video_config_padroes(&gravado);
    gravado.gbc_variante=1; gravado.gbc[0]=(GbcAjustes){10,20,30,40};
    gravado.gbc[2]=(GbcAjustes){100,0,7,93};
    char caminho[1024];
    snprintf(caminho,sizeof(caminho),"%s/cfg_gbc.cfg",dir);
    FILE *f=fopen(caminho,"w");
    VERIFICAR(f!=NULL,"criar %s",caminho);
    if(!f) return;
    VERIFICAR(video_config_gravar(f,&gravado)==0,"gravar GBC");
    fclose(f);
    video_config_padroes(&lido);
    f=fopen(caminho,"r");
    char linha[256];
    while(f && fgets(linha,sizeof(linha),f)) video_config_ler_linha(&lido,linha);
    if(f) fclose(f);
    remove(caminho);
    VERIFICAR(lido.gbc_variante==1,"persistencia da variante GBC");
    for(int i=0;i<GBC_VARIANTES;++i)
        VERIFICAR(lido.gbc[i].luz==gravado.gbc[i].luz && lido.gbc[i].cor==gravado.gbc[i].cor &&
                  lido.gbc[i].grade==gravado.gbc[i].grade && lido.gbc[i].transl==gravado.gbc[i].transl,
                  "persistencia GBC variante %d",i);
}

static void testar_pixels(void) {
    /* Vermelho, verde, azul, branco; pitch com folga (lixo no fim). */
    const unsigned char esperado[16] = {255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,255,255};
    unsigned char saida[16];
    Uint16 p1555[2][5], p565[2][5];
    Uint32 p8888[2][5];
    memset(p1555, 0xAB, sizeof(p1555));
    memset(p565, 0xAB, sizeof(p565));
    memset(p8888, 0xAB, sizeof(p8888));
    p1555[0][0]=0x7C00; p1555[0][1]=0x03E0; p1555[1][0]=0x001F; p1555[1][1]=0x7FFF;
    p565[0][0]=0xF800; p565[0][1]=0x07E0; p565[1][0]=0x001F; p565[1][1]=0xFFFF;
    p8888[0][0]=0xFFFF0000u; p8888[0][1]=0xFF00FF00u;
    p8888[1][0]=0xFF0000FFu; p8888[1][1]=0xFFFFFFFFu;
    struct { const void *d; int pitch; Uint32 fmt; const char *nome; } casos[] = {
        {p1555, sizeof(p1555[0]), SDL_PIXELFORMAT_RGB555, "0RGB1555"},
        {p565, sizeof(p565[0]), SDL_PIXELFORMAT_RGB565, "RGB565"},
        {p8888, sizeof(p8888[0]), SDL_PIXELFORMAT_ARGB8888, "XRGB8888"},
    };
    for (int i = 0; i < 3; ++i) {
        memset(saida, 0, sizeof(saida));
        int r = video_frame_para_rgba(casos[i].d, 2, 2, casos[i].pitch, casos[i].fmt, saida);
        /* O SDL pode expandir canais de 5/6 bits com erro de 1 nivel. */
        int iguais = 1;
        for (int k = 0; k < 16; ++k)
            if (abs(saida[k] - esperado[k]) > 1) iguais = 0;
        VERIFICAR(r == 0 && iguais, "conversao %s: %d,%d,%d %d,%d,%d %d,%d,%d %d,%d,%d", casos[i].nome, saida[0],saida[1],saida[2],saida[4],saida[5],saida[6],saida[8],saida[9],saida[10],saida[12],saida[13],saida[14]);
    }
    VERIFICAR(video_frame_para_rgba(NULL,2,2,8,SDL_PIXELFORMAT_RGB565,saida) != 0, "nulo");
    VERIFICAR(video_frame_para_rgba(p565,2,2,2,SDL_PIXELFORMAT_RGB565,saida) != 0, "pitch curto");
    VERIFICAR(video_frame_para_rgba(p565,5000,2,10000,SDL_PIXELFORMAT_RGB565,saida) != 0, "gigante");
}

/* Cada falha deve retornar NULL, marcar o aviso e permitir nova tentativa.
   Todas ocorrem antes de qualquer contexto GPU ser criado. */
static void falha_slang(const char *lib, const char *trecho) {
    Uint16 frame[4] = {0};
    video_shader = SHADER_SLANG_TESTE;
    shader_limpar_falha();
    shader_slang_definir_caminhos(lib, "inexistente.slangp");
    const void *r = shader_slang_processar(frame, 2, 2, 4, SDL_PIXELFORMAT_RGB565, 8, 8);
    VERIFICAR(r == NULL && shader_falhou(), "deveria falhar: %s", lib);
    VERIFICAR(strstr(shader_ultimo_erro(), trecho) != NULL,
              "erro '%s' deveria conter '%s'", shader_ultimo_erro(), trecho);
    VERIFICAR(!shader_slang_processar(frame, 2, 2, 4, SDL_PIXELFORMAT_RGB565, 8, 8),
              "nao deve tentar a cada quadro");
    shader_fechar();
    VERIFICAR(shader_falhou(), "aviso persiste apos fechar o jogo");
    video_shader = SHADER_NENHUM;
    VERIFICAR(!shader_falhou(), "sem shader nao ha aviso");
}

static void testar_falhas(const char *dir, const char *stub_abi, const char *stub_incompleto) {
    Uint16 frame[4] = {0};
    int pitch = 0;
    video_shader = SHADER_NENHUM;
    VERIFICAR(!shader_processar(frame,2,2,4,SDL_PIXELFORMAT_RGB565,&pitch), "desligado");
    VERIFICAR(!shader_slang_processar(frame,2,2,4,SDL_PIXELFORMAT_RGB565,8,8), "desligado slang");

    char ausente[1024], corrompida[1024];
    snprintf(ausente, sizeof(ausente), "%s/nao_existe_librashader", dir);
    falha_slang(ausente, "indisponivel");
#ifdef _WIN32
    falha_slang("librashader.dll", "caminho local absoluto");
#endif
    snprintf(corrompida, sizeof(corrompida), "%s/corrompida.dll", dir);
    FILE *f = fopen(corrompida, "wb");
    if (f) { fputs("isto nao e uma biblioteca", f); fclose(f); }
    falha_slang(corrompida, "indisponivel");
    remove(corrompida);
    falha_slang(stub_abi, "incompativel");
    falha_slang(stub_incompleto, "simbolo ausente");
    shader_slang_definir_caminhos(NULL, NULL);
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "uso: %s dir stub_abi stub_incompleto\n", argv[0]); return 2; }
    SDL_SetMainReady();
    if (SDL_Init(0) != 0) { fprintf(stderr, "%s\n", SDL_GetError()); return 2; }
    testar_relogio();
    testar_margem_arte();
    testar_proporcao();
    testar_config(argv[1]);
    testar_gbc_config(argv[1]);
    testar_pixels();
    testar_falhas(argv[1], argv[2], argv[3]);
    shader_slang_definir_caminhos(NULL, NULL);
    SDL_Quit();
    return testes_resumo("test_unit");
}
