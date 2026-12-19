/* Menu real do app: percorre pelo teclado ate Configuracoes de video, escolhe
   os shaders, confere a persistencia em fofita_menu.cfg e os padroes.
   Executar numa copia do pacote (usa os assets e grava a configuracao). */
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "../video_audio.h"
#include "../ui_carousel.h"
#include "../ui_menu.h"
#include "../ui_game_view.h"
#include "../shader_manager.h"
#include "../app_paths.h"
#include "../console_registry.h"
#include "test_util.h"

bool em_menu = true; /* definido em mini_frontend.c no app */

static void tecla(SDL_Keycode t) {
    VERIFICAR(ui_menu_tecla(t, 0) == MENU_ACAO_NENHUMA, "tecla %d saiu do menu", (int)t);
}

static void desenhar(void) {
    SDL_PumpEvents();
    ui_menu_desenhar();
    SDL_RenderPresent(renderer);
}

static int config_contem(const char *esperado) {
    FILE *f = fopen("fofita_menu.cfg", "r");
    char linha[1024];
    int achou = 0;
    while (f && fgets(linha, sizeof(linha), f)) {
        linha[strcspn(linha, "\r\n")] = '\0';
        if (!strcmp(linha, esperado)) achou = 1;
    }
    if (f) fclose(f);
    return achou;
}

/* Somente na copia descartavel da CI: arquivos sentinela, nunca carregados
   como DLL nem executados como ROM. Nao sobrescrever cores reais do pacote. */
static int criar_sentinela(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f) { fclose(f); return 1; }
    f = fopen(path, "wb");
    if (!f) return 0;
    int ok = fputs("UI fixture only", f) >= 0;
    return fclose(f) == 0 && ok;
}

static int preparar_consoles(void) {
    size_t count = 0;
    const ConsoleConfig *all = console_registry_get_all(&count);
    for (size_t i=0; i<count; ++i) {
        const ConsoleConfig *c=&all[i];
        /* SNES exercita a descoberta do alternativo sem o principal. */
        const char *core = !strcmp(c->id,"snes") ? c->core_alternativo : c->caminho_core;
        if (!criar_sentinela(core)) return 0;
        char path[256];
        int n=snprintf(path,sizeof(path),"%s/teste_ui%s",c->pasta_roms,c->extensoes[0]);
        if (n<=0 || (size_t)n>=sizeof(path) || !criar_sentinela(path)) return 0;
    }
    return 1;
}

static void testar_lista_consoles(void) {
    size_t count=0;
    const ConsoleConfig *all=console_registry_get_all(&count);
    VERIFICAR(count==14,"cadastro dos 14 consoles");
    tecla(SDLK_LEFT); tecla(SDLK_LEFT);
    tecla(SDLK_RETURN); tecla(SDLK_RETURN);
    VERIFICAR(config_contem("ocultar_sem_roms=1"),"borda dos jogos mantém o foco na lateral");
    tecla(SDLK_RETURN); tecla(SDLK_ESCAPE); tecla(SDLK_RIGHT);
    tecla(SDLK_UP);
    tecla(SDLK_LEFT); tecla(SDLK_LEFT);
    tecla(SDLK_RETURN); tecla(SDLK_RETURN);
    VERIFICAR(config_contem("ocultar_sem_roms=1"),"borda dos consoles mantém o foco na lateral");
    tecla(SDLK_RETURN); tecla(SDLK_ESCAPE); tecla(SDLK_RIGHT);
    for(size_t i=0; i<count; ++i) {
        const ConsoleConfig *c=ui_menu_console_atual();
        VERIFICAR(c==&all[i],"navegacao esperava %s",all[i].id);
        VERIFICAR(ui_game_view_get()==(!strcmp(all[i].id,"nes")?GAME_VIEW_CARD:GAME_VIEW_CARTRIDGE),
                  "exibição isolada em %s",all[i].id);
        VERIFICAR(ui_card_layout_get()==(!strcmp(all[i].id,"nes")?CARD_LAYOUT_GRID:CARD_LAYOUT_3),
                  "layout isolado em %s",all[i].id);
        VERIFICAR(carousel_total_visiveis()==1,"ROM isolada em %s",all[i].id);
        const char *rom=obter_caminho_jogo_atual();
        VERIFICAR(rom && !strncmp(rom,all[i].pasta_roms,strlen(all[i].pasta_roms)),
                  "pasta de ROM de %s",all[i].id);
        desenhar();
        tecla(SDLK_RIGHT);
    }
    VERIFICAR(ui_menu_console_atual()==&all[0],"volta ao primeiro console");
    /* A faixa tem menos espaco do que 14 slots: mouse chega aos ultimos
       sistemas pelas setas e seleciona os icones sem precisar de teclado. */
    for(size_t i=1;i<count;++i) {
        VERIFICAR(ui_menu_clique(FOFITA_UI_W-26,60)==MENU_ACAO_NENHUMA,"clique avancar");
        VERIFICAR(ui_menu_console_atual()==&all[i],"mouse avancar: %s",all[i].id);
    }
    VERIFICAR(ui_menu_clique(FOFITA_UI_W-26,60)==MENU_ACAO_NENHUMA,"clique volta inicio");
    VERIFICAR(ui_menu_console_atual()==&all[0],"mouse circula");
    VERIFICAR(ui_menu_clique(104,60)==MENU_ACAO_NENHUMA,"clique anterior");
    VERIFICAR(ui_menu_console_atual()==&all[count-1],"mouse retorna Dreamcast");
    VERIFICAR(ui_menu_clique(FOFITA_UI_W-26,60)==MENU_ACAO_NENHUMA,"clique inicio novamente");
    VERIFICAR(ui_menu_console_atual()==&all[0],"mouse reinicia selecao");
    /* No layout inicial, o segundo slot representa NES. */
    VERIFICAR(ui_menu_clique(343,35)==MENU_ACAO_NENHUMA,"clique NES");
    VERIFICAR(ui_menu_console_atual()==&all[1],"selecao direta NES");
    tecla(SDLK_LEFT);
    tecla(SDLK_h);
    VERIFICAR(ui_menu_console_atual()==&all[1],"ocultar preserva os demais");
    VERIFICAR(config_contem("oculto=atari2600"),"persistencia do console oculto");
    VERIFICAR(ui_menu_tecla(SDLK_h,KMOD_SHIFT)==MENU_ACAO_NENHUMA,"restaurar ocultos");
    VERIFICAR(!config_contem("oculto=atari2600"),"restaurar remove a preferencia");
    tecla(SDLK_LEFT);
    VERIFICAR(ui_menu_console_atual()==&all[0],"Atari restaurado");
    tecla(SDLK_DOWN);
}

static void selecionar_nes(void) {
    tecla(SDLK_UP); tecla(SDLK_RIGHT); tecla(SDLK_DOWN);
    VERIFICAR(ui_menu_console_atual() && !strcmp(ui_menu_console_atual()->id,"nes"),
              "biblioteca do NES selecionada");
}

static bool testar_biblioteca(void) {
    const char *arquivo="fofita_favoritos.cfg";
    const char *rom_nes="roms/nes/Metroid (USA).nes";
    const char *rom_gb="roms/gb/teste_ui.gb";
    if(!criar_sentinela(rom_nes)) return false;
    remove(arquivo);
    init_carousel();
    if(!ui_menu_init()) return false;
    selecionar_nes();
    VERIFICAR(carousel_total_visiveis()==2,"dois jogos no NES");
    VERIFICAR(carousel_alternar_favorito(rom_nes) && carousel_alternar_favorito(rom_gb),
              "preparar favoritos de dois sistemas");
    VERIFICAR(ui_menu_clique(43,331)==MENU_ACAO_NENHUMA,"abrir tabela de sistemas");
    desenhar();
    for(int i=0;i<4;++i) tecla(SDLK_UP);
    tecla(SDLK_RETURN); tecla(SDLK_ESCAPE);
    VERIFICAR(carousel_filtros().com_capa && carousel_total_visiveis()==1,
              "somente jogo com capa no NES");
    VERIFICAR(ui_menu_clique(43,331)==MENU_ACAO_NENHUMA,"reabrir tabela de sistemas");
    tecla(SDLK_RETURN); /* Atari */
    tecla(SDLK_DOWN); tecla(SDLK_RETURN); /* NES */
    tecla(SDLK_ESCAPE);
    VERIFICAR(ui_menu_console_atual() && !strcmp(ui_menu_console_atual()->id,"snes"),
              "remover NES seleciona o próximo sistema habilitado");

    VERIFICAR(ui_menu_clique(43,388)==MENU_ACAO_NENHUMA,"abrir grade global pelo coração");
    VERIFICAR(carousel_total_visiveis()==2,"grade ignora os filtros do Dashboard");
    desenhar();
    const ConsoleConfig *primeiro=carousel_console_atual();
    VERIFICAR(ui_menu_clique(730,200)==MENU_ACAO_NENHUMA,"selecionar segundo favorito na grade do Dashboard");
    const ConsoleConfig *segundo=carousel_console_atual();
    VERIFICAR(primeiro && segundo && primeiro!=segundo &&
              ((strcmp(primeiro->id,"nes")==0 && strcmp(segundo->id,"gb")==0) ||
               (strcmp(primeiro->id,"gb")==0 && strcmp(segundo->id,"nes")==0)),
              "grade reúne favoritos NES e GB");
    VERIFICAR(ui_menu_tecla(SDLK_RETURN,0)==MENU_ACAO_INICIAR_JOGO,
              "confirmar na grade abre o jogo em foco");
    /* O botao Voltar foi retirado: o canto antigo dele nao fecha mais a grade. */
    VERIFICAR(ui_menu_clique(1195,65)==MENU_ACAO_NENHUMA && carousel_total_visiveis()==2,
              "sem botao Voltar nos favoritos");
    VERIFICAR(ui_menu_tecla(SDLK_ESCAPE,0)==MENU_ACAO_NENHUMA,"voltar da grade pelo teclado");
    VERIFICAR(ui_menu_console_atual() && !strcmp(ui_menu_console_atual()->id,"snes"),
              "voltar da grade preserva o sistema do Dashboard");

    VERIFICAR(ui_menu_clique(43,331)==MENU_ACAO_NENHUMA,"voltar à tabela");
    tecla(SDLK_UP); tecla(SDLK_UP);
    tecla(SDLK_RETURN); /* Marcar todos */
    tecla(SDLK_RETURN); /* Desmarcar todos */
    VERIFICAR(!ui_menu_console_atual() && !obter_caminho_jogo_atual(),
              "nenhum sistema marcado deixa a biblioteca vazia");
    desenhar();
    tecla(SDLK_RETURN); tecla(SDLK_ESCAPE);
    VERIFICAR(ui_menu_console_atual()!=NULL,"marcar todos recupera o cabeçalho");
    ui_menu_fechar();
    fechar_carousel();

    init_carousel();
    if(!ui_menu_init()) return false;
    VERIFICAR(!carousel_filtros().favoritos && !carousel_filtros().com_capa,"nova sessão sem filtros");
    VERIFICAR(ui_menu_clique(43,388)==MENU_ACAO_NENHUMA,"reabrir grade após reiniciar");
    VERIFICAR(carousel_total_visiveis()==2,"favoritos dos dois sistemas persistem");
    tecla(SDLK_ESCAPE);
    ui_menu_fechar();
    fechar_carousel();
    VERIFICAR(remove(arquivo)==0,"remover dados de favoritos da cópia de teste");
    VERIFICAR(remove(rom_nes)==0,"remover sentinela com capa da cópia de teste");
    return true;
}

int main(int argc, char **argv) {
    /* Impede uso acidental do teste numa instalacao pessoal. */
    if (argc!=2 || strcmp(argv[1],"--copia-ci")!=0) return 2;
    SDL_SetMainReady();
    /* O runner inicia de outra pasta no Windows: detectar mesmo antes de
       normalizar o CWD; a resolucao e identica a do loader Libretro. */
    /* A pasta de teste contém apenas os dois cores reais do workflow. */
    size_t count=0;
    const ConsoleConfig *all=console_registry_get_all(&count);
    for (size_t i=0;i<count;++i) {
        int esperado=!strcmp(all[i].id,"nes") || !strcmp(all[i].id,"gb") ||
                     !strcmp(all[i].id,"gbc");
        VERIFICAR(console_registry_esta_ativo(&all[i])==esperado,
                  "visibilidade sem DLL: %s",all[i].id);
    }
    if (!app_enter_install_directory()) return 2;
    if (!preparar_consoles()) return 2;
    remove("fofita_menu.cfg");
    FILE *cfg=fopen("fofita_menu.cfg","w");
    if(!cfg) return 2;
    fputs("video_dmg1_ghost=7\nvideo_dmg2_grade=90\nvisual_console=nes|1|2\n",cfg);
    if(fclose(cfg)!=0) return 2;
    if (!init_video_audio()) { fprintf(stderr, "%s\n", SDL_GetError()); return 2; }
    init_carousel();
    if (!ui_menu_init()) return 2;
    testar_lista_consoles();
    VERIFICAR(video_shader == SHADER_NENHUM, "sem configuracao o shader fica desligado");
    VERIFICAR(video_escala==0 && video_filtro==VIDEO_FILTRO_SHARP,"politica automatica de escala e filtro");

    /* O funil abre a biblioteca. O editor fica nas configurações de vídeo. */
    VERIFICAR(ui_menu_clique(43,331)==MENU_ACAO_NENHUMA,"abrir filtros de jogos");
    tecla(SDLK_ESCAPE);
    VERIFICAR(ui_menu_clique(43,277)==MENU_ACAO_NENHUMA,"abrir configuracoes");
    tecla(SDLK_DOWN); tecla(SDLK_RETURN); /* Vídeo */
    tecla(SDLK_DOWN); tecla(SDLK_RETURN); /* Editor de efeitos */
    desenhar();
    tecla(SDLK_RETURN); /* dropdown */
    tecla(SDLK_DOWN); tecla(SDLK_ESCAPE); /* cancelar escolha */
    tecla(SDLK_RETURN); tecla(SDLK_DOWN); tecla(SDLK_RETURN); /* LCD */
    tecla(SDLK_DOWN); tecla(SDLK_RIGHT); /* Verde */
    desenhar();
    tecla(SDLK_RIGHT); desenhar(); /* Pocket */
    tecla(SDLK_LEFT); desenhar(); /* Verde */
    tecla(SDLK_DOWN); tecla(SDLK_RIGHT); /* ghost 7 -> 12 */
    desenhar();
    VERIFICAR(video_shader==SHADER_NENHUM && shader_dmg_obter(SHADER_DMG_VERDE).ghost==7,
              "rascunho nao altera o motor");
    tecla(SDLK_ESCAPE);
    VERIFICAR(config_contem("video_dmg1_ghost=7"),"cancelar preserva arquivo");
    tecla(SDLK_RETURN); tecla(SDLK_RETURN); tecla(SDLK_DOWN); tecla(SDLK_RETURN);
    tecla(SDLK_DOWN); tecla(SDLK_RIGHT);
    tecla(SDLK_DOWN); tecla(SDLK_RIGHT);
    for(int i=0;i<4;++i) tecla(SDLK_DOWN); /* Aplicar */
    tecla(SDLK_RETURN);
    VERIFICAR(video_shader==SHADER_DMG_VERDE,"aplicar variante");
    VERIFICAR(shader_dmg_obter(SHADER_DMG_VERDE).ghost==12,"aplicar ajuste");
    VERIFICAR(config_contem("video_shader=4") && config_contem("video_dmg1_ghost=12") &&
              config_contem("video_dmg2_grade=90"),"persistencia isolada");
    /* Reabrir o app: a escolha precisa voltar do arquivo. */
    tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE);
    ui_menu_fechar();
    video_shader = SHADER_NENHUM;
    if (!ui_menu_init()) return 2;
    VERIFICAR(video_shader == SHADER_DMG_VERDE, "preferencia apos reabrir: %d", video_shader);
    VERIFICAR(shader_dmg_obter(SHADER_DMG_VERDE).ghost==12,"ajuste apos reabrir");

    tecla(SDLK_UP);
    tecla(SDLK_RIGHT);
    VERIFICAR(ui_game_view_get()==GAME_VIEW_CARD && ui_card_layout_get()==CARD_LAYOUT_GRID,
              "visualização do NES persistiu após reabrir");
    tecla(SDLK_DOWN);

    /* Restaurar padroes desliga o shader. */
    tecla(SDLK_PAGEDOWN); tecla(SDLK_RETURN);
    tecla(SDLK_DOWN); tecla(SDLK_RETURN);
    for (int i = 0; i < 2; ++i) tecla(SDLK_DOWN);
    tecla(SDLK_RETURN);
    desenhar();
    VERIFICAR(video_shader == SHADER_NENHUM, "restaurar padroes: %d", video_shader);
    VERIFICAR(config_contem("video_shader=0"), "padrao nao foi salvo");
    VERIFICAR(config_contem("video_dmg1_ghost=20") && config_contem("video_dmg2_grade=62"),
              "restaurar defaults DMG");

    tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE);
    ui_menu_focar_carrossel();
    tecla(SDLK_UP); tecla(SDLK_LEFT);
    VERIFICAR(ui_menu_console_atual()==&all[0],"voltar ao Atari");
    VERIFICAR(ui_menu_clique(43,445)==MENU_ACAO_NENHUMA,"abrir customização");
    tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RETURN);
    tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RETURN);
    VERIFICAR(ui_game_view_get()==GAME_VIEW_CARD && ui_card_layout_get()==CARD_LAYOUT_5,
              "Atari em carrossel de cinco cards");
    VERIFICAR(config_contem("visual_console=atari2600|1|1") &&
              config_contem("visual_console=nes|1|2"),"preferências independentes no arquivo");
    tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE);

    ui_menu_fechar();
    fechar_carousel();
    char rom_atari[256];
    snprintf(rom_atari,sizeof(rom_atari),"%s/teste_ui%s",all[0].pasta_roms,all[0].extensoes[0]);
    VERIFICAR(remove(rom_atari)==0,"remover sentinela Atari da cópia de teste");
    init_carousel();
    if(!ui_menu_init()) return 2;
    VERIFICAR(ui_menu_console_atual()==&all[0] && carousel_total_visiveis()==0,
              "Atari instalado e sem ROM");
    tecla(SDLK_LEFT); tecla(SDLK_RETURN); tecla(SDLK_RETURN);
    VERIFICAR(ui_menu_console_atual()==&all[1] && config_contem("ocultar_sem_roms=1"),
              "filtro retira console vazio");
    tecla(SDLK_RETURN);
    VERIFICAR(config_contem("ocultar_sem_roms=0"),"filtro pode ser desativado");
    tecla(SDLK_ESCAPE); tecla(SDLK_RIGHT); tecla(SDLK_UP); tecla(SDLK_LEFT);
    VERIFICAR(ui_menu_console_atual()==&all[0] && ui_card_layout_get()==CARD_LAYOUT_5,
              "Atari vazio reaparece com layout salvo");
    ui_menu_fechar();
    fechar_carousel();
    if(!testar_biblioteca()) return 2;
    fechar_video_audio();
    remove("fofita_menu.cfg");
    return testes_resumo("test_menu");
}
