/* Cores dos cartuchos: paleta, cores do usuario, arquivo, camadas, brilho no
   escuro e conversoes da roda RGB. Nao precisa de janela nem de GPU. */
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../cartridge_color.h"
#include "test_util.h"

#define TEST_LARGURA 73
#define TEST_ALTURA 83

static Uint8 *px(SDL_Surface *s, int x, int y) {
    return (Uint8 *)s->pixels + y * s->pitch + x * 4;
}
static SDL_Surface *plano(int r, int g, int b, int a, int margem) {
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, TEST_LARGURA, TEST_ALTURA, 32,
                                                    SDL_PIXELFORMAT_RGBA32);
    SDL_memset(s->pixels, 0, (size_t)s->pitch * TEST_ALTURA);
    for (int y = margem; y < TEST_ALTURA - margem; ++y)
        for (int x = margem; x < TEST_LARGURA - margem; ++x) {
            Uint8 *p = px(s, x, y);
            p[0] = (Uint8)r; p[1] = (Uint8)g; p[2] = (Uint8)b; p[3] = (Uint8)a;
        }
    return s;
}
static float luma(const Uint8 *p) {
    return 0.2126f * p[0] + 0.7152f * p[1] + 0.0722f * p[2];
}
static void escrever(const char *caminho, const char *texto) {
    FILE *f = fopen(caminho, "w");
    if (f) { fputs(texto, f); fclose(f); }
}

#include "../config_atomica.h"
static void testar_gravacao_atomica(void) {
    const char *path="teste_atomico.cfg";
    FILE *f=fopen(path,"wb");
    if(!f) { VERIFICAR(0,"criar arquivo"); return; }
    fputs("original",f); fclose(f);
    char *temp=NULL;
    f=config_abrir(path,&temp);
    if(!f) { VERIFICAR(0,"abrir temporario"); remove(path); return; }
    fputs("novo",f);
    VERIFICAR(!config_finalizar(f,temp,path,0),"abortar gravacao");
    char buf[32]={0};
    f=fopen(path,"rb");
    if(f) { fread(buf,1,sizeof(buf)-1,f); fclose(f); }
    VERIFICAR(!strcmp(buf,"original"),"preservar anterior ao falhar");
    f=config_abrir(path,&temp);
    if(f) { fputs("novo",f); VERIFICAR(config_finalizar(f,temp,path,1),"substituir"); }
    else VERIFICAR(0,"abrir temporario novamente");
    memset(buf,0,sizeof(buf));
    f=fopen(path,"rb");
    if(f) { fread(buf,1,sizeof(buf)-1,f); fclose(f); }
    VERIFICAR(!strcmp(buf,"novo"),"novo conteudo");
    remove(path);
}
static void testar_paleta_e_arquivo(void) {
    const char *arq = "teste_cores.cfg";
    cores_reiniciar();
    VERIFICAR(cores_total() == cores_total_fixas(), "sem cores do usuario");
    for (int i = 0; i < cores_total(); ++i)
        VERIFICAR(cores_indice(cores_obter(i)->id) == i, "id repetido: %d", i);
    VERIFICAR(!strcmp(cores_obter(-1)->id, "original") &&
              !strcmp(cores_obter(999)->id, "original"), "indice invalido");
    const char *rom1 = "roms/gbc/Jogo A.gbc", *rom2 = "roms/gbc/Jogo B.gbc";
    const char *rom3 = "roms/nes/sub/Jogo C.nes";
    VERIFICAR(!strcmp(cores_do_jogo(rom1)->id, "original") &&
              !strcmp(cores_do_jogo(NULL)->id, "original"), "padrao");
    VERIFICAR(cores_editor() == EDITOR_RODA, "editor padrao");

    VERIFICAR(cores_adicionar(1, 2, 3, MAT_ORIGINAL) < 0 &&
              cores_adicionar(1, 2, 3, MAT_BRILHO_ESCURO) < 0 &&
              cores_adicionar(1, 2, 3, MAT_TOTAL) < 0, "material recusado");
    int a = cores_adicionar(10, 20, 30, MAT_TRANSLUCIDO);
    int b = cores_adicionar(200, 100, 0, MAT_METALICO);
    VERIFICAR(a >= 0 && b == a + 1, "duas cores");
    VERIFICAR(cores_definir_jogo(rom1, cores_obter(b)->id), "cor no jogo 1");
    VERIFICAR(cores_definir_jogo(rom3, "gold-plated"), "cor no jogo 3");
    VERIFICAR(!cores_definir_jogo(rom2, "nao-existe") &&
              !cores_definir_jogo("", "gold-plated") &&
              !cores_definir_jogo(NULL, "gold-plated"), "recusas");
    VERIFICAR(!strcmp(cores_do_jogo(rom2)->id, "original"),
              "jogo do mesmo console nao muda junto");
    cores_definir_editor(EDITOR_BARRAS);
    VERIFICAR(cores_salvar(arq), "salvar");
    cores_reiniciar();
    cores_carregar(arq);
    VERIFICAR(cores_total() == cores_total_fixas() + 2, "recarregou 2");
    VERIFICAR(cores_do_jogo(rom1)->r == 200 &&
              cores_do_jogo(rom1)->material == MAT_METALICO, "escolha 1");
    VERIFICAR(!strcmp(cores_do_jogo(rom3)->id, "gold-plated"), "escolha 3");
    VERIFICAR(cores_editor() == EDITOR_BARRAS, "editor lembrado");
    cores_definir_jogo(rom3, "original");
    VERIFICAR(!strcmp(cores_do_jogo(rom3)->id, "original") &&
              cores_do_jogo(rom1)->r == 200, "voltar ao original");

    /* apagar a cor em uso volta ao original e nao contamina um id reutilizado */
    VERIFICAR(!cores_remover(1), "cor pronta nao pode ser apagada");
    VERIFICAR(cores_atualizar(1, 1, 2, 3, MAT_PLASTICO) < 0, "pronta nao muda");
    VERIFICAR(cores_remover(cores_indice(cores_do_jogo(rom1)->id)), "apagar");
    VERIFICAR(!strcmp(cores_do_jogo(rom1)->id, "original"), "voltou");
    cores_adicionar(9, 9, 9, MAT_PLASTICO);
    VERIFICAR(!strcmp(cores_do_jogo(rom1)->id, "original"), "id reutilizado");

    /* muitos jogos: cresce e respeita o limite */
    char rom[64];
    int guardados = 0;
    for (int i = 0; i < CORES_MAX_JOGOS + 5; ++i) {
        snprintf(rom, sizeof(rom), "roms/nes/%d.nes", i);
        guardados += cores_definir_jogo(rom, "crystal");
    }
    VERIFICAR(guardados == CORES_MAX_JOGOS, "limite de jogos: %d", guardados);
    VERIFICAR(cores_salvar(arq), "salvar muitos");
    cores_carregar(arq);
    VERIFICAR(!strcmp(cores_do_jogo("roms/nes/4000.nes")->id, "crystal"),
              "relidos");
    cores_reiniciar();

    while (cores_adicionar(1, 1, 1, MAT_PLASTICO) >= 0) {}
    VERIFICAR(cores_total() == cores_total_fixas() + CORES_MAX_PERSONALIZADAS,
              "limite de cores");

    /* arquivo invalido: entradas ruins sao ignoradas */
    char lixo[1200];
    memset(lixo, 'A', sizeof(lixo) - 1);
    lixo[sizeof(lixo) - 1] = '\0';
    char conteudo[2000];
    snprintf(conteudo, sizeof(conteudo),
             "custom=gold-plated|000000|1\ncustom=custom-1|ZZZZZZ|1\n"
             "custom=custom-2|102030|99\ncustom=custom-3|102030|-1\n"
             "custom=custom-4|102030|0\nconsole=gbc|clear-blue\n"
             "jogo=zzzz|clear-blue\njogo=0123456789abcdef|nao-existe\n"
             "editor=qualquer\n%s\n"
             "custom=custom-5|102030|1\ncustom=custom-5|FFFFFF|1\n", lixo);
    escrever(arq, conteudo);
    cores_carregar(arq);
    VERIFICAR(cores_total() == cores_total_fixas() + 1, "so a entrada valida: %d",
              cores_total() - cores_total_fixas());
    VERIFICAR(cores_obter(cores_total_fixas())->r == 0x10, "repetida ignorada");
    remove(arq);
    cores_carregar(arq);
    VERIFICAR(cores_total() == cores_total_fixas(), "arquivo ausente");
    VERIFICAR(!cores_salvar("pasta-que-nao-existe/x.cfg"), "erro ao salvar");
}

static void testar_camadas(void) {
    ConsoleConfig c;
    memset(&c, 0, sizeof(c));
    c.molde_w = TEST_LARGURA; c.molde_h = TEST_ALTURA;
    c.off_x = 20; c.off_y = 30; c.label_w = 30; c.label_h = 30;
    SDL_Surface *molde = plano(180, 180, 180, 255, 3);
    SDL_Surface *verso = plano(190, 190, 190, 255, 3);
    SDL_Surface *placa = plano(0, 200, 0, 255, 20);

    SDL_Surface *s = cores_compor(molde, verso, placa, &c,
                                  cores_obter(0), 0);
    VERIFICAR(s && !memcmp(s->pixels, molde->pixels, (size_t)molde->pitch * TEST_ALTURA),
              "original igual ao molde");
    SDL_FreeSurface(s);

    s = cores_compor(molde, verso, placa, &c,
                     cores_obter(cores_indice("opaque-red")), 0);
    VERIFICAR(s && px(s, 36, 41)[3] == 255 && px(s, 0, 0)[3] == 0,
              "plastico opaco dentro e vazio fora");
    VERIFICAR(s && px(s, 36, 41)[0] > px(s, 36, 41)[1] + 60, "placa escondida");
    SDL_FreeSurface(s);

    const CorCartucho *claro = cores_obter(cores_indice("clear-white"));
    SDL_Surface *com = cores_compor(molde, verso, placa, &c, claro, 0);
    SDL_Surface *sem = cores_compor(molde, verso, NULL, &c, claro, 0);
    SDL_Surface *nada = cores_compor(molde, NULL, NULL, &c, claro, 0);
    VERIFICAR(com && sem && nada, "translucido");
    VERIFICAR(com && sem && px(com, 36, 41)[1] - px(com, 36, 41)[0] >
              px(sem, 36, 41)[1] - px(sem, 36, 41)[0] + 15, "placa aparece");
    VERIFICAR(sem && px(sem, 36, 41)[3] < 250, "continua transparente");
    VERIFICAR(sem && nada && px(sem, 36, 41)[3] != px(nada, 36, 41)[3],
              "verso muda a densidade");
    SDL_FreeSurface(com); SDL_FreeSurface(sem); SDL_FreeSurface(nada);

    /* camada de outro tamanho e ignorada, sem ler fora da memoria */
    SDL_Surface *pequena = SDL_CreateRGBSurfaceWithFormat(0, 4, 4, 32,
                                                    SDL_PIXELFORMAT_RGBA32);
    s = cores_compor(molde, pequena, pequena, &c, claro, 0);
    VERIFICAR(s != NULL, "camada incompativel");
    SDL_FreeSurface(s); SDL_FreeSurface(pequena);

    /* dourado em um molde liso: o centro nao pode virar uma mancha escura */
    const CorCartucho *ouro = cores_obter(cores_indice("gold-plated"));
    s = cores_compor(molde, verso, placa, &c, ouro, 0);
    CorCartucho puro = *ouro;
    Uint8 ref[3] = {puro.r, puro.g, puro.b};
    float minimo = 255;
    for (int y = 15; s && y < 70; ++y)
        for (int x = 15; x < 58; ++x)
            if (luma(px(s, x, y)) < minimo) minimo = luma(px(s, x, y));
    VERIFICAR(minimo >= luma(ref) * 0.93f, "centro escuro no dourado: %.0f", minimo);
    SDL_FreeSurface(s);

    for (int i = 0; i < cores_total(); ++i)
        for (int aceso = 0; aceso < 2; ++aceso) {
            s = cores_compor(molde, verso, placa, &c, cores_obter(i), aceso);
            VERIFICAR(s && px(s, 0, 0)[3] == 0, "cor %d fora do molde", i);
            SDL_FreeSurface(s);
        }
    s = cores_compor(molde, verso, placa, &c,
                     cores_obter(cores_indice("glow")), 1);
    VERIFICAR(s && px(s, 8, 41)[1] > 180 && px(s, 8, 41)[0] < 90, "verde aceso");
    SDL_FreeSurface(s);
    s = cores_compor_halo(molde);
    VERIFICAR(s && s->w == (TEST_LARGURA + 2 * HALO_MARGEM) / 2 && px(s, 0, 0)[3] == 0,
              "halo sem borda retangular");
    SDL_FreeSurface(s);
    for (int fase = 0; fase < 2; ++fase) {
        s = cores_compor_cintilacao(molde,
            cores_obter(cores_indice("crystal")), fase);
        VERIFICAR(s && px(s, 0, 0)[3] == 0, "cintilacao");
        SDL_FreeSurface(s);
    }
    SDL_FreeSurface(molde); SDL_FreeSurface(verso); SDL_FreeSurface(placa);
}

static float passar(float lum, Uint32 *t) {
    float v = 0;
    for (int i = 0; i < 25; ++i) v = cores_brilho_passo(lum, *t += 50);
    return v;
}

static void testar_brilho_e_hsv(void) {
    Uint32 t = 1000;
    cores_brilho_reiniciar();
    VERIFICAR(passar(200, &t) == 0, "fundo claro apagado");
    VERIFICAR(passar(30, &t) == 1, "fundo escuro aceso");
    VERIFICAR(passar(95, &t) == 1, "faixa intermediaria mantem aceso");
    VERIFICAR(passar(130, &t) == 0, "apaga");
    VERIFICAR(passar(95, &t) == 0, "faixa intermediaria mantem apagado");
    for (int r = 0; r < 256; r += 15)
        for (int g = 0; g < 256; g += 15)
            for (int b = 0; b < 256; b += 15) {
                float h, s, v;
                Uint8 x, y, z;
                cores_rgb_para_hsv((Uint8)r, (Uint8)g, (Uint8)b, &h, &s, &v);
                cores_hsv_para_rgb(h, s, v, &x, &y, &z);
                if (abs(x - r) > 1 || abs(y - g) > 1 || abs(z - b) > 1) {
                    VERIFICAR(0, "HSV %d %d %d -> %d %d %d", r, g, b, x, y, z);
                    return;
                }
            }
}

static void testar_materiais_por_console(void) {
    ConsoleConfig c = {0};
    VERIFICAR(cores_material_permitido(NULL, MAT_PLASTICO), "plastico sem console");
    VERIFICAR(cores_material_permitido(&c, MAT_ORIGINAL), "original com camadas");
    VERIFICAR(cores_material_permitido(&c, MAT_PLASTICO), "plastico com camadas");
    VERIFICAR(cores_material_permitido(&c, MAT_METALICO), "metalico com camadas");
    VERIFICAR(cores_material_permitido(&c, MAT_TRANSLUCIDO), "translucido com camadas");
    VERIFICAR(cores_material_permitido(&c, MAT_GLITTER), "glitter com camadas");
    VERIFICAR(cores_material_permitido(&c, MAT_BRILHO_ESCURO), "brilho com camadas");
    c.somente_materiais_solidos = 1;
    VERIFICAR(cores_material_permitido(&c, MAT_ORIGINAL), "original base-only");
    VERIFICAR(cores_material_permitido(&c, MAT_PLASTICO), "plastico base-only");
    VERIFICAR(cores_material_permitido(&c, MAT_METALICO), "metalico base-only");
    VERIFICAR(!cores_material_permitido(&c, MAT_TRANSLUCIDO), "translucido bloqueado");
    VERIFICAR(!cores_material_permitido(&c, MAT_GLITTER), "glitter bloqueado");
    VERIFICAR(!cores_material_permitido(&c, MAT_BRILHO_ESCURO), "brilho bloqueado");
    CorCartucho cor;
    cores_montar_personalizada(&cor, 10, 20, 30, MAT_GLITTER);
    cores_respeitar_console(&c, &cor);
    VERIFICAR(cor.material == MAT_PLASTICO && cor.flocos == 0 &&
              cor.opacidade == 255, "glitter persistido degradado");
    cores_montar_personalizada(&cor, 10, 20, 30, MAT_METALICO);
    cores_respeitar_console(&c, &cor);
    VERIFICAR(cor.material == MAT_METALICO, "metalico preservado");
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    SDL_SetMainReady();
    testar_gravacao_atomica();
    testar_paleta_e_arquivo();
    testar_materiais_por_console();
    testar_camadas();
    testar_brilho_e_hsv();
    return testes_resumo("test_cores");
}
