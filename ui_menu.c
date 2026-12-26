#include "imagem_segura.h"
#include "previa_cena.h"
#include "ui_menu.h"
#include "config_atomica.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_overlay_palette.h"
#include "ui_shapes.h"
#include "ui_carousel.h"
#include "ui_game_view.h"
#include "ui_cards.h"
#include "input_bindings.h"
#include "video_audio.h"
#include "shader_manager.h"
#include "video_config.h"
#include "ui_wallpaper.h"
#include "cartridge_color_ui.h"
#include "cartridge_color.h"
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <stdlib.h>
#include <math.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_ITENS 32
#define MAX_OCULTOS 32
#define TAM_ID 32
#define ARQUIVO_CONFIG "fofita_menu.cfg"
#define DURACAO_AVISO_MS 3500

/* Layout responsivo: faixa superior compacta, carrossel e area livre inferior. */
#define ALTURA_CABECALHO 92
#define ALTURA_TITULO 48
#define AREA_ANIMACAO_FUTURA 104
#define SLOT_W 112
#define SLOT_H 58
#define CABECALHO_SLOTS 5
#define CAB_PILULA_Y 12
#define CAB_PILULA_H 66
#define CAB_PAD 12
#define CAB_GAP 10
#define CAB_TECLA_W 38
#define CAB_TECLA_H 30
#define ICONE_MAX_W 84
#define ICONE_MAX_H 54
#define SETA_TAM 24
#define SIDEBAR_RECOLHIDA 78
#define SIDEBAR_ITEM_H 54
#define SIDEBAR_ICON 29
#define TOTAL_ACOES_LATERAIS 6

typedef enum { FOCO_CABECALHO, FOCO_CARROSSEL, FOCO_SAIR, FOCO_SIDEBAR } Foco;
typedef enum {
    LATERAL_CONQUISTAS, LATERAL_CONFIGURACOES, LATERAL_FILTROS,
    LATERAL_FAVORITOS, LATERAL_CUSTOMIZACAO, LATERAL_SAIR
} AcaoLateral;

typedef struct {
    const ConsoleConfig *cfg;
    SDL_Texture *icone;
    int icone_w, icone_h;
} ItemConsole;

/* So entram aqui os consoles ativos (com nucleo disponivel). */
static ItemConsole itens[MAX_ITENS];
static int total_itens = 0;

/* Consoles do cabecalho = ativos que o usuario nao ocultou. Guarda indices de 'itens'. */
static int visiveis[MAX_ITENS];
static int total_visiveis = 0;
static int sel = 0;   /* posicao dentro de 'visiveis' */

static char ocultos[MAX_OCULTOS][TAM_ID];
static int total_ocultos = 0;

/* A textura, inclusive os quadros de GIF, pertence a ui_wallpaper.c. */
/* Apenas um mapa pequeno de brilho: nao manter a imagem completa na RAM. */
#define MAPA_BRILHO_W 96
#define MAPA_BRILHO_H 54
static Uint8 mapa_brilho[MAPA_BRILHO_W * MAPA_BRILHO_H];
static int mapa_brilho_valido = 0;
static SDL_Texture *seta_esq = NULL;
static SDL_Texture *seta_dir = NULL;
static SDL_Texture *icones_laterais[TOTAL_ACOES_LATERAIS] = {0};
static const char *const nomes_arquivos[TOTAL_ACOES_LATERAIS] = {
    "trophy", "settings", "filter", "heart", "bucket", "out"
};
/* Light = icones escuros; Dark = claros, Colorful = cores individuais. */
typedef enum { PRESET_LIGHT, PRESET_DARK, PRESET_COLORFUL } Preset;
static const char *const nomes_presets[] = {"Light", "Dark", "Colorful"};
static Preset manual_preset = PRESET_LIGHT;
static Preset auto_preset = PRESET_LIGHT;
static int contraste_automatico = 1;
/* Controle independente dos presets de icones da sidebar. */
typedef enum { TEXTO_AUTOMATICO, TEXTO_LIGHT, TEXTO_DARK } ModoTexto;
static ModoTexto modo_texto = TEXTO_AUTOMATICO;
static const char *const nomes_modos_texto[] = {"Automatico", "Light", "Dark"};
static char wallpaper_path[512] = "ui/wallpapers/bk-01.jpg"; /* exibido */
static char wallpaper_universal[512] = "ui/wallpapers/bk-01.jpg";
typedef struct {
    char console[TAM_ID];
    char caminho[512];
} WallpaperConsole;
static WallpaperConsole wallpapers_console[MAX_ITENS];
static int total_wallpapers_console = 0;
/* 0: alterar o wallpaper universal; 1: alterar somente o console em foco. */
static int wallpaper_escopo_console = 0;
static int wallpapers_animados = 1;
static int tela_wallpapers = 0;
static int opcao_wallpapers = 0;
#define TOTAL_OPCOES_WALLPAPERS 5
#define MAX_WALLPAPERS 64
static char wallpapers[MAX_WALLPAPERS][512];
static int total_wallpapers = 0;
static int wallpaper_indice = 0;
static int tela_aparencia = 0;
static int opcao_aparencia = 0;
/* Submenu, sem adicionar botoes fixos a sidebar aprovada. */
static int tela_estilo_lateral = 0;
static int opcao_estilo_lateral = 0;
static int sidebar_pilula = 1;
static int consoles_cabecalho_visivel = 1;
static int consoles_pilula = 1;
#define MAX_PACOTES_USUARIO 32
#define TAM_PACOTE 48
static char pacotes_usuario[MAX_PACOTES_USUARIO][TAM_PACOTE];
static int total_pacotes_usuario = 0;
static char pacote_usuario_selecionado[TAM_PACOTE] = "";
/* Aparencia dos icones dos consoles, independente do pacote da sidebar. */
static int tela_estilo_consoles = 0;
static int opcao_estilo_consoles = 0;
/* Submenu proprio para escolher formato e quantidade de cards digitais. */
static int tela_visualizacao = 0;
static int opcao_visualizacao = 0;
static char pacote_consoles[TAM_PACOTE] = "";
static char pacotes_consoles[MAX_PACOTES_USUARIO][TAM_PACOTE];
static int total_pacotes_consoles = 0;
#define TOTAL_OPCOES_APARENCIA 7
#define TOTAL_OPCOES_LATERAL 6
#define TOTAL_OPCOES_CONSOLES 5
#define TOTAL_OPCOES_VISUALIZACAO 6
static int tela_previa_wallpaper = 0;
static int preview_indice = 0;
static SDL_Texture *preview_textura = NULL;
static char preview_custom_path[1024] = "";

static int item_lateral = LATERAL_CONFIGURACOES;
static int tela_configuracoes = 0;
typedef enum { BIBLIOTECA_FECHADA, BIBLIOTECA_FILTROS, BIBLIOTECA_FAVORITOS } TelaBiblioteca;
static TelaBiblioteca tela_biblioteca;
static int opcao_biblioteca;
static bool sistema_excluido[MAX_ITENS];
static int sistemas_biblioteca[MAX_ITENS], total_sistemas_biblioteca;
static size_t quantidade_roms[MAX_ITENS];

static int opcao_configuracoes = 0;
static int total_opcoes_config = 4;
/* Submenu de remapeamento, sem modificar sidebar ou Aparencia. */
static int tela_controles=0;
static int opcao_controles=0;
static int dispositivo_controles=0; /* 0: teclado; 1: controle SDL2 */
static int capturando_controle=0;
#define TOTAL_OPCOES_CONTROLES (INPUT_BIND_COUNT+3)
/* Editor transacional: mudar a copia nao altera o jogo nem o arquivo. */
static int efeito_modo, efeito_foco, efeito_dropdown, efeito_escolha, efeito_previa_foco;
static DmgAjustes efeito_dmg[DMG_VARIANTES];
static GbcAjustes efeito_gbc[GBC_VARIANTES];
static int efeito_gbc_variante;
static int efeito_lcd(void) { return efeito_modo>=SHADER_DMG_ORIGINAL && efeito_modo<=SHADER_DMG_CLASSICO; }
static int efeito_gbc_ativo(void) { return efeito_modo==SHADER_GBC_LCD; }
/* Sliders: 3 no DMG (ghosting, grade, sombras) e 4 no GBC (sem ghosting). */
static int efeito_nsliders(void) { return efeito_lcd()?3:efeito_gbc_ativo()?4:0; }
static int efeito_idx_restaurar(void) { return 2+efeito_nsliders(); }
static int efeito_idx_aplicar(void) { return efeito_nsliders()?efeito_idx_restaurar()+1:1; }
static int efeito_total(void) { return efeito_nsliders()?efeito_idx_aplicar()+2:3; }
static int efeito_familia(void) { return efeito_lcd()?1:efeito_modo==SHADER_GBC_LCD?2:0; }
static const char *const efeito_familias[]={"Nenhum","LCD","LCD GBC"};
static const char *const efeito_variantes[]={"Original","Verde suave","Pocket","Verde classico"};
static const char *const efeito_gbc_nomes[GBC_VARIANTES]={"GBC classico","GBC nitido","GBC luz forte"};
static const char *const efeito_gbc_sliders[4]={"Luz ambiente","Correcao de cor","Grade LCD","Translucidez"};
static int efeito_ultimo_dmg=SHADER_DMG_ORIGINAL;
static void efeito_selecionar_familia(int familia) {
    efeito_modo=familia==1?efeito_ultimo_dmg:familia==2?SHADER_GBC_LCD:SHADER_NENHUM;
    efeito_foco=0; efeito_dropdown=0;
}
static int efeito_passo(int v,int delta) {
    v+=delta*5; return v<0?0:v>100?100:v;
}
static int *efeito_campo(int foco_atual) {
    if(foco_atual<2 || foco_atual>=2+efeito_nsliders()) return NULL;
    if(efeito_gbc_ativo()) {
        GbcAjustes *g=&efeito_gbc[efeito_gbc_variante];
        return foco_atual==2?&g->luz:foco_atual==3?&g->cor:foco_atual==4?&g->grade:&g->transl;
    }
    DmgAjustes *a=&efeito_dmg[efeito_modo-SHADER_DMG_ORIGINAL];
    return foco_atual==2?&a->ghost:foco_atual==3?&a->grade:&a->sombra;
}
static void efeito_voltar(void) {
    efeito_previa_foco=0;
    previa_cena_fechar(); shader_fechar(); shader_limpar_falha();
    efeito_dropdown=0; tela_configuracoes=2; opcao_configuracoes=1; total_opcoes_config=4;
}

static Foco foco = FOCO_CARROSSEL;
static Foco foco_antes_da_lateral = FOCO_CARROSSEL;
/* Visibilidade temporaria da sidebar: nao afeta a geometria do carrossel. */
static int sidebar_visivel = 1;
static bool controle_presente;
static char titulo_pausado[256];

static char aviso[128] = "";
static Uint32 aviso_ate = 0;

void ui_menu_jogo_pausado(const char *titulo) {
    snprintf(titulo_pausado,sizeof(titulo_pausado),"%s",titulo?titulo:"");
    if(titulo) aviso_ate=0;
}
static void limpar_cache_arredondado(void);

/* Menu unico, compacto e translucido. Mesmo retangulo controla
   renderizacao, clique e contorno da selecao. */
static void obter_geometria_sidebar(int vh, SDL_Rect *painel, int *lista_y,
                                   int *h_item, int *aberta) {
    if(aberta) *aberta=0;  /* parametro mantido para compatibilidade interna */
    int h=420;
    if(h>vh-28) h=vh-28;
    if(h<180) h=180;
    painel->x=12;
    painel->w=62;
    painel->h=h;
    painel->y=(vh-h)/2;
    int passo=(h-42)/TOTAL_ACOES_LATERAIS;
    if(passo>57) passo=57;
    if(passo<29) passo=29;
    if(h_item) *h_item=passo;
    if(lista_y) *lista_y=painel->y+(h-passo*TOTAL_ACOES_LATERAIS)/2;
}

/* ---------- configuracao (consoles ocultos) ---------- */

static int indice_oculto(const char *id) {
    for (int i = 0; i < total_ocultos; ++i)
        if (strcmp(ocultos[i], id) == 0) return i;
    return -1;
}

static int esta_oculto(const char *id) {
    return indice_oculto(id) >= 0;
}

static void definir_oculto(const char *id, int ocultar) {
    int i = indice_oculto(id);

    if (ocultar && i < 0 && total_ocultos < MAX_OCULTOS) {
        snprintf(ocultos[total_ocultos++], TAM_ID, "%s", id);
    } else if (!ocultar && i >= 0) {
        memmove(ocultos[i], ocultos[i + 1], (size_t)(total_ocultos - i - 1) * TAM_ID);
        total_ocultos--;
    }
}

static int carregar_wallpaper_exibido(const char *caminho);
static void sincronizar_wallpaper_console(void);

static int indice_wallpaper_console(const char *id) {
    if(!id || !*id) return -1;
    for(int i=0;i<total_wallpapers_console;++i)
        if(!strcmp(wallpapers_console[i].console,id)) return i;
    return -1;
}
/* Salva caminhos por ID do console, independente da ordem do cabecalho. */
static void definir_wallpaper_console(const char *id,const char *caminho) {
    if(!id || !*id) return;
    int i=indice_wallpaper_console(id);
    if(!caminho || !*caminho) {
        if(i>=0) {
            memmove(&wallpapers_console[i],&wallpapers_console[i+1],
                    (size_t)(total_wallpapers_console-i-1)*sizeof(wallpapers_console[0]));
            --total_wallpapers_console;
        }
        return;
    }
    size_t n=strlen(caminho);
    if(n>=sizeof(wallpapers_console[0].caminho)) return;
    if(i<0) {
        if(total_wallpapers_console>=MAX_ITENS) return;
        i=total_wallpapers_console++;
    }
    snprintf(wallpapers_console[i].console,
             sizeof(wallpapers_console[i].console),"%s",id);
    snprintf(wallpapers_console[i].caminho,
             sizeof(wallpapers_console[i].caminho),"%s",caminho);
}
static const char *wallpaper_do_console(const ConsoleConfig *c) {
    if(c) {
        int i=indice_wallpaper_console(c->id);
        if(i>=0 && wallpapers_console[i].caminho[0])
            return wallpapers_console[i].caminho;
    }
    return wallpaper_universal;
}

/* O menu persiste os ajustes; o motor aplica apenas no contexto GL. */
static DmgAjustes dmg_ajustes[DMG_VARIANTES];
static void sincronizar_dmg(void) {
    for(int i=0;i<DMG_VARIANTES;++i)
        shader_dmg_definir(SHADER_DMG_ORIGINAL+i,dmg_ajustes[i]);
}
static GbcAjustes gbc_ajustes[GBC_VARIANTES];
static int gbc_variante;
static void efeito_abrir(void) {
    efeito_modo=(shader_temporal(video_shader)||video_shader==SHADER_GBC_LCD)
        ?video_shader:SHADER_NENHUM;
    efeito_ultimo_dmg=efeito_lcd()?efeito_modo:SHADER_DMG_ORIGINAL;
    memcpy(efeito_dmg,dmg_ajustes,sizeof(efeito_dmg));
    memcpy(efeito_gbc,gbc_ajustes,sizeof(efeito_gbc));
    efeito_gbc_variante=gbc_variante;
    efeito_foco=efeito_dropdown=efeito_previa_foco=0;
    tela_configuracoes=3;
    previa_cena_reset();
}

static void sincronizar_gbc(void) { shader_gbc_definir(gbc_ajustes[gbc_variante]); }
typedef struct { bool definido; GameViewMode modo; CardLayout layout; } VisualConsole;
static VisualConsole visual_consoles[MAX_ITENS];
static GameViewMode modo_legado;
static CardLayout layout_legado;
static bool ocultar_sem_roms;
static const ConsoleConfig *console_controles;

static int indice_console_id(const char *id) {
    size_t n=0;
    const ConsoleConfig *todos=console_registry_get_all(&n);
    for(size_t i=0;i<n && i<MAX_ITENS;++i)
        if(!strcmp(id,todos[i].id)) return (int)i;
    return -1;
}

static void carregar_config(void) {
    memset(visual_consoles,0,sizeof(visual_consoles));
    modo_legado=GAME_VIEW_CARTRIDGE;
    layout_legado=CARD_LAYOUT_3;
    ocultar_sem_roms=false;
    total_ocultos=0;
    video_dmg_padroes(dmg_ajustes);
    sincronizar_dmg();
    video_gbc_padroes(gbc_ajustes); gbc_variante=0;
    sincronizar_gbc();
    video_escala=0; video_filtro=VIDEO_FILTRO_SHARP;
    FILE *f = fopen(ARQUIVO_CONFIG, "r");
    if (!f) return;

    char linha[1200];
    while (fgets(linha, sizeof(linha), f)) {
        linha[strcspn(linha, "\r\n")] = '\0';
        if (strncmp(linha, "oculto=", 7) == 0 && linha[7] != '\0')
            definir_oculto(linha + 7, 1);
        else if(!strncmp(linha,"ocultar_sem_roms=",17))
            ocultar_sem_roms=!strcmp(linha+17,"1");
        else if(!strncmp(linha,"visual_console=",15)) {
            char id[TAM_ID]; unsigned modo, layout; int fim=0;
            if(sscanf(linha+15,"%31[a-z0-9_-]|%1u|%1u%n",id,&modo,&layout,&fim)==3 &&
               fim && !linha[15+fim] && modo<=GAME_VIEW_CARD && layout<=CARD_LAYOUT_GRID) {
                int i=indice_console_id(id);
                if(i>=0) visual_consoles[i]=(VisualConsole){true,modo,layout};
            }
        }
        else if (strncmp(linha, "wallpaper=", 10)==0 && linha[10])
            snprintf(wallpaper_universal,sizeof(wallpaper_universal),"%s",linha+10);
        else if (strncmp(linha, "wallpaper_console=", 18)==0) {
            const char *valor=linha+18;
            const char *separador=strchr(valor,'|');
            if(separador && separador>valor && separador[1]) {
                char id[TAM_ID];
                size_t tamanho=(size_t)(separador-valor);
                if(tamanho<sizeof(id)) {
                    memcpy(id,valor,tamanho);
                    id[tamanho]='\0';
                    definir_wallpaper_console(id,separador+1);
                }
            }
        } else if (strncmp(linha,"wallpaper_scope=",16)==0) {
            wallpaper_escopo_console=!strcmp(linha+16,"console");
        } else if (strncmp(linha,"wallpaper_animated=",19)==0) {
            wallpapers_animados=atoi(linha+19)!=0;
        }
        else if (strncmp(linha,"icon_auto=",10)==0)
            contraste_automatico = atoi(linha+10)!=0;
        else if (strncmp(linha,"icon_manual=",12)==0) {
            int v=atoi(linha+12);
            if(v>=0 && v<=2) manual_preset=(Preset)v;
        } else if (strncmp(linha,"text_contrast=",14)==0) {
            const char *valor = linha + 14;
            if (strcmp(valor,"light")==0) modo_texto=TEXTO_LIGHT;
            else if (strcmp(valor,"dark")==0) modo_texto=TEXTO_DARK;
            else modo_texto=TEXTO_AUTOMATICO;
        } else if (strncmp(linha,"sidebar_pack=",13)==0) {
            snprintf(pacote_usuario_selecionado,
                     sizeof(pacote_usuario_selecionado),"%s",linha+13);
        } else if (strncmp(linha,"sidebar_pill=",13)==0) {
            sidebar_pilula=atoi(linha+13)!=0;
        } else if (strncmp(linha,"console_strip=",14)==0) {
            consoles_cabecalho_visivel=atoi(linha+14)!=0;
        } else if (strncmp(linha,"console_pill=",13)==0) {
            consoles_pilula=atoi(linha+13)!=0;
        } else if (strncmp(linha,"console_icon_pack=",18)==0) {
            snprintf(pacote_consoles,sizeof(pacote_consoles),
                     "%s",linha+18);
        } else if (strncmp(linha,"card_layout=",12)==0) {
            const char *valor=linha+12;
            if(!strcmp(valor,"five")) layout_legado=CARD_LAYOUT_5;
            else if(!strcmp(valor,"grid")) layout_legado=CARD_LAYOUT_GRID;
            else layout_legado=CARD_LAYOUT_3;
        } else if (strncmp(linha,"video_",6)==0) {
            VideoPrefs v={.escala=video_escala,.filtro=video_filtro,.proporcao=video_proporcao,.shader=video_shader};
            memcpy(v.dmg,dmg_ajustes,sizeof(v.dmg));
            memcpy(v.gbc,gbc_ajustes,sizeof(v.gbc)); v.gbc_variante=gbc_variante;
            if (video_config_ler_linha(&v,linha)) {
                video_escala=v.escala; video_filtro=v.filtro;
                video_proporcao=v.proporcao; video_shader=v.shader;
                memcpy(dmg_ajustes,v.dmg,sizeof(v.dmg));
                memcpy(gbc_ajustes,v.gbc,sizeof(v.gbc)); gbc_variante=v.gbc_variante;
                sincronizar_dmg(); sincronizar_gbc();
            }
        } else if (strncmp(linha,"game_view=",10)==0) {
            modo_legado=strcmp(linha+10,"card")==0 ? GAME_VIEW_CARD : GAME_VIEW_CARTRIDGE;
        }
    }

    fclose(f);
    /* Escala e filtro deixam de ser escolhas do usuario. */
    video_escala=0; video_filtro=VIDEO_FILTRO_SHARP;
}

static void salvar_config(void) {
    char *temp=NULL;
    FILE *f=config_abrir(ARQUIVO_CONFIG,&temp);
    if (!f) { SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,"Falha ao abrir configuracao temporaria"); return; }

    for (int i = 0; i < total_ocultos; ++i)
        fprintf(f, "oculto=%s\n", ocultos[i]);
    fprintf(f,"wallpaper=%s\nicon_auto=%d\nicon_manual=%d\n",
            wallpaper_universal,contraste_automatico,(int)manual_preset);
    fprintf(f,"wallpaper_scope=%s\nwallpaper_animated=%d\n",
            wallpaper_escopo_console?"console":"universal",wallpapers_animados);
    for(int i=0;i<total_wallpapers_console;++i)
        fprintf(f,"wallpaper_console=%s|%s\n",
                wallpapers_console[i].console,
                wallpapers_console[i].caminho);
    VideoPrefs video={.escala=video_escala,.filtro=video_filtro,.proporcao=video_proporcao,.shader=video_shader};
    memcpy(video.dmg,dmg_ajustes,sizeof(video.dmg));
    memcpy(video.gbc,gbc_ajustes,sizeof(video.gbc)); video.gbc_variante=gbc_variante;
    video_config_gravar(f,&video);
    fprintf(f,"game_view=%s\n",modo_legado==GAME_VIEW_CARD?"card":"cartridge");
    fprintf(f,"card_layout=%s\n",layout_legado==CARD_LAYOUT_GRID?"grid":
            layout_legado==CARD_LAYOUT_5?"five":"three");
    fprintf(f,"ocultar_sem_roms=%d\n",ocultar_sem_roms);
    size_t n_consoles=0;
    const ConsoleConfig *todos=console_registry_get_all(&n_consoles);
    for(size_t i=0;i<n_consoles && i<MAX_ITENS;++i)
        if(visual_consoles[i].definido)
            fprintf(f,"visual_console=%s|%u|%u\n",todos[i].id,
                    (unsigned)visual_consoles[i].modo,(unsigned)visual_consoles[i].layout);
    fprintf(f,"text_contrast=%s\n",
            modo_texto==TEXTO_LIGHT?"light":modo_texto==TEXTO_DARK?"dark":"auto");
    fprintf(f,"sidebar_pack=%s\nsidebar_pill=%d\nconsole_strip=%d\n",
            pacote_usuario_selecionado,sidebar_pilula,
            consoles_cabecalho_visivel);
    fprintf(f,"console_pill=%d\n",consoles_pilula);
    fprintf(f,"console_icon_pack=%s\n",pacote_consoles);

    if(!config_finalizar(f,temp,ARQUIVO_CONFIG,1))
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,"Falha ao salvar configuracao; arquivo anterior preservado");
}

/* ---------- selecao de console ---------- */

static const ConsoleConfig *console_selecionado(void) {
    return total_visiveis > 0 ? itens[visiveis[sel]].cfg : NULL;
}

void ui_menu_abrir_controles(const ConsoleConfig *console) {
    if(!console) { ui_menu_aviso("Selecione um console"); return; }
    console_controles=console;
    input_bindings_select_console(console->id);
    tela_controles=1;
    opcao_controles=dispositivo_controles=capturando_controle=0;
}

static void gravar_visual_console(void) {
    const ConsoleConfig *console=console_selecionado();
    int i=console?indice_console_id(console->id):-1;
    if(i>=0) visual_consoles[i]=(VisualConsole){true,ui_game_view_get(),ui_card_layout_get()};
}

static GameViewMode modo_console(const ConsoleConfig *console) {
    int i=console?indice_console_id(console->id):-1;
    return i>=0 && visual_consoles[i].definido?visual_consoles[i].modo:modo_legado;
}

static bool sistema_disponivel(int i) {
    const ConsoleConfig *c=itens[i].cfg;
    return !esta_oculto(c->id) && (!ocultar_sem_roms || carousel_console_tem_jogos(c));
}

static void aplicar_selecao(void) {
    const ConsoleConfig *console=console_selecionado();
    int i=console?indice_console_id(console->id):-1;
    bool individual=i>=0 && visual_consoles[i].definido;
    ui_game_view_set(modo_console(console));
    ui_card_layout_set(individual?visual_consoles[i].layout:layout_legado);
    carousel_definir_console(console);
    sincronizar_wallpaper_console();
}

static void reconstruir_visiveis(const ConsoleConfig *manter) {
    total_visiveis = 0;
    sel = 0;

    for (int i = 0; i < total_itens; ++i) {
        if(sistema_excluido[i] || !sistema_disponivel(i)) continue;
        if (itens[i].cfg == manter) sel = total_visiveis;
        visiveis[total_visiveis++] = i;
    }
}

static void trocar_console(int direcao) {
    if (total_visiveis < 2) return;
    sel = (sel + direcao + total_visiveis) % total_visiveis;
    aplicar_selecao();
    if(!consoles_cabecalho_visivel) {
        const ConsoleConfig *c=console_selecionado();
        if(c) ui_menu_aviso(c->nome);
    }
}

static void ocultar_console_atual(void) {
    if (total_visiveis < 2) {
        ui_menu_aviso("Nao da para ocultar o unico console");
        return;
    }

    definir_oculto(console_selecionado()->id, 1);
    salvar_config();

    /* O proximo console visivel assume a posicao do que saiu. */
    int antigo = sel;
    reconstruir_visiveis(NULL);
    sel = total_visiveis==0 ? 0 : antigo < total_visiveis ? antigo : total_visiveis - 1;
    aplicar_selecao();
}

static void mostrar_todos_consoles(void) {
    if (total_ocultos == 0) return;

    const ConsoleConfig *atual = console_selecionado();
    total_ocultos = 0;
    salvar_config();
    reconstruir_visiveis(atual);
    aplicar_selecao();
    ui_menu_aviso("Todos os consoles voltaram ao menu");
}

/* ---------- inicializacao ---------- */

static SDL_Texture *carregar_textura(const char *caminho, int *w, int *h) {
    SDL_Texture *tex = imagem_textura(renderer, caminho);

    if (!tex) {
        printf("Aviso: imagem %s nao encontrada.\n", caminho);
        if (w) *w = 0;
        if (h) *h = 0;
        return NULL;
    }

    SDL_QueryTexture(tex, NULL, NULL, w, h);
    return tex;
}

/* Os presets compartilham a mesma logica e os mesmos nomes-base. */
static Preset preset_ativo(void) { return contraste_automatico ? auto_preset : manual_preset; }
UiPreset ui_menu_preset_ativo(void) { return (UiPreset)preset_ativo(); }

UiEstiloJanela ui_menu_estilo_janela(void) {
    const Preset p=preset_ativo();
    /* Icones escuros ou coloridos usam vidro claro; icones claros, azul escuro. */
    const int claro=p!=PRESET_LIGHT;
    UiEstiloJanela e;
    e.veu=(SDL_Color){8,12,24,claro?70:120};
    e.fundo=claro?(SDL_Color){236,246,255,255}:(SDL_Color){22,35,72,255};
    e.borda=claro?(SDL_Color){255,255,255,240}:(SDL_Color){194,209,245,115};
    e.tinta=claro?(SDL_Color){27,43,72,255}:(SDL_Color){245,247,255,255};
    e.suave=claro?(SDL_Color){72,90,128,255}:(SDL_Color){176,189,224,255};
    e.campo=claro?(SDL_Color){214,229,246,255}:(SDL_Color){36,52,96,255};
    e.destaque=p==PRESET_COLORFUL ? (SDL_Color){0xC8,0x46,0x82,235}
              : claro ? (SDL_Color){38,68,116,225}
                      : (SDL_Color){207,220,255,230};
    e.alerta=claro?(SDL_Color){142,78,0,255}:(SDL_Color){255,224,150,255};
    e.botao_cheio=p==PRESET_COLORFUL;
    e.botao=e.botao_cheio ? (SDL_Color){0xC8,0x46,0x82,255} : e.campo;
    e.botao_tinta=e.botao_cheio ? (SDL_Color){255,255,255,255} : e.tinta;
    return e;
}
static SDL_Color icone_cor(int indice) {
    static const SDL_Color cores[6]={{244,192,89,255},{123,176,249,255},
        {104,215,189,255},{248,128,157,255},{192,144,246,255},{248,168,116,255}};
    Preset p=preset_ativo();
    if(p==PRESET_COLORFUL) return cores[indice];
    /* Light = icones claros sobre wallpaper escuro; Dark = icones escuros. */
    return p==PRESET_LIGHT ? (SDL_Color){248,249,255,255}
                           : (SDL_Color){33,45,66,255};
}
/* Media de area para icones de diferentes tamanhos. PNGs oficiais antigos
   e novas artes (template 512x512) recebem o mesmo tratamento. A operacao
   ocorre apenas ao carregar/atualizar os icones, nunca a cada frame. */
static SDL_Texture *icone_textura_preparada(const char *caminho,
                                           const SDL_Color *tingir,
                                           int max_w,int max_h,
                                           int *saida_w,int *saida_h) {
    if(saida_w) *saida_w=0;
    if(saida_h) *saida_h=0;
    SDL_Surface *orig=imagem_carregar(caminho);
    if(!orig) return NULL;
    SDL_Surface *src=SDL_ConvertSurfaceFormat(orig,SDL_PIXELFORMAT_RGBA32,0);
    SDL_FreeSurface(orig);
    if(!src) return NULL;

    if(src->w<=0 || src->h<=0 || max_w<=0 || max_h<=0) {
        SDL_FreeSurface(src);
        return NULL;
    }
    /* Reduz dentro de um limite proporcional, nunca ampliando um arquivo
       pequeno. Preserva o aspecto mesmo em icones largos, como o NES. */
    int tw=src->w,th=src->h;
    if(tw>max_w || th>max_h) {
        float fator=fminf((float)max_w/tw,(float)max_h/th);
        tw=(int)(src->w*fator+0.5f);
        th=(int)(src->h*fator+0.5f);
        if(tw<1) tw=1;
        if(th<1) th=1;
        if(tw>max_w) tw=max_w;
        if(th>max_h) th=max_h;
    }
    SDL_Surface *dst=SDL_CreateRGBSurfaceWithFormat(0,tw,th,32,SDL_PIXELFORMAT_RGBA32);
    if(!dst) { SDL_FreeSurface(src); return NULL; }
    if(SDL_MUSTLOCK(src) && SDL_LockSurface(src)!=0) {
        SDL_FreeSurface(dst); SDL_FreeSurface(src); return NULL;
    }
    if(SDL_MUSTLOCK(dst) && SDL_LockSurface(dst)!=0) {
        if(SDL_MUSTLOCK(src)) SDL_UnlockSurface(src);
        SDL_FreeSurface(dst); SDL_FreeSurface(src); return NULL;
    }

    for(int y=0;y<th;++y) {
        int sy0=y*src->h/th,sy1=(y+1)*src->h/th;
        if(sy1<=sy0) sy1=sy0+1;
        Uint32 *linha=(Uint32*)((Uint8*)dst->pixels+y*dst->pitch);
        for(int x=0;x<tw;++x) {
            int sx0=x*src->w/tw,sx1=(x+1)*src->w/tw;
            if(sx1<=sx0) sx1=sx0+1;
            unsigned long long alpha=0,ra=0,ga=0,ba=0;
            unsigned long long count=(unsigned long long)(sx1-sx0)*(sy1-sy0);
            for(int sy=sy0;sy<sy1;++sy) {
                Uint32 *pixels=(Uint32*)((Uint8*)src->pixels+sy*src->pitch);
                for(int sx=sx0;sx<sx1;++sx) {
                    Uint8 rr,gg,bb,aa;
                    SDL_GetRGBA(pixels[sx],src->format,&rr,&gg,&bb,&aa);
                    alpha+=aa;
                    if(!tingir) {
                        ra+=(unsigned long long)rr*aa;
                        ga+=(unsigned long long)gg*aa;
                        ba+=(unsigned long long)bb*aa;
                    }
                }
            }
            /* Mesmo filtro para todos os icones; nenhum ganha espessura artificial. */
            Uint8 aa=(Uint8)((alpha+count/2)/count);
            /* Remove apenas ruido abaixo do limiar de visibilidade. */
            if(aa<=3) aa=0;
            Uint8 rr=0,gg=0,bb=0;
            if(tingir) {
                rr=tingir->r; gg=tingir->g; bb=tingir->b;
            } else if(alpha) {
                rr=(Uint8)((ra+alpha/2)/alpha);
                gg=(Uint8)((ga+alpha/2)/alpha);
                bb=(Uint8)((ba+alpha/2)/alpha);
            }
            linha[x]=SDL_MapRGBA(dst->format,rr,gg,bb,aa);
        }
    }

    if(SDL_MUSTLOCK(dst)) SDL_UnlockSurface(dst);
    if(SDL_MUSTLOCK(src)) SDL_UnlockSurface(src);
    SDL_Texture *tex=SDL_CreateTextureFromSurface(renderer,dst);
    SDL_FreeSurface(dst);
    SDL_FreeSurface(src);
    if(tex) {
        SDL_SetTextureBlendMode(tex,SDL_BLENDMODE_BLEND);
#if SDL_VERSION_ATLEAST(2,0,12)
        SDL_SetTextureScaleMode(tex,SDL_ScaleModeLinear);
#endif
        if(saida_w) *saida_w=tw;
        if(saida_h) *saida_h=th;
    }
    return tex;
}
/* Os icones da lateral sao reduzidos por media de area direto para o tamanho
   em que aparecem (px fisicos), evitando uma segunda reducao na tela. */
static int lado_textura_lateral=64;
static float escala_fisica_ui(void);
static SDL_Texture *icone_textura_suavizada(const char *caminho,
                                           const SDL_Color *tingir) {
    return icone_textura_preparada(caminho,tingir,lado_textura_lateral,
                                   lado_textura_lateral,NULL,NULL);
}
static SDL_Texture *carregar_icone_tingido(const char *caminho,SDL_Color cor) {
    return icone_textura_suavizada(caminho,&cor);
}
/* Consoles: 2x o limite de exibicao (84x54), para filtro linear final.
   A imagem e reduzida uma vez, sem distorcer a proporcao nem perder alpha. */
static SDL_Texture *carregar_icone_console(const char *caminho,int *w,int *h) {
    return icone_textura_preparada(caminho,NULL,168,108,w,h);
}
/* Nomes simples, sem barras nem traversal, para selecionar pacotes locais. */
static int nome_pacote_valido(const char *nome) {
    if(!nome || !*nome) return 0;
    size_t n=strlen(nome);
    if(n>32 || n>=TAM_PACOTE) return 0;
    if(!strcmp(nome,"light") || !strcmp(nome,"dark") ||
       !strcmp(nome,"colorful")) return 0;
    for(size_t i=0;i<n;++i) {
        unsigned char c=(unsigned char)nome[i];
        if(!((c>='A'&&c<='Z') || (c>='a'&&c<='z') ||
             (c>='0'&&c<='9') || c=='_' || c=='-')) return 0;
    }
    return 1;
}
static int ordenar_pacotes(const void *a,const void *b) {
    return strcmp((const char *)a,(const char *)b);
}
static int pacote_completo(const char *nome) {
    for(int i=0;i<TOTAL_ACOES_LATERAIS;++i) {
        char caminho[256];
        int n=snprintf(caminho,sizeof(caminho),
                "ui/styles/%s/icons/%s_icon_%s.png",
                nome,nomes_arquivos[i],nome);
        if(n<=0 || (size_t)n>=sizeof(caminho)) return 0;
        FILE *f=fopen(caminho,"rb");
        if(!f) return 0;
        fclose(f);
    }
    return 1;
}
static void escanear_pacotes_usuario(void) {
    total_pacotes_usuario=0;
    DIR *dir=opendir("ui/styles");
    if(dir) {
        struct dirent *entrada;
        while((entrada=readdir(dir))!=NULL &&
              total_pacotes_usuario<MAX_PACOTES_USUARIO) {
            if(!nome_pacote_valido(entrada->d_name) ||
               !pacote_completo(entrada->d_name)) continue;
            snprintf(pacotes_usuario[total_pacotes_usuario++],
                     TAM_PACOTE,"%s",entrada->d_name);
        }
        closedir(dir);
    }
    qsort(pacotes_usuario,(size_t)total_pacotes_usuario,
          sizeof(pacotes_usuario[0]),ordenar_pacotes);
    if(pacote_usuario_selecionado[0]) {
        int existe=0;
        for(int i=0;i<total_pacotes_usuario;++i)
            if(!strcmp(pacote_usuario_selecionado,pacotes_usuario[i]))
                existe=1;
        if(!existe) pacote_usuario_selecionado[0]='\0';
    }
}
static void proximo_pacote_usuario(void) {
    int atual=0; /* 0=padrao, 1..N=pacotes personalizados */
    for(int i=0;i<total_pacotes_usuario;++i)
        if(!strcmp(pacote_usuario_selecionado,pacotes_usuario[i]))
            atual=i+1;
    atual=(atual+1)%(total_pacotes_usuario+1);
    if(atual==0) pacote_usuario_selecionado[0]='\0';
    else snprintf(pacote_usuario_selecionado,
                  sizeof(pacote_usuario_selecionado),"%s",
                  pacotes_usuario[atual-1]);
}
/* Pacotes opcionais do cabecalho:  ui/consoles/styles/<pacote>/<id>_icon.png.
   Um pacote pode conter apenas alguns sistemas: o resto usa o icone oficial. */
static int pacote_contem_icone_console(const char *nome) {
    size_t quantidade=0;
    const ConsoleConfig *todos=console_registry_get_all(&quantidade);
    for(size_t i=0;i<quantidade;++i) {
        char caminho[256];
        int n=snprintf(caminho,sizeof(caminho),
            "ui/consoles/styles/%s/%s_icon.png",nome,todos[i].id);
        if(n<=0 || (size_t)n>=sizeof(caminho)) continue;
        FILE *arquivo=fopen(caminho,"rb");
        if(arquivo) { fclose(arquivo); return 1; }
    }
    return 0;
}
static void escanear_pacotes_consoles(void) {
    total_pacotes_consoles=0;
    DIR *dir=opendir("ui/consoles/styles");
    if(dir) {
        struct dirent *entrada;
        while((entrada=readdir(dir))!=NULL &&
              total_pacotes_consoles<MAX_PACOTES_USUARIO) {
            if(!nome_pacote_valido(entrada->d_name) ||
               !pacote_contem_icone_console(entrada->d_name)) continue;
            snprintf(pacotes_consoles[total_pacotes_consoles++],
                     TAM_PACOTE,"%s",entrada->d_name);
        }
        closedir(dir);
    }
    qsort(pacotes_consoles,(size_t)total_pacotes_consoles,
          sizeof(pacotes_consoles[0]),ordenar_pacotes);
    if(pacote_consoles[0]) {
        int achou=0;
        for(int i=0;i<total_pacotes_consoles;++i)
            if(!strcmp(pacote_consoles,pacotes_consoles[i])) achou=1;
        if(!achou) pacote_consoles[0]='\0';
    }
}
static void proximo_pacote_consoles(void) {
    int atual=0;
    for(int i=0;i<total_pacotes_consoles;++i)
        if(!strcmp(pacote_consoles,pacotes_consoles[i])) atual=i+1;
    atual=(atual+1)%(total_pacotes_consoles+1);
    if(atual==0) pacote_consoles[0]='\0';
    else snprintf(pacote_consoles,sizeof(pacote_consoles),
                  "%s",pacotes_consoles[atual-1]);
}
static void recarregar_icones_consoles(void) {
    for(int i=0;i<total_itens;++i) {
        ItemConsole *item=&itens[i];
        SDL_Texture *nova=NULL;
        int w=0,h=0;
        if(pacote_consoles[0]) {
            char caminho[256];
            int n=snprintf(caminho,sizeof(caminho),
                  "ui/consoles/styles/%s/%s_icon.png",
                  pacote_consoles,item->cfg->id);
            if(n>0 && (size_t)n<sizeof(caminho))
                nova=carregar_icone_console(caminho,&w,&h);
        }
        if(!nova && item->cfg->caminho_icone)
            nova=carregar_icone_console(item->cfg->caminho_icone,&w,&h);
        if(item->icone) SDL_DestroyTexture(item->icone);
        item->icone=nova;
        item->icone_w=w;
        item->icone_h=h;
    }
}
/* Pacotes pessoais preservam as cores RGB de seus proprios PNGs.
   Os tres presets canonicos continuam com seu carregamento original. */
static void carregar_icones_preset(void) {
    const Preset preset=preset_ativo();
    const char *pasta=preset==PRESET_LIGHT?"light":
                      preset==PRESET_DARK?"dark":"colorful";
    const int custom=pacote_usuario_selecionado[0]!='\0';
    lado_textura_lateral=(int)lroundf(SIDEBAR_ICON*escala_fisica_ui());
    for(int i=0;i<TOTAL_ACOES_LATERAIS;++i) {
        if(icones_laterais[i]) {
            SDL_DestroyTexture(icones_laterais[i]);
            icones_laterais[i]=NULL;
        }
        char caminho[256];
        if(custom) {
            snprintf(caminho,sizeof(caminho),
                     "ui/styles/%s/icons/%s_icon_%s.png",
                     pacote_usuario_selecionado,nomes_arquivos[i],
                     pacote_usuario_selecionado);
            icones_laterais[i]=icone_textura_suavizada(caminho,NULL);
        }
        if(!icones_laterais[i]) {
            snprintf(caminho,sizeof(caminho),
                     "ui/styles/%s/icons/%s_icon_%s.png",
                     pasta,nomes_arquivos[i],pasta);
            if(preset==PRESET_COLORFUL)
                icones_laterais[i]=icone_textura_suavizada(caminho,NULL);
            else
                icones_laterais[i]=carregar_icone_tingido(caminho,icone_cor(i));
        }
        if(!icones_laterais[i])
            fprintf(stderr,"Fofita: icone de estilo ausente: %s\n",caminho);
    }
}
/* As setas seguem o mesmo contraste dos icones. Em Colorful,
   usamos o par claro/escuro conforme o wallpaper; nao existe pasta
   colorful/arrows e nao recorremos a icones de outro preset. */
static void carregar_setas_preset(void) {
    const Preset p=preset_ativo();
    const char *estilo=p==PRESET_COLORFUL
        ? (auto_preset==PRESET_LIGHT?"light":"dark")
        : (p==PRESET_LIGHT?"light":"dark");
    char caminho[256];
    snprintf(caminho,sizeof(caminho),"ui/styles/%s/arrows/left_arrow.png",estilo);
    SDL_Texture *esq=carregar_textura(caminho,NULL,NULL);
    snprintf(caminho,sizeof(caminho),"ui/styles/%s/arrows/right_arrow.png",estilo);
    SDL_Texture *dir=carregar_textura(caminho,NULL,NULL);
    if(esq) {
        if(seta_esq) SDL_DestroyTexture(seta_esq);
        seta_esq=esq;
    }
    if(dir) {
        if(seta_dir) SDL_DestroyTexture(seta_dir);
        seta_dir=dir;
    }
}
/* Cores de texto coerentes com o preset, sem alterar wallpaper. */
static SDL_Color cor_texto_ui(void) {
    return preset_ativo()!=PRESET_LIGHT ? (SDL_Color){32,45,68,255}
                                       : (SDL_Color){245,248,255,255};
}
static SDL_Color cor_texto_suave_ui(void) {
    return preset_ativo()!=PRESET_LIGHT ? (SDL_Color){62,78,120,255}
                                       : (SDL_Color){176,190,225,255};
}
static SDL_Color cor_sombra_ui(void) {
    return preset_ativo()!=PRESET_LIGHT ? (SDL_Color){255,255,255,170}
                                       : (SDL_Color){0,0,0,120};
}
/* O contraste de cada legenda usa a regiao em que ela aparece,
   independentemente do preset da sidebar, que observa o lado esquerdo. */
static SDL_Color cor_legenda_local(SDL_Rect regiao, int suave, SDL_Color *sombra) {
    if (modo_texto != TEXTO_AUTOMATICO) {
        int claro = modo_texto == TEXTO_LIGHT;
        if (sombra)
            *sombra = claro ? (SDL_Color){9,14,24,205}
                            : (SDL_Color){0,0,0,0};
        return claro
            ? (suave ? (SDL_Color){213,223,240,255}
                     : (SDL_Color){248,249,255,255})
            : (suave ? (SDL_Color){58,72,94,255}
                     : (SDL_Color){25,35,56,255});
    }
    int vw = 0, vh = 0;
    obter_tamanho_ui(&vw, &vh);
    if (!mapa_brilho_valido || vw <= 0 || vh <= 0) {
        /* Em fallback, nao usar contorno branco em tipografia escura. */
        if (sombra) *sombra = preset_ativo()==PRESET_LIGHT
            ? (SDL_Color){9,14,24,170} : (SDL_Color){0,0,0,0};
        return suave ? cor_texto_suave_ui() : cor_texto_ui();
    }

    int soma = 0;
    for (int j = 0; j < 3; ++j) {
        for (int i = 0; i < 11; ++i) {
            int x = regiao.x + regiao.w * (2 * i + 1) / 22;
            int y = regiao.y + regiao.h * (2 * j + 1) / 6;
            if (x < 0) x = 0;
            if (x >= vw) x = vw - 1;
            if (y < 0) y = 0;
            if (y >= vh) y = vh - 1;
            soma += mapa_brilho[(y * MAPA_BRILHO_H / vh) * MAPA_BRILHO_W
                              + (x * MAPA_BRILHO_W / vw)];
        }
    }
    const int fundo_escuro = soma < 33 * 150;
    if (sombra)
        *sombra = fundo_escuro ? (SDL_Color){9,14,24,205}
                              : (SDL_Color){0,0,0,0};
    if (fundo_escuro)
        return suave ? (SDL_Color){213,223,240,255}
                     : (SDL_Color){248,249,255,255};
    return suave ? (SDL_Color){58,72,94,255}
                 : (SDL_Color){25,35,56,255};
}
static int extensao_imagem(const char *nome) {
    const char *p=strrchr(nome,'.');
    return p && (!SDL_strcasecmp(p,".jpg") || !SDL_strcasecmp(p,".jpeg") ||
                 !SDL_strcasecmp(p,".png") || !SDL_strcasecmp(p,".gif"));
}
static void listar_wallpapers(void) {
    total_wallpapers=0;
    DIR *d=opendir("ui/wallpapers");
    if(d) {
        struct dirent *e;
        while((e=readdir(d))!=NULL && total_wallpapers<MAX_WALLPAPERS) {
            if(!extensao_imagem(e->d_name)) continue;
            snprintf(wallpapers[total_wallpapers++],512,"ui/wallpapers/%s",e->d_name);
        }
        closedir(d);
    }
    wallpaper_indice=0;
    for(int i=0;i<total_wallpapers;++i)
        if(strcmp(wallpaper_path,wallpapers[i])==0) wallpaper_indice=i;
}
static void avaliar_contraste_wallpaper(void) {
    mapa_brilho_valido = 0;
    SDL_Surface *s=imagem_carregar(wallpaper_path);
    if(!s) { auto_preset=PRESET_DARK; return; }
    SDL_Surface *rgba=SDL_ConvertSurfaceFormat(s,SDL_PIXELFORMAT_RGBA32,0);
    SDL_FreeSurface(s);
    if(!rgba) { auto_preset=PRESET_DARK; return; }
    int w=rgba->w,h=rgba->h; double soma=0; int n=0;
    if(SDL_LockSurface(rgba)==0) {
        /* A amostra prioriza os 20% esquerdos, atras da pilula. */
        int lim=w/5; if(lim<1) lim=1;
        for(int y=h/8;y<h*7/8;y+=8) for(int x=0;x<lim;x+=8) {
            Uint8 *pix=(Uint8*)rgba->pixels+y*rgba->pitch+x*4;
            Uint8 r,g,b,a;
            Uint32 px; memcpy(&px,pix,4);
            SDL_GetRGBA(px,rgba->format,&r,&g,&b,&a);
            soma+=0.2126*r+0.7152*g+0.0722*b;
            ++n;
        }
        /* Replica o recorte central de desenhar_fundo() em 1280x720;
           esta amostragem so acontece quando o wallpaper e trocado. */
        int vw = 0, vh = 0;
        obter_tamanho_ui(&vw, &vh);
        if (vw > 0 && vh > 0 && w > 0 && h > 0) {
            float escala = fmaxf((float)vw / w, (float)vh / h);
            int origem_w = (int)(vw / escala + 0.5f);
            int origem_h = (int)(vh / escala + 0.5f);
            if (origem_w > w) origem_w = w;
            if (origem_h > h) origem_h = h;
            int origem_x = (w - origem_w) / 2;
            int origem_y = (h - origem_h) / 2;
            for (int my = 0; my < MAPA_BRILHO_H; ++my) {
                int sy = origem_y + origem_h * (2 * my + 1) / (2 * MAPA_BRILHO_H);
                if (sy >= h) sy = h - 1;
                for (int mx = 0; mx < MAPA_BRILHO_W; ++mx) {
                    int sx = origem_x + origem_w * (2 * mx + 1) / (2 * MAPA_BRILHO_W);
                    if (sx >= w) sx = w - 1;
                    Uint32 pixel;
                    memcpy(&pixel, (Uint8 *)rgba->pixels + sy * rgba->pitch + sx * 4, 4);
                    Uint8 r,g,b,a;
                    SDL_GetRGBA(pixel, rgba->format, &r, &g, &b, &a);
                    int brilho = (2126 * r + 7152 * g + 722 * b) / 10000;
                    /* Areas transparentes sao exibidas sobre o fundo escuro. */
                    mapa_brilho[my * MAPA_BRILHO_W + mx] = (Uint8)(brilho * a / 255);
                }
            }
            mapa_brilho_valido = 1;
        }
        SDL_UnlockSurface(rgba);
    }
    SDL_FreeSurface(rgba);
    if(!n) {auto_preset=PRESET_DARK;return;}
    double lum=soma/n;
    /* Histerese evita oscilacao em fundos proximo do limiar. */
    /* Papel escuro -> icones claros (Light). Papel claro -> icones escuros (Dark). */
    if(lum>155) auto_preset=PRESET_DARK;
    else if(lum<122) auto_preset=PRESET_LIGHT;
}
/* Brilho medio atras dos cartuchos (faixa central), para o material que
   acende em wallpapers escuros. */
static float luminancia_atras_dos_cartuchos(void) {
    if(!ui_wallpaper_textura()) {
        SDL_Color f=ui_tema_atual()->cor_fundo;
        return 0.2126f*f.r+0.7152f*f.g+0.0722f*f.b;
    }
    if(!mapa_brilho_valido) return 0.0f;
    long soma=0; int n=0;
    for(int y=MAPA_BRILHO_H*18/100;y<MAPA_BRILHO_H*72/100;++y)
        for(int x=MAPA_BRILHO_W*18/100;x<MAPA_BRILHO_W*88/100;++x) {
            soma+=mapa_brilho[y*MAPA_BRILHO_W+x];
            ++n;
        }
    return n?(float)soma/n:0.0f;
}
/* So troca a textura em uso quando o caminho realmente mudou.
   Isso evita reiniciar um GIF ao navegar entre consoles que herdam o fundo. */
static int carregar_wallpaper_exibido(const char *caminho) {
    if(!caminho || !*caminho) return 0;
    if(!strcmp(caminho,wallpaper_path) && ui_wallpaper_textura())
        return 1;
    if(!ui_wallpaper_carregar(renderer,caminho,wallpapers_animados)) return 0;
    snprintf(wallpaper_path,sizeof(wallpaper_path),"%s",caminho);
    /* O contraste usa o primeiro quadro da animacao; nao fica piscando. */
    avaliar_contraste_wallpaper();
    carregar_icones_preset();
    carregar_setas_preset();
    return 1;
}
static void sincronizar_wallpaper_console(void) {
    const char *caminho=wallpaper_do_console(console_selecionado());
    if(carregar_wallpaper_exibido(caminho)) return;
    /* Se o usuario remover o PNG/GIF de um console, ele herda o universal. */
    if(carregar_wallpaper_exibido(wallpaper_universal)) return;
    carregar_wallpaper_exibido("ui/wallpapers/bk-01.jpg");
}
static void atualizar_wallpaper(const char *caminho,int persistir) {
    if(!caminho || !*caminho || strlen(caminho)>=sizeof(wallpaper_path)) {
        ui_menu_aviso("Caminho do wallpaper invalido");
        return;
    }
    /* Validacao antes de salvar; nao precisa manter a superficie na RAM. */
    SDL_Surface *teste=imagem_carregar(caminho);
    if(!teste) { ui_menu_aviso("Nao foi possivel abrir o wallpaper"); return; }
    SDL_FreeSurface(teste);
    const ConsoleConfig *c=console_selecionado();
    if(wallpaper_escopo_console && c)
        definir_wallpaper_console(c->id,caminho);
    else
        snprintf(wallpaper_universal,sizeof(wallpaper_universal),"%s",caminho);
    sincronizar_wallpaper_console();
    if(persistir) salvar_config();
}
int ui_menu_init(void) {
    if (!ui_texto_init(renderer)) {
        fprintf(stderr, "Erro: nao foi possivel preparar a fonte do menu.\n");
        return 0;
    }

    carregar_config();
    escanear_pacotes_usuario();
    escanear_pacotes_consoles();
    listar_wallpapers();

    size_t quantidade = 0;
    const ConsoleConfig *todos = console_registry_get_all(&quantidade);

    for (size_t i = 0; i < quantidade && total_itens < MAX_ITENS; ++i) {
        if (!console_registry_esta_ativo(&todos[i])) continue;

        ItemConsole *item = &itens[total_itens++];
        memset(item, 0, sizeof(*item));
        item->cfg = &todos[i];

    }
    recarregar_icones_consoles();

    memset(sistema_excluido,0,sizeof(sistema_excluido));
    reconstruir_visiveis(NULL);
    aplicar_selecao();
    foco = FOCO_CARROSSEL;
    foco_antes_da_lateral=FOCO_CARROSSEL;
    tela_biblioteca=BIBLIOTECA_FECHADA;
    item_lateral = LATERAL_CONFIGURACOES;
    return 1;
}

void ui_menu_fechar(void) {
    previa_cena_fechar();
    cores_ui_liberar();
    for (int i = 0; i < total_itens; ++i)
        if (itens[i].icone) SDL_DestroyTexture(itens[i].icone);

    ui_wallpaper_fechar();
    if (seta_esq) SDL_DestroyTexture(seta_esq);
    if (seta_dir) SDL_DestroyTexture(seta_dir);
    for (int i = 0; i < TOTAL_ACOES_LATERAIS; ++i)
        if (icones_laterais[i]) SDL_DestroyTexture(icones_laterais[i]);

    if(preview_textura) SDL_DestroyTexture(preview_textura);
    preview_textura=NULL;
    seta_esq = seta_dir = NULL;
    total_itens = total_visiveis = sel = 0;
    limpar_cache_arredondado();
    ui_texto_fechar();
}

/* ---------- entrada ---------- */

const ConsoleConfig *ui_menu_console_atual(void) {
    return console_selecionado();
}

void ui_menu_focar_carrossel(void) {
    foco = FOCO_CARROSSEL;
}

void ui_menu_aviso(const char *mensagem) {
    snprintf(aviso, sizeof(aviso), "%s", mensagem ? mensagem : "");
    aviso_ate = SDL_GetTicks() + DURACAO_AVISO_MS;
}

/* Mostra se a imagem de cards realmente foi encontrada. Isso distingue
   "recarregou" de "carregou uma nova capa" sem confundir com as etiquetas. */
static void avisar_status_cards(void) {
    char mensagem[128];
    size_t quantidade=carousel_contar_cards_exclusivos();
    const ConsoleConfig *c=console_selecionado();
    if(!quantidade && c) {
        snprintf(mensagem,sizeof(mensagem),
                 "0 cards exclusivos: confira labels/%s/cards/",
                 c->id);
    } else {
        snprintf(mensagem,sizeof(mensagem),
                 "%zu capa(s) digital(is) exclusiva(s) encontrada(s)",
                 quantidade);
    }
    ui_menu_aviso(mensagem);
}

static int tecla_confirmar(SDL_Keycode t) {
    return t == SDLK_RETURN || t == SDLK_KP_ENTER || t == SDLK_x;
}

int ui_menu_capturar_remapeamento(const SDL_Event *event) {
    if(!tela_controles || !capturando_controle || !event) return 0;
    if(event->type==SDL_KEYDOWN) {
        if(event->key.repeat) return 1;
        if(event->key.keysym.sym==SDLK_ESCAPE) {
            capturando_controle=0; /* cancelar */
            return 1;
        }
        if(dispositivo_controles==0) {
            if(input_bindings_set_keyboard((InputBindAction)opcao_controles,
                                           event->key.keysym.scancode)) {
                capturando_controle=0;
                if(!input_bindings_save())
                    ui_menu_aviso("Alterado, mas nao foi possivel salvar a configuracao");
            } else {
                ui_menu_aviso("Tecla invalida ou reservada: Esc e Espaco");
            }
        }
        return 1;
    }
    if(event->type==SDL_CONTROLLERBUTTONDOWN) {
        if(dispositivo_controles==1) {
            if(input_bindings_set_gamepad((InputBindAction)opcao_controles,
                                          (SDL_GameControllerButton)event->cbutton.button)) {
                capturando_controle=0;
                if(!input_bindings_save())
                    ui_menu_aviso("Alterado, mas nao foi possivel salvar a configuracao");
            } else ui_menu_aviso("Botao reservado ou indisponivel");
        }
        return 1;
    }
    /* Ao configurar, nao permitir que o stick mova a selecao por acidente. */
    if(event->type==SDL_CONTROLLERAXISMOTION) return 1;
    return 0;
}

static void abrir_filtros(void) {
    total_sistemas_biblioteca=0;
    for(int i=0;i<total_itens;++i) {
        if(!sistema_disponivel(i)) continue;
        sistemas_biblioteca[total_sistemas_biblioteca++]=i;
        quantidade_roms[i]=carousel_console_total_jogos(itens[i].cfg);
    }
    tela_biblioteca=BIBLIOTECA_FILTROS;
    opcao_biblioteca=0;
}

static bool algum_sistema_excluido(void) {
    for(int i=0;i<total_sistemas_biblioteca;++i)
        if(sistema_excluido[sistemas_biblioteca[i]]) return true;
    return false;
}

static int biblioteca_quantidade(void) {
    return total_sistemas_biblioteca+4; /* capa, favoritos, seleção de sistemas e voltar */
}

static void biblioteca_tecla(SDL_Keycode tecla) {
    const int total=biblioteca_quantidade();
    if(tecla==SDLK_ESCAPE || tecla==SDLK_LEFT) {
        tela_biblioteca=BIBLIOTECA_FECHADA;
    } else if(tecla==SDLK_UP || tecla==SDLK_DOWN) {
        opcao_biblioteca=(opcao_biblioteca+total+(tecla==SDLK_UP?-1:1))%total;
        ui_som_tocar(UI_SOM_NAVEGACAO);
    } else if(tecla_confirmar(tecla)) {
        if(opcao_biblioteca==total-1) {
            tela_biblioteca=BIBLIOTECA_FECHADA;
            return;
        }
        const int acao=opcao_biblioteca-total_sistemas_biblioteca;
        if(acao<0 || acao==2) {
            const ConsoleConfig *atual=console_selecionado();
            if(acao<0) {
                const int i=sistemas_biblioteca[opcao_biblioteca];
                sistema_excluido[i]=!sistema_excluido[i];
            } else {
                const bool excluir=!algum_sistema_excluido();
                for(int i=0;i<total_sistemas_biblioteca;++i)
                    sistema_excluido[sistemas_biblioteca[i]]=excluir;
            }
            reconstruir_visiveis(atual);
            if(atual!=console_selecionado()) aplicar_selecao();
        } else {
            FiltrosJogos filtros=carousel_filtros();
            if(acao==0) filtros.com_capa=!filtros.com_capa;
            else filtros.favoritos=!filtros.favoritos;
            carousel_definir_filtros(filtros);
        }
        ui_som_tocar(UI_SOM_TROCA);
    }
}

void ui_menu_fechar_favoritos(void) {
    if(tela_biblioteca!=BIBLIOTECA_FAVORITOS) return;
    tela_biblioteca=BIBLIOTECA_FECHADA;
    carousel_exibir_grade_favoritos(false);
}

static MenuAcao favoritos_tecla(SDL_Keycode tecla) {
    if(tecla==SDLK_ESCAPE || tecla==SDLK_BACKSPACE || tecla==SDLK_TAB)
        ui_menu_fechar_favoritos();
    else if(tecla==SDLK_LEFT) mover_carousel_esquerda();
    else if(tecla==SDLK_RIGHT) mover_carousel_direita();
    else if(tecla==SDLK_UP) carousel_mover_grade_vertical(-1);
    else if(tecla==SDLK_DOWN) carousel_mover_grade_vertical(1);
    else if(tecla_confirmar(tecla) && carousel_total_visiveis()) return MENU_ACAO_INICIAR_JOGO;
    return MENU_ACAO_NENHUMA;
}

MenuAcao ui_menu_tecla(SDL_Keycode tecla, Uint16 modificadores) {
    if(tela_biblioteca==BIBLIOTECA_FAVORITOS) return favoritos_tecla(tecla);
    if(tela_biblioteca==BIBLIOTECA_FILTROS) {
        biblioteca_tecla(tecla);
        return MENU_ACAO_NENHUMA;
    }
    if(tela_controles) {
        if(capturando_controle) return MENU_ACAO_NENHUMA;
        if(tecla==SDLK_ESCAPE) tela_controles=0;
        else if(tecla==SDLK_UP)
            opcao_controles=(opcao_controles+TOTAL_OPCOES_CONTROLES-1)%TOTAL_OPCOES_CONTROLES;
        else if(tecla==SDLK_DOWN)
            opcao_controles=(opcao_controles+1)%TOTAL_OPCOES_CONTROLES;
        else if((tecla==SDLK_LEFT || tecla==SDLK_RIGHT) &&
                opcao_controles==INPUT_BIND_COUNT)
            dispositivo_controles=!dispositivo_controles;
        else if(tecla_confirmar(tecla)) {
            if(opcao_controles<INPUT_BIND_COUNT)
                capturando_controle=1;
            else if(opcao_controles==INPUT_BIND_COUNT)
                dispositivo_controles=!dispositivo_controles;
            else if(opcao_controles==INPUT_BIND_COUNT+1) {
                input_bindings_reset();
                if(!input_bindings_save())
                    ui_menu_aviso("Padrao aplicado, mas nao foi possivel salvar");
            } else tela_controles=0;
        }
        return MENU_ACAO_NENHUMA;
    }
    if (cores_ui_ativa()) {
        cores_ui_tecla(tecla);
        return MENU_ACAO_NENHUMA;
    }
    /* Edicao por ROM: bloquear troca de jogo/console ate salvar ou cancelar. */
    if (ui_cards_editando()) {
        if (tecla==SDLK_ESCAPE) {
            ui_cards_edicao_cancelar();
        } else if (tecla_confirmar(tecla)) {
            if (ui_cards_edicao_salvar()) {
                ui_som_tocar(UI_SOM_TROCA);
                ui_menu_aviso("Enquadramento salvo para este jogo");
            } else ui_menu_aviso("Nao foi possivel salvar fofita_cards.cfg");
        } else if (tecla==SDLK_LEFT) ui_cards_edicao_mover(-8,0);
        else if (tecla==SDLK_RIGHT) ui_cards_edicao_mover(8,0);
        else if (tecla==SDLK_UP) ui_cards_edicao_mover(0,-8);
        else if (tecla==SDLK_DOWN) ui_cards_edicao_mover(0,8);
        else if (tecla==SDLK_PLUS || tecla==SDLK_EQUALS ||
                 tecla==SDLK_KP_PLUS) ui_cards_edicao_zoom(5);
        else if (tecla==SDLK_MINUS || tecla==SDLK_KP_MINUS)
            ui_cards_edicao_zoom(-5);
        else if (tecla==SDLK_f) {
            ui_cards_edicao_alternar_modo();
            ui_som_tocar(UI_SOM_TROCA);
        } else if (tecla==SDLK_r) ui_cards_edicao_restaurar();
        return MENU_ACAO_NENHUMA;
    }
    if (tela_previa_wallpaper) {
        if(tecla==SDLK_ESCAPE) { tela_previa_wallpaper=0; preview_custom_path[0]='\0'; }
        else if((tecla==SDLK_LEFT || tecla==SDLK_RIGHT) && !preview_custom_path[0]) {
            ui_som_tocar(UI_SOM_TROCA);
            if(total_wallpapers) {
                preview_indice=(preview_indice+(tecla==SDLK_RIGHT?1:-1)+total_wallpapers)%total_wallpapers;
                if(preview_textura) SDL_DestroyTexture(preview_textura);
                preview_textura=imagem_textura(renderer,wallpapers[preview_indice]);
            }
        } else if(tecla_confirmar(tecla)) {
            if(preview_custom_path[0]) atualizar_wallpaper(preview_custom_path,1);
            else if(total_wallpapers) {
                atualizar_wallpaper(wallpapers[preview_indice],1);
                wallpaper_indice=preview_indice;
            }
            tela_previa_wallpaper=0; preview_custom_path[0]='\0';
        }
        return MENU_ACAO_NENHUMA;
    }
    if (tela_estilo_lateral) {
        if(tecla==SDLK_ESCAPE || tecla==SDLK_LEFT)
            tela_estilo_lateral=0;
        else if(tecla==SDLK_UP) {
            opcao_estilo_lateral=(opcao_estilo_lateral+TOTAL_OPCOES_LATERAL-1)%TOTAL_OPCOES_LATERAL;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla==SDLK_DOWN) {
            opcao_estilo_lateral=(opcao_estilo_lateral+1)%TOTAL_OPCOES_LATERAL;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla_confirmar(tecla) || tecla==SDLK_RIGHT) {
            if(opcao_estilo_lateral!=TOTAL_OPCOES_LATERAL-1)
                ui_som_tocar(UI_SOM_TROCA);
            switch(opcao_estilo_lateral) {
            case 0: /* Modo automatico ou preset manual dos icones oficiais. */
                contraste_automatico=!contraste_automatico;
                carregar_icones_preset();
                carregar_setas_preset();
                break;
            case 1:
                if(contraste_automatico) {
                    manual_preset=auto_preset;
                    contraste_automatico=0;
                } else manual_preset=(Preset)((manual_preset+1)%3);
                carregar_icones_preset();
                carregar_setas_preset();
                break;
            case 2: /* Pacote local substitui apenas os icones da sidebar. */
                if(total_pacotes_usuario>0) {
                    proximo_pacote_usuario();
                    carregar_icones_preset();
                } else ui_menu_aviso("Adicione um pacote em ui/styles/");
                break;
            case 3:
                sidebar_pilula=!sidebar_pilula;
                break;
            case 4:
                escanear_pacotes_usuario();
                carregar_icones_preset();
                ui_menu_aviso("Pacotes da barra atualizados");
                break;
            case 5: tela_estilo_lateral=0; break;
            }
            salvar_config();
        }
        return MENU_ACAO_NENHUMA;
    }
    if (tela_estilo_consoles) {
        if(tecla==SDLK_ESCAPE || tecla==SDLK_LEFT) {
            tela_estilo_consoles=0;
        } else if(tecla==SDLK_UP) {
            opcao_estilo_consoles=(opcao_estilo_consoles+TOTAL_OPCOES_CONSOLES-1)%TOTAL_OPCOES_CONSOLES;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla==SDLK_DOWN) {
            opcao_estilo_consoles=(opcao_estilo_consoles+1)%TOTAL_OPCOES_CONSOLES;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla_confirmar(tecla) || tecla==SDLK_RIGHT) {
            if(opcao_estilo_consoles!=TOTAL_OPCOES_CONSOLES-1)
                ui_som_tocar(UI_SOM_TROCA);
            switch(opcao_estilo_consoles) {
            case 0:
                if(total_pacotes_consoles>0) {
                    proximo_pacote_consoles();
                    recarregar_icones_consoles();
                } else ui_menu_aviso("Adicione icones em ui/consoles/styles/");
                break;
            case 1:
                consoles_cabecalho_visivel=!consoles_cabecalho_visivel;
                if(!consoles_cabecalho_visivel && foco==FOCO_CABECALHO)
                    foco=FOCO_CARROSSEL;
                break;
            case 2: consoles_pilula=!consoles_pilula; break;
            case 3:
                escanear_pacotes_consoles();
                recarregar_icones_consoles();
                ui_menu_aviso("Pacotes de consoles atualizados");
                break;
            case 4: tela_estilo_consoles=0; break;
            }
            salvar_config();
        }
        return MENU_ACAO_NENHUMA;
    }
    if (tela_visualizacao) {
        if(tecla==SDLK_ESCAPE || tecla==SDLK_LEFT)
            tela_visualizacao=0;
        else if(tecla==SDLK_UP) {
            opcao_visualizacao=(opcao_visualizacao+TOTAL_OPCOES_VISUALIZACAO-1)%TOTAL_OPCOES_VISUALIZACAO;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla==SDLK_DOWN) {
            opcao_visualizacao=(opcao_visualizacao+1)%TOTAL_OPCOES_VISUALIZACAO;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla_confirmar(tecla) || tecla==SDLK_RIGHT) {
            if(opcao_visualizacao!=TOTAL_OPCOES_VISUALIZACAO-1)
                ui_som_tocar(UI_SOM_TROCA);
            if(opcao_visualizacao<4 && !console_selecionado()) {
                ui_menu_aviso("Selecione um console");
                return MENU_ACAO_NENHUMA;
            }
            switch(opcao_visualizacao) {
            case 0:
                ui_game_view_set(ui_game_view_get()==GAME_VIEW_CARTRIDGE
                                  ? GAME_VIEW_CARD : GAME_VIEW_CARTRIDGE);
                if(ui_game_view_get()==GAME_VIEW_CARD)
                    carousel_recarregar_cards();
                break;
            case 1: case 2: case 3: {
                /* Selecionar o layout digital ja abre Cards, sem tocar nos
                   desenhos ou animacoes de cartuchos fisicos. */
                CardLayout proximo=opcao_visualizacao==1?CARD_LAYOUT_3:
                                  opcao_visualizacao==2?CARD_LAYOUT_5:CARD_LAYOUT_GRID;
                ui_card_layout_set(proximo);
                if(ui_game_view_get()!=GAME_VIEW_CARD) {
                    ui_game_view_set(GAME_VIEW_CARD);
                    carousel_recarregar_cards();
                }
                break;
            }
            case 4:
                carousel_recarregar_cards();
                avisar_status_cards();
                break;
            case 5: tela_visualizacao=0; break;
            }
            if(opcao_visualizacao<4) gravar_visual_console();
            salvar_config();
        }
        return MENU_ACAO_NENHUMA;
    }
    if (tela_wallpapers) {
        if(tecla==SDLK_ESCAPE || tecla==SDLK_LEFT) {
            tela_wallpapers=0;
        } else if(tecla==SDLK_UP) {
            opcao_wallpapers=(opcao_wallpapers+TOTAL_OPCOES_WALLPAPERS-1)
                              %TOTAL_OPCOES_WALLPAPERS;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla==SDLK_DOWN) {
            opcao_wallpapers=(opcao_wallpapers+1)%TOTAL_OPCOES_WALLPAPERS;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla_confirmar(tecla) || tecla==SDLK_RIGHT) {
            if(opcao_wallpapers!=TOTAL_OPCOES_WALLPAPERS-1)
                ui_som_tocar(UI_SOM_TROCA);
            switch(opcao_wallpapers) {
            case 0:
                if(console_selecionado())
                    wallpaper_escopo_console=!wallpaper_escopo_console;
                else ui_menu_aviso("Nenhum console ativo");
                salvar_config();
                break;
            case 1: {
                listar_wallpapers();
                const ConsoleConfig *c=console_selecionado();
                const char *desejado=wallpaper_escopo_console && c
                    ? wallpaper_do_console(c) : wallpaper_universal;
                preview_indice=0;
                for(int i=0;i<total_wallpapers;++i)
                    if(!strcmp(desejado,wallpapers[i])) {
                        preview_indice=i;
                        break;
                    }
                preview_custom_path[0]='\0';
                if(preview_textura) SDL_DestroyTexture(preview_textura);
                preview_textura=total_wallpapers
                    ? imagem_textura(renderer,wallpapers[preview_indice]) : NULL;
                if(total_wallpapers) tela_previa_wallpaper=1;
                else ui_menu_aviso("Adicione PNG, JPG ou GIF em ui/wallpapers/");
                break;
            }
            case 2:
                if(wallpaper_escopo_console && console_selecionado()) {
                    definir_wallpaper_console(console_selecionado()->id,NULL);
                    sincronizar_wallpaper_console();
                    ui_menu_aviso("Console usa novamente o wallpaper universal");
                } else {
                    atualizar_wallpaper("ui/wallpapers/bk-01.jpg",0);
                    ui_menu_aviso("Wallpaper universal restaurado");
                }
                salvar_config();
                break;
            case 3:
                wallpapers_animados=!wallpapers_animados;
                if(wallpaper_path[0])
                    ui_wallpaper_carregar(renderer,wallpaper_path,wallpapers_animados);
                salvar_config();
                break;
            case 4:
                tela_wallpapers=0;
                break;
            }
        }
        return MENU_ACAO_NENHUMA;
    }
    if (tela_aparencia) {
        if(tecla==SDLK_ESCAPE || tecla==SDLK_LEFT) tela_aparencia=0;
        else if(tecla==SDLK_UP) {
            opcao_aparencia=(opcao_aparencia+TOTAL_OPCOES_APARENCIA-1)%TOTAL_OPCOES_APARENCIA;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla==SDLK_DOWN) {
            opcao_aparencia=(opcao_aparencia+1)%TOTAL_OPCOES_APARENCIA;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla_confirmar(tecla) || tecla==SDLK_RIGHT) {
            if(opcao_aparencia!=TOTAL_OPCOES_APARENCIA-1) ui_som_tocar(UI_SOM_TROCA);
            switch(opcao_aparencia) {
            case 0:
                escanear_pacotes_usuario();
                tela_estilo_lateral=1;
                opcao_estilo_lateral=0;
                break;
            case 1:
                escanear_pacotes_consoles();
                tela_estilo_consoles=1;
                opcao_estilo_consoles=0;
                break;
            case 2:
                tela_visualizacao=1;
                opcao_visualizacao=0;
                break;
            case 3:
                modo_texto=(ModoTexto)((modo_texto+1)%3);
                break;
            case 4:
                tela_wallpapers=1;
                opcao_wallpapers=0;
                break;
            case 5:
                if(!cores_ui_abrir()) ui_menu_aviso("Nenhum cartucho selecionado");
                break;
            case 6: tela_aparencia=0; break;
            }
            salvar_config();
        }
        return MENU_ACAO_NENHUMA;
    }
    if(tela_configuracoes==3) {
        if(tecla==SDLK_TAB && !efeito_dropdown) { efeito_previa_foco=!efeito_previa_foco; return MENU_ACAO_NENHUMA; }
        if(efeito_previa_foco) {
            if(tecla==SDLK_ESCAPE) efeito_previa_foco=0;
            else if(tecla==SDLK_t) previa_cena_teste_alternar();
            return MENU_ACAO_NENHUMA;
        }
        if(tecla==SDLK_ESCAPE) {
            if(efeito_dropdown) efeito_dropdown=0;
            else efeito_voltar();
            return MENU_ACAO_NENHUMA;
        }
        if(efeito_dropdown) {
            if(tecla==SDLK_UP || tecla==SDLK_LEFT) efeito_escolha=(efeito_escolha+2)%3;
            else if(tecla==SDLK_DOWN || tecla==SDLK_RIGHT) efeito_escolha=(efeito_escolha+1)%3;
            else if(tecla_confirmar(tecla)) efeito_selecionar_familia(efeito_escolha);
            return MENU_ACAO_NENHUMA;
        }
        if(tecla==SDLK_UP || tecla==SDLK_DOWN) {
            int novo=efeito_foco+(tecla==SDLK_UP?-1:1);
            if(novo>=0 && novo<efeito_total()) efeito_foco=novo;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if(tecla==SDLK_LEFT || tecla==SDLK_RIGHT || tecla_confirmar(tecla)) {
            int delta=tecla==SDLK_LEFT?-1:1, confirmar=tecla_confirmar(tecla);
            int lcd=efeito_lcd(), gbc=efeito_gbc_ativo(), ns=efeito_nsliders();
            if(efeito_foco==0) {
                if(confirmar) { efeito_escolha=efeito_familia(); efeito_dropdown=1; }
            } else if(lcd && efeito_foco==1 && !confirmar) {
                efeito_modo=SHADER_DMG_ORIGINAL+(efeito_modo-SHADER_DMG_ORIGINAL+delta+DMG_VARIANTES)%DMG_VARIANTES;
                efeito_ultimo_dmg=efeito_modo;
            } else if(gbc && efeito_foco==1 && !confirmar) {
                efeito_gbc_variante=(efeito_gbc_variante+delta+GBC_VARIANTES)%GBC_VARIANTES;
            } else if(ns && efeito_foco>=2 && efeito_foco<2+ns && !confirmar) {
                int *campo=efeito_campo(efeito_foco);
                if(campo) *campo=efeito_passo(*campo,delta);
            } else if(ns && efeito_foco==efeito_idx_restaurar() && confirmar) {
                if(gbc) efeito_gbc[efeito_gbc_variante]=video_gbc_padrao(efeito_gbc_variante);
                else efeito_dmg[efeito_modo-SHADER_DMG_ORIGINAL]=(DmgAjustes){20,62,34};
            } else if(efeito_foco==efeito_idx_aplicar() && confirmar) {
                video_shader=efeito_modo;
                memcpy(dmg_ajustes,efeito_dmg,sizeof(dmg_ajustes));
                memcpy(gbc_ajustes,efeito_gbc,sizeof(gbc_ajustes)); gbc_variante=efeito_gbc_variante;
                sincronizar_dmg(); sincronizar_gbc(); shader_limpar_falha(); salvar_config();
                efeito_voltar();
            } else if(efeito_foco==efeito_idx_aplicar()+1 && confirmar) efeito_voltar();
        }
        return MENU_ACAO_NENHUMA;
    }
    if (tela_configuracoes) {
        if(tecla==SDLK_LEFT || tecla==SDLK_ESCAPE) { if(tela_configuracoes==2 || tela_configuracoes==4) { opcao_configuracoes=tela_configuracoes==4?2:1; tela_configuracoes=1; total_opcoes_config=4; } else tela_configuracoes=0; return MENU_ACAO_NENHUMA; }
        if(tecla==SDLK_UP) { opcao_configuracoes=(opcao_configuracoes+total_opcoes_config-1)%total_opcoes_config; ui_som_tocar(UI_SOM_NAVEGACAO); }
        else if(tecla==SDLK_DOWN) { opcao_configuracoes=(opcao_configuracoes+1)%total_opcoes_config; ui_som_tocar(UI_SOM_NAVEGACAO); }
        else if(tecla==SDLK_ESCAPE) tela_configuracoes=0;
        else if(tecla_confirmar(tecla)) {
            if(tela_configuracoes==2) {
                switch(opcao_configuracoes) {
                case 0: video_proporcao=video_proporcao==VIDEO_PROP_CONVENCIONAL?VIDEO_PROP_ORIGINAL:VIDEO_PROP_CONVENCIONAL; break;
                case 1:
                    efeito_abrir();
                    return MENU_ACAO_NENHUMA;
                case 2: video_proporcao=video_escala=video_shader=0; video_filtro=VIDEO_FILTRO_SHARP; video_dmg_padroes(dmg_ajustes); sincronizar_dmg(); video_gbc_padroes(gbc_ajustes); gbc_variante=0; sincronizar_gbc(); shader_limpar_falha(); break;
                case 3: tela_configuracoes=1; opcao_configuracoes=1; total_opcoes_config=4; break;
                }
                salvar_config();
                ui_som_tocar(UI_SOM_TROCA);
            } else if(tela_configuracoes==4) {
                if(opcao_configuracoes==0) ui_menu_abrir_controles(console_selecionado());
                else { tela_configuracoes=1; opcao_configuracoes=2; total_opcoes_config=4; }
            } else switch(opcao_configuracoes) {
            case 0: {
                const ConsoleConfig *atual=console_selecionado();
                ocultar_sem_roms=!ocultar_sem_roms;
                reconstruir_visiveis(atual);
                if(atual!=console_selecionado()) aplicar_selecao();
                salvar_config();
                break;
            }
            case 1: tela_configuracoes=2; opcao_configuracoes=0; total_opcoes_config=4; break;
            case 2: tela_configuracoes=4; opcao_configuracoes=0; total_opcoes_config=2; break;
            case 3: tela_configuracoes=0; break;
            }
        }
        return MENU_ACAO_NENHUMA;
    }

    /* Atualiza imagens adicionadas apos a inicializacao, sem mudar a ROM. */
    if(tecla==SDLK_F5 && !tela_configuracoes &&
       ui_game_view_get()==GAME_VIEW_CARD) {
        carousel_recarregar_cards();
        avisar_status_cards();
        ui_som_tocar(UI_SOM_TROCA);
        return MENU_ACAO_NENHUMA;
    }

    /* E abre o editor somente no modo digital, nunca nos cartuchos. */
    if (tecla==SDLK_e && foco==FOCO_CARROSSEL &&
        ui_game_view_get()==GAME_VIEW_CARD && carousel_total_visiveis()>0) {
        if (ui_cards_iniciar_edicao(obter_caminho_jogo_atual()))
            ui_som_tocar(UI_SOM_TROCA);
        return MENU_ACAO_NENHUMA;
    }

    /* L1/R1 (mapeados para - e = pelo frontend) trocam de console. */
    if ((tecla==SDLK_MINUS || tecla==SDLK_EQUALS) && total_visiveis>1) {
        trocar_console(tecla==SDLK_MINUS?-1:+1);
        ui_som_tocar(UI_SOM_NAVEGACAO);
        return MENU_ACAO_NENHUMA;
    }

    /* Acesso rapido ao menu lateral mesmo quando esta recolhido.
       PageUp/PageDown movem o foco pela lista sem abrir a pilula.
       Segurar PageUp ou PageDown + seta esquerda entra na lateral
       sem mexer no console/cartucho selecionado. */
    if (tecla == SDLK_PAGEUP || tecla == SDLK_PAGEDOWN) {
        sidebar_visivel=1;
        int passo = tecla == SDLK_PAGEUP ? -1 : 1;
        if (foco != FOCO_SIDEBAR) {
            foco_antes_da_lateral=foco;
            foco = FOCO_SIDEBAR;
        } else {
            item_lateral = (item_lateral + passo + TOTAL_ACOES_LATERAIS)
                         % TOTAL_ACOES_LATERAIS;
        }
        ui_som_tocar(UI_SOM_NAVEGACAO);
        return MENU_ACAO_NENHUMA;
    }
    if (tecla == SDLK_LEFT) {
        const Uint8 *teclas = SDL_GetKeyboardState(NULL);
        if (teclas && (teclas[SDL_SCANCODE_PAGEUP] ||
                       teclas[SDL_SCANCODE_PAGEDOWN])) {
            sidebar_visivel=1;
            foco = FOCO_SIDEBAR;
            return MENU_ACAO_NENHUMA;
        }
    }

    if (tecla == SDLK_TAB) {
        /* Tab: ocultar/mostrar; ao restaurar, a lateral recebe foco. */
        sidebar_visivel = !sidebar_visivel;
        if(sidebar_visivel && foco!=FOCO_SIDEBAR) foco_antes_da_lateral=foco;
        foco = sidebar_visivel ? FOCO_SIDEBAR : FOCO_CARROSSEL;
        ui_som_tocar(UI_SOM_NAVEGACAO);
        return MENU_ACAO_NENHUMA;
    }

    if (foco == FOCO_SIDEBAR) {
        if (tecla == SDLK_UP) {
            item_lateral = (item_lateral + TOTAL_ACOES_LATERAIS - 1) % TOTAL_ACOES_LATERAIS;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if (tecla == SDLK_DOWN) {
            item_lateral = (item_lateral + 1) % TOTAL_ACOES_LATERAIS;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if (tecla == SDLK_RIGHT || tecla == SDLK_ESCAPE) {
            foco = foco_antes_da_lateral==FOCO_CABECALHO && consoles_cabecalho_visivel
                ? FOCO_CABECALHO : FOCO_CARROSSEL;
        } else if (tecla_confirmar(tecla)) {
            switch (item_lateral) {
            case LATERAL_SAIR:
                return MENU_ACAO_SAIR;
            case LATERAL_CONFIGURACOES:
                tela_configuracoes = 1;
                opcao_configuracoes = 0;
                break;
            case LATERAL_CUSTOMIZACAO:
                tela_aparencia=1; opcao_aparencia=0;
                break;
            case LATERAL_CONQUISTAS:
                ui_menu_aviso("RetroAchievements: em desenvolvimento");
                break;
            case LATERAL_FILTROS:
                abrir_filtros();
                break;
            case LATERAL_FAVORITOS:
                tela_biblioteca=BIBLIOTECA_FAVORITOS;
                carousel_exibir_grade_favoritos(true);
                break;
            }
        }
        return MENU_ACAO_NENHUMA;
    }

    switch (foco) {
    case FOCO_CABECALHO:
        if (tecla == SDLK_LEFT) {
            if(sidebar_visivel && sel==0) { foco_antes_da_lateral=foco; foco=FOCO_SIDEBAR; }
            else trocar_console(-1);
            ui_som_tocar(UI_SOM_NAVEGACAO);
        }
        else if (tecla == SDLK_RIGHT) { trocar_console(+1); ui_som_tocar(UI_SOM_NAVEGACAO); }
        else if (tecla == SDLK_DOWN || tecla_confirmar(tecla)) foco = FOCO_CARROSSEL;
        else if (tecla == SDLK_h) {
            if (modificadores & KMOD_SHIFT) mostrar_todos_consoles();
            else if (total_visiveis > 0) ocultar_console_atual();
        }
        break;

    case FOCO_CARROSSEL:
        if (tecla == SDLK_LEFT) {
            bool grade=ui_game_view_get()==GAME_VIEW_CARD && ui_card_layout_get()==CARD_LAYOUT_GRID;
            if(sidebar_visivel && carousel_na_borda_esquerda(grade)) {
                foco_antes_da_lateral=foco; foco=FOCO_SIDEBAR;
                ui_som_tocar(UI_SOM_NAVEGACAO);
            } else {
                mover_carousel_esquerda();
                if(carousel_total_visiveis()>1) ui_som_tocar(UI_SOM_NAVEGACAO);
            }
        }
        else if (tecla == SDLK_RIGHT) { mover_carousel_direita(); if(carousel_total_visiveis()>1) ui_som_tocar(UI_SOM_NAVEGACAO); }
        else if (tecla == SDLK_UP) {
            if(ui_game_view_get()==GAME_VIEW_CARD &&
               ui_card_layout_get()==CARD_LAYOUT_GRID &&
               carousel_mover_grade_vertical(-1)) ui_som_tocar(UI_SOM_NAVEGACAO);
            else if(consoles_cabecalho_visivel) foco = FOCO_CABECALHO;
        }
        else if (tecla == SDLK_DOWN) {
            if(ui_game_view_get()==GAME_VIEW_CARD &&
               ui_card_layout_get()==CARD_LAYOUT_GRID &&
               carousel_mover_grade_vertical(+1)) ui_som_tocar(UI_SOM_NAVEGACAO);
        }
        else if (tecla_confirmar(tecla)) {
            if (total_visiveis > 0 && carousel_total_visiveis() > 0)
                return MENU_ACAO_INICIAR_JOGO;
            ui_menu_aviso(carousel_console_tem_jogos(console_selecionado())
                ?"Nenhum jogo com os filtros atuais":"Nenhuma ROM neste console");
        }
        break;

    case FOCO_SAIR:
        if (tecla == SDLK_UP) foco = FOCO_CARROSSEL;
        else if (tecla == SDLK_LEFT) foco = FOCO_SIDEBAR;
        else if (tecla_confirmar(tecla)) return MENU_ACAO_SAIR;
        break;
    case FOCO_SIDEBAR:
        break;
    }

    return MENU_ACAO_NENHUMA;
}

/* Mesma geometria para renderizacao e hit-test (mouse/controle/teclado).
   Nenhum item fica fora do painel quando a janela e menor. */
typedef enum {
    MODAL_NENHUM, MODAL_CONFIG, MODAL_CONTROLES, MODAL_CUSTOMIZACAO, MODAL_BIBLIOTECA,
    MODAL_BARRA_LATERAL, MODAL_CONSOLES, MODAL_JOGOS, MODAL_WALLPAPERS
} MenuModal;

static MenuModal menu_modal_atual(void) {
    if(tela_biblioteca==BIBLIOTECA_FILTROS) return MODAL_BIBLIOTECA;
    if(tela_controles) return MODAL_CONTROLES;
    if(tela_wallpapers) return MODAL_WALLPAPERS;
    if(tela_estilo_lateral) return MODAL_BARRA_LATERAL;
    if(tela_estilo_consoles) return MODAL_CONSOLES;
    if(tela_visualizacao) return MODAL_JOGOS;
    if(tela_aparencia) return MODAL_CUSTOMIZACAO;
    if(tela_configuracoes) return MODAL_CONFIG;
    return MODAL_NENHUM;
}
static int menu_modal_quantidade(MenuModal m) {
    switch(m) {
    case MODAL_BIBLIOTECA: return biblioteca_quantidade();
    case MODAL_CONTROLES: return TOTAL_OPCOES_CONTROLES;
    case MODAL_BARRA_LATERAL: return TOTAL_OPCOES_LATERAL;
    case MODAL_CONSOLES: return TOTAL_OPCOES_CONSOLES;
    case MODAL_JOGOS: return TOTAL_OPCOES_VISUALIZACAO;
    case MODAL_WALLPAPERS: return TOTAL_OPCOES_WALLPAPERS;
    case MODAL_CUSTOMIZACAO: return TOTAL_OPCOES_APARENCIA;
    case MODAL_CONFIG: return tela_configuracoes==3?efeito_total():total_opcoes_config;
    default: return 0;
    }
}
static SDL_Rect menu_modal_geometria(MenuModal m,int vw,int vh,int *passo) {
    int n=menu_modal_quantidade(m);
    int largura=m==MODAL_BIBLIOTECA?570:m==MODAL_CONTROLES?500:m==MODAL_BARRA_LATERAL?460:
                m==MODAL_CONSOLES?450:
                m==MODAL_JOGOS?460:
                m==MODAL_WALLPAPERS?535:
                m==MODAL_CUSTOMIZACAO?435:(m==MODAL_CONFIG && tela_configuracoes==3?540:m==MODAL_CONFIG && tela_configuracoes==2?480:340);
    if(largura>vw-42) largura=vw-42;
    if(largura<200) largura=200;
    int altura=75+n*(m==MODAL_CONFIG?45:50);
    if(altura>vh-46) altura=vh-46;
    if(altura<90) altura=90;
    int passo_linha=(altura-(m==MODAL_BIBLIOTECA?84:67))/(n?n:1);
    if(passo_linha>50) passo_linha=50;
    if(passo_linha<16) passo_linha=16;
    if(passo) *passo=passo_linha;
    return (SDL_Rect){(vw-largura)/2,(vh-altura)/2,largura,altura};
}
/* Geometria compartilhada do editor: dropdown sobreposto, setas e sliders reais. */
typedef struct { SDL_Rect painel, linha[9], popup[3], esquerda, direita, paleta, slider[4], previa, moldura, teste; } EfeitoLayout;
static EfeitoLayout efeito_layout(int vw,int vh) {
    EfeitoLayout g={0};
    int w=vw-40; if(w>1200) w=1200;
    int lado=w>=780 && vh>=420;
    int h=(efeito_nsliders()||lado)?640:250; if(h>vh-32) h=vh-32;
    if(w<240 || h<160) return g;
    g.painel=(SDL_Rect){(vw-w)/2,(vh-h)/2,w,h};
    /* Reservar cabecalho e rodape antes de distribuir as linhas.
       A variante recebe altura extra sem alterar a ordem de foco. */
    int n=efeito_total(), extra=efeito_nsliders()?24:0;
    int disponivel=h-100;
    if(disponivel<n*24+extra) extra=0;
    int passo=(disponivel-extra)/n;
    int largura=lado?w*50/100-30:w-40;
    if(lado) {
        int pw=w-largura-92; if(pw>640) pw=640;
        int ph=pw*144/160; if(ph>h-188) {ph=h-188; pw=ph*160/144;}
        /* Escala inteira da cena 160x144: pixels do mesmo tamanho, sem sobras. */
        if(pw>=160) {pw=pw/160*160; ph=pw/160*144;}
        int px=g.painel.x+largura+40+(w-largura-60-pw)/2;
        g.previa=(SDL_Rect){px,g.painel.y+96,pw,ph};
        g.moldura=(SDL_Rect){px-14,g.previa.y-25,pw+28,ph+38};
        /* Seletor de cena acima da moldura; some se nao houver espaco. */
        if(g.moldura.y-(g.painel.y+50)>=20)
            g.teste=(SDL_Rect){g.moldura.x+g.moldura.w-124,g.moldura.y-22,124,18};
    }
    int y=g.painel.y+(lado?84:54);
    for(int i=0;i<n;++i) {
        if(lado && i==0) continue;
        int altura=passo+(efeito_nsliders()&&i==1?extra:0);
        g.linha[i]=(SDL_Rect){g.painel.x+20,y,largura,altura-6};
        y+=altura;
    }
    if(lado) {
        int aplicar=efeito_idx_aplicar(), cancelar=aplicar+1;
        int bw=w/6, by=g.painel.y+h-48;
        g.linha[aplicar]=(SDL_Rect){g.painel.x+w-bw-20,by,bw,36};
        g.linha[cancelar]=(SDL_Rect){g.painel.x+w-2*bw-30,by,bw,36};
        g.linha[0]=(SDL_Rect){g.painel.x+w-260,g.painel.y+12,240,36};
    }
    SDL_Rect l=g.linha[1]; int aw=l.h<40?l.h:40;
    if(aw<0) aw=0;
    g.esquerda=(SDL_Rect){l.x,l.y+(l.h-aw)/2,aw,aw};
    g.direita=(SDL_Rect){l.x+l.w-aw,l.y+(l.h-aw)/2,aw,aw};
    int ph=l.h-32; if(ph>20) ph=20; if(ph<0) ph=0;
    int largura_paleta=l.w-2*aw-24;
    if(largura_paleta>220) largura_paleta=220;
    g.paleta=(SDL_Rect){l.x+(l.w-largura_paleta)/2,l.y+l.h-ph-8,largura_paleta,ph};
    for(int i=0;i<efeito_nsliders();++i) {
        l=g.linha[i+2];
        g.slider[i]=(SDL_Rect){l.x+l.w/2,l.y+l.h/2-4,l.w/2-64,8};
    }
    for(int i=0;i<3;++i) g.popup[i]=(SDL_Rect){g.linha[0].x+g.linha[0].w/2,g.linha[0].y+g.linha[0].h+i*36,g.linha[0].w/2,36};
    return g;
}
static int efeito_dentro(SDL_Rect r,int x,int y) {
    SDL_Point p={x,y}; return SDL_PointInRect(&p,&r);
}
static MenuAcao efeito_clique(int x,int y,int vw,int vh) {
    EfeitoLayout g=efeito_layout(vw,vh);
    if(!g.painel.w) return MENU_ACAO_NENHUMA;
    if(efeito_dropdown) {
        for(int i=0;i<3;++i) if(efeito_dentro(g.popup[i],x,y)) {
            efeito_selecionar_familia(i); return MENU_ACAO_NENHUMA;
        }
        efeito_dropdown=0; return MENU_ACAO_NENHUMA;
    }
    if(g.teste.w && efeito_dentro(g.teste,x,y)) { previa_cena_teste_alternar(); return MENU_ACAO_NENHUMA; }
    if(g.previa.w && efeito_dentro(g.moldura,x,y)) { efeito_previa_foco=1; return MENU_ACAO_NENHUMA; }
    efeito_previa_foco=0;
    for(int i=0;i<efeito_total();++i) if(efeito_dentro(g.linha[i],x,y)) {
        efeito_foco=i;
        if(efeito_nsliders() && i==1) {
            if(efeito_dentro(g.esquerda,x,y)) return ui_menu_tecla(SDLK_LEFT,0);
            if(efeito_dentro(g.direita,x,y)) return ui_menu_tecla(SDLK_RIGHT,0);
        } else if(i>=2 && i<2+efeito_nsliders()) {
            SDL_Rect b=g.slider[i-2]; b.y=g.linha[i].y; b.h=g.linha[i].h;
            if(b.w>0 && x>=b.x-6 && x<=b.x+b.w+6 && y>=b.y && y<b.y+b.h) {
                int *campo=efeito_campo(i);
                if(campo) {
                    int dx=x-b.x; if(dx<0) dx=0; if(dx>b.w) dx=b.w;
                    *campo=(int)(((long long)dx*100+b.w/2)/b.w);
                }
            }
        } else return ui_menu_tecla(SDLK_RETURN,0);
        return MENU_ACAO_NENHUMA;
    }
    return MENU_ACAO_NENHUMA;
}
/* Mesma geometria para desenho e mouse. A faixa mostra ate CABECALHO_SLOTS
   consoles (extensao tirada do menu default); sem setas nem contador, a
   navegacao e por teclado/controle ou clicando no icone. */
typedef struct {
    int inicio, mostrados, x0;
    int y0;                 /* topo dos slots */
    SDL_Rect pilula;        /* w==0 sem pilula */
    SDL_Rect l1, r1;
} CabecalhoLayout;
static CabecalhoLayout cabecalho_layout(int x_area,int largura_area) {
    CabecalhoLayout g={0};
    const int reserva=consoles_pilula ? 2*(CAB_TECLA_W+CAB_GAP+CAB_PAD) : 0;
    int max_slots=(largura_area-reserva)/SLOT_W;
    if(max_slots>CABECALHO_SLOTS) max_slots=CABECALHO_SLOTS;
    if(max_slots<1) max_slots=1;
    if(total_visiveis>max_slots) {
        g.inicio=sel-max_slots/2;
        if(g.inicio<0) g.inicio=0;
        if(g.inicio>total_visiveis-max_slots) g.inicio=total_visiveis-max_slots;
    }
    g.mostrados=total_visiveis-g.inicio;
    if(g.mostrados>max_slots) g.mostrados=max_slots;
    g.x0=x_area+(largura_area-g.mostrados*SLOT_W)/2;
    g.y0=6;
    if(consoles_pilula) {
        g.y0=CAB_PILULA_Y+(CAB_PILULA_H-SLOT_H)/2;
        g.pilula=(SDL_Rect){g.x0-CAB_PAD,CAB_PILULA_Y,
                            g.mostrados*SLOT_W+2*CAB_PAD,CAB_PILULA_H};
        int ty=CAB_PILULA_Y+(CAB_PILULA_H-CAB_TECLA_H)/2;
        g.l1=(SDL_Rect){g.pilula.x-CAB_GAP-CAB_TECLA_W,ty,CAB_TECLA_W,CAB_TECLA_H};
        g.r1=(SDL_Rect){g.pilula.x+g.pilula.w+CAB_GAP,ty,CAB_TECLA_W,CAB_TECLA_H};
    }
    return g;
}

static SDL_Rect area_biblioteca(int vw,int vh) {
    return (SDL_Rect){SIDEBAR_RECOLHIDA,ALTURA_CABECALHO,vw-SIDEBAR_RECOLHIDA,
                      vh-ALTURA_CABECALHO-ALTURA_TITULO-AREA_ANIMACAO_FUTURA};
}

/* Clique em qualquer cartucho lateral move o mesmo indice do titulo. */
MenuAcao ui_menu_clique(int mx,int my) {
    int vw=0,vh=0;
    obter_tamanho_ui(&vw,&vh);
    if(vw<=0 || vh<=0) return MENU_ACAO_NENHUMA;
    if(tela_biblioteca==BIBLIOTECA_FAVORITOS) {
        const SDL_Point ponto={mx,my};
        SDL_Rect sidebar;
        int lista_y, passo;
        obter_geometria_sidebar(vh,&sidebar,&lista_y,&passo,NULL);
        if(!sidebar_visivel || !SDL_PointInRect(&ponto,&sidebar)) {
            return carousel_clicar_grade(mx,my,area_biblioteca(vw,vh))==2
                ? MENU_ACAO_INICIAR_JOGO : MENU_ACAO_NENHUMA;
        }
        ui_menu_fechar_favoritos();
        const int coracao_y=lista_y+LATERAL_FAVORITOS*passo;
        if(my>=coracao_y && my<coracao_y+passo) return MENU_ACAO_NENHUMA;
    }
    if(cores_ui_ativa()) { cores_ui_clique(mx,my); return MENU_ACAO_NENHUMA; }
    if(ui_cards_editando() || tela_previa_wallpaper) return MENU_ACAO_NENHUMA;
    if(tela_configuracoes==3) return efeito_clique(mx,my,vw,vh);
    MenuModal modal=menu_modal_atual();
    if(modal!=MODAL_NENHUM) {
        int passo=0;
        SDL_Rect painel=menu_modal_geometria(modal,vw,vh,&passo);
        int n=menu_modal_quantidade(modal);
        int y0=painel.y+(modal==MODAL_BIBLIOTECA?76:59);
        if(mx>=painel.x+11 && mx<painel.x+painel.w-11 &&
           my>=y0 && my<y0+n*passo) {
            int item=(my-y0)/passo;
            if(item<0 || item>=n) return MENU_ACAO_NENHUMA;
            switch(modal) {
            case MODAL_BARRA_LATERAL: opcao_estilo_lateral=item; break;
            case MODAL_CONSOLES: opcao_estilo_consoles=item; break;
            case MODAL_JOGOS: opcao_visualizacao=item; break;
            case MODAL_WALLPAPERS: opcao_wallpapers=item; break;
            case MODAL_CUSTOMIZACAO: opcao_aparencia=item; break;
            case MODAL_CONTROLES:
                if(capturando_controle) return MENU_ACAO_NENHUMA;
                opcao_controles=item; break;
            case MODAL_CONFIG: opcao_configuracoes=item; break;
            case MODAL_BIBLIOTECA: opcao_biblioteca=item; break;
            default: break;
            }
            return ui_menu_tecla(SDLK_RETURN,0);
        }
        return MENU_ACAO_NENHUMA;
    }
    SDL_Rect painel_sidebar; int lista_y=0, h_item_sidebar=0;
    obter_geometria_sidebar(vh,&painel_sidebar,&lista_y,&h_item_sidebar,NULL);
    if(sidebar_visivel && mx>=painel_sidebar.x && mx<painel_sidebar.x+painel_sidebar.w &&
       my>=painel_sidebar.y && my<painel_sidebar.y+painel_sidebar.h) {
        for(int i=0;i<TOTAL_ACOES_LATERAIS;++i) {
            int cy=lista_y+i*h_item_sidebar+h_item_sidebar/2;
            int half=h_item_sidebar/2;
            if(my>=cy-half && my<cy+half) {
                if (item_lateral != i || foco != FOCO_SIDEBAR) ui_som_tocar(UI_SOM_NAVEGACAO);
                item_lateral=i;
                foco=FOCO_SIDEBAR;
                return ui_menu_tecla(SDLK_RETURN,0);
            }
        }
        foco=FOCO_SIDEBAR;
        return MENU_ACAO_NENHUMA;
    }
    if(consoles_cabecalho_visivel && my>=0 && my<ALTURA_CABECALHO &&
       mx>=SIDEBAR_RECOLHIDA && mx<vw && total_visiveis>0) {
        CabecalhoLayout g=cabecalho_layout(SIDEBAR_RECOLHIDA,vw-SIDEBAR_RECOLHIDA);
        if(consoles_pilula && g.mostrados>0 && my>=g.l1.y && my<g.l1.y+g.l1.h) {
            int dir=(mx>=g.l1.x && mx<g.l1.x+g.l1.w)?-1:
                    (mx>=g.r1.x && mx<g.r1.x+g.r1.w)?1:0;
            if(dir) { foco=FOCO_CABECALHO; trocar_console(dir); ui_som_tocar(UI_SOM_NAVEGACAO); return MENU_ACAO_NENHUMA; }
        }
        if(mx>=g.x0 && mx<g.x0+g.mostrados*SLOT_W) {
            int novo=g.inicio+(mx-g.x0)/SLOT_W;
            foco=FOCO_CABECALHO;
            if(novo!=sel) { sel=novo; aplicar_selecao(); ui_som_tocar(UI_SOM_NAVEGACAO); }
        }
        return MENU_ACAO_NENHUMA;
    }
    SDL_Rect faixa=area_biblioteca(vw,vh);
    if(mx<faixa.x || mx>faixa.x+faixa.w || my<faixa.y || my>faixa.y+faixa.h+ALTURA_TITULO)
        return MENU_ACAO_NENHUMA;
    if(!carousel_total_visiveis()) return MENU_ACAO_NENHUMA;
    if(ui_game_view_get()==GAME_VIEW_CARD &&
       ui_card_layout_get()==CARD_LAYOUT_GRID) {
        int resultado=carousel_clicar_grade(mx,my,faixa);
        if(resultado) {
            foco=FOCO_CARROSSEL;
            if(resultado==2) return MENU_ACAO_INICIAR_JOGO;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        }
        return MENU_ACAO_NENHUMA;
    }
    int cx=faixa.x+faixa.w/2;
    int cy=faixa.y+(int)(faixa.h*0.47f);
    int cart=(int)(faixa.h*0.62f);
    if(cart>(int)(faixa.w*0.30f)) cart=(int)(faixa.w*0.30f);
    if(cart>340) cart=340;
    if(cart<64) cart=64;
    int zona=cart*46/100;
    foco=FOCO_CARROSSEL;
    if(mx<cx-zona) { mover_carousel_esquerda(); if(carousel_total_visiveis()>1) ui_som_tocar(UI_SOM_NAVEGACAO); }
    else if(mx>cx+zona) { mover_carousel_direita(); if(carousel_total_visiveis()>1) ui_som_tocar(UI_SOM_NAVEGACAO); }
    else if(my>=cy-cart/2 && my<cy+cart/2) return MENU_ACAO_INICIAR_JOGO;
    return MENU_ACAO_NENHUMA;
}
void ui_menu_arrastar(int mx,int my) { cores_ui_arrastar(mx,my); }
void ui_menu_soltar(void) { cores_ui_soltar(); }
void ui_menu_rolagem(int direcao) {
    if(tela_biblioteca==BIBLIOTECA_FAVORITOS) {
        carousel_mover_grade_vertical(direcao>0?-1:1);
        return;
    }
    if(tela_biblioteca==BIBLIOTECA_FILTROS || tela_controles || cores_ui_ativa() || ui_cards_editando() || tela_previa_wallpaper ||
       tela_aparencia || tela_configuracoes || tela_estilo_lateral ||
       tela_estilo_consoles || tela_visualizacao || tela_wallpapers ||
       !direcao) return;
    foco=FOCO_CARROSSEL;
    if(direcao>0) mover_carousel_esquerda();
    else mover_carousel_direita();
    if(carousel_total_visiveis()>1) ui_som_tocar(UI_SOM_NAVEGACAO);
}


/* Arrastar uma imagem para a janela abre a previa, sem modificar preferencias ate confirmar. */
void ui_menu_wallpaper_solto(const char *caminho) {
    if(cores_ui_ativa() || tela_biblioteca!=BIBLIOTECA_FECHADA) return;
    if(!caminho || !*caminho || !extensao_imagem(caminho)) {
        ui_menu_aviso("Solte um PNG, JPG ou GIF"); return;
    }
    SDL_Texture *tex=imagem_textura(renderer,caminho);
    if(!tex) {ui_menu_aviso("Imagem invalida");return;}
    if(preview_textura) SDL_DestroyTexture(preview_textura);
    preview_textura=tex;
    snprintf(preview_custom_path,sizeof(preview_custom_path),"%s",caminho);
    tela_previa_wallpaper=1;
}
/* ---------- desenho ---------- */

static void preencher(SDL_Rect r, SDL_Color c) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(renderer, &r);
}

static void contorno(SDL_Rect r, int espessura, SDL_Color c) {
    preencher((SDL_Rect){ r.x, r.y, r.w, espessura }, c);
    preencher((SDL_Rect){ r.x, r.y + r.h - espessura, r.w, espessura }, c);
    preencher((SDL_Rect){ r.x, r.y + espessura, espessura, r.h - 2 * espessura }, c);
    preencher((SDL_Rect){ r.x + r.w - espessura, r.y + espessura, espessura, r.h - 2 * espessura }, c);
}

/* Bordas suaves reais: cobertura subpixel da curva numa textura RGBA.
   Cache de geometrias evita reconstruir os paineis a cada frame. */
#define LIMITE_CACHE_ARREDONDADO 96
typedef struct {
    int w, h;
    float raio, borda;
    SDL_Color cor;
    SDL_Texture *tex;
} EntradaArredondado;
static EntradaArredondado cache_arredondados[LIMITE_CACHE_ARREDONDADO];
static int total_cache_arredondado=0;
static int proximo_cache_arredondado=0;

static float limite01(float n) {
    return n<0.0f?0.0f:(n>1.0f?1.0f:n);
}
/* Distancia com sinal ate a borda de um retangulo arredondado (negativa
   dentro). */
static float distancia_retangulo_arredondado(float px,float py,float w,float h,
                                             float raio) {
    float mx=w*0.5f,my=h*0.5f;
    float dx=fabsf(px-mx)-(mx-raio);
    float dy=fabsf(py-my)-(my-raio);
    float fx=dx>0.0f?dx:0.0f,fy=dy>0.0f?dy:0.0f;
    return sqrtf(fx*fx+fy*fy)+fminf(fmaxf(dx,dy),0.0f)-raio;
}
/* Pixels reais por pixel logico. O menu usa 1280x720 logicos, ampliados pelo
   SDL para o tamanho da janela. */
static float escala_fisica_ui(void) {
    float sx=1.0f,sy=1.0f;
    SDL_RenderGetScale(renderer,&sx,&sy);
    float s=fminf(sx,sy);
    return s>0.0f?s:1.0f;
}
static void limpar_cache_arredondado(void) {
    for(int i=0;i<total_cache_arredondado;++i) {
        if(cache_arredondados[i].tex) SDL_DestroyTexture(cache_arredondados[i].tex);
        cache_arredondados[i].tex=NULL;
    }
    total_cache_arredondado=proximo_cache_arredondado=0;
}
/* Todas as medidas aqui sao em pixels fisicos. borda=0 preenche a forma. */
static SDL_Texture *textura_arredondada(int w,int h,float raio,SDL_Color cor,float borda) {
    for(int i=0;i<total_cache_arredondado;++i) {
        EntradaArredondado *e=&cache_arredondados[i];
        if(e->w==w && e->h==h && e->raio==raio && e->borda==borda &&
           memcmp(&e->cor,&cor,sizeof(cor))==0) return e->tex;
    }
    SDL_Surface *superficie=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
    if(!superficie) return NULL;
    if(SDL_LockSurface(superficie)!=0) {SDL_FreeSurface(superficie);return NULL;}
    float interno_w=w-2.0f*borda, interno_h=h-2.0f*borda;
    float interno_raio=fmaxf(raio-borda,0.0f);
    for(int y=0;y<h;++y) {
        Uint32 *linha=(Uint32*)((Uint8*)superficie->pixels+y*superficie->pitch);
        for(int x=0;x<w;++x) {
            float px=x+0.5f, py=y+0.5f;
            float cobertura=limite01(0.5f-distancia_retangulo_arredondado(
                                           px,py,(float)w,(float)h,raio));
            if(borda>0.0f && interno_w>0.0f && interno_h>0.0f) {
                float interior=limite01(0.5f-distancia_retangulo_arredondado(
                    px-borda,py-borda,interno_w,interno_h,interno_raio));
                cobertura=limite01(cobertura-interior);
            }
            Uint8 alpha=(Uint8)(cor.a*cobertura+0.5f);
            linha[x]=SDL_MapRGBA(superficie->format,cor.r,cor.g,cor.b,alpha);
        }
    }
    SDL_UnlockSurface(superficie);
    SDL_Texture *tex=SDL_CreateTextureFromSurface(renderer,superficie);
    SDL_FreeSurface(superficie);
    if(!tex) return NULL;
    SDL_SetTextureBlendMode(tex,SDL_BLENDMODE_BLEND);
#if SDL_VERSION_ATLEAST(2,0,12)
    SDL_SetTextureScaleMode(tex,SDL_ScaleModeLinear);
#endif
    int indice;
    if(total_cache_arredondado<LIMITE_CACHE_ARREDONDADO) indice=total_cache_arredondado++;
    else {
        indice=proximo_cache_arredondado++%LIMITE_CACHE_ARREDONDADO;
        SDL_DestroyTexture(cache_arredondados[indice].tex);
    }
    cache_arredondados[indice]=(EntradaArredondado){w,h,raio,borda,cor,tex};
    return tex;
}
/* Recebe medidas logicas, mas gera a textura no tamanho em que ela aparece na
   tela. Assim a curva nao e ampliada depois (causa do serrilhamento). */
static void arredondado_traco(SDL_Rect a,int raio,SDL_Color cor,float borda) {
    if(a.w<=0 || a.h<=0) return;
    if(raio>a.w/2) raio=a.w/2;
    if(raio>a.h/2) raio=a.h/2;
    if(raio<0) raio=0;
    if(borda<0.0f) borda=0.0f;
    const float s=escala_fisica_ui();
    int w=(int)lroundf(a.w*s), h=(int)lroundf(a.h*s);
    if(w<1) w=1;
    if(h<1) h=1;
    SDL_Texture *tex=textura_arredondada(w,h,raio*s,cor,borda*s);
    if(tex) SDL_RenderCopy(renderer,tex,NULL,&a);
}
static void arredondado(SDL_Rect a,int raio,SDL_Color cor,int borda) {
    arredondado_traco(a,raio,cor,(float)borda);
}
void ui_menu_retangulo(SDL_Rect r,int raio,SDL_Color cor,int borda) {
    arredondado(r,raio,cor,borda);
}
static void desenhar_capsula(SDL_Rect r,SDL_Color fundo,SDL_Color borda) {
    arredondado(r,r.h/2,fundo,0);
    arredondado(r,r.h/2,borda,1);
}
/* Relógio e bateria em uma cápsula da paleta ativa. */
static void desenhar_relogio(int vw) {
    time_t agora=time(NULL);
    struct tm *tm=localtime(&agora);
    if(!tm) return;
    char horario[32];
    strftime(horario,sizeof(horario),"%H:%M",tm);
    int pct=-1;
#ifdef _WIN32
    SYSTEM_POWER_STATUS energia;
    if(GetSystemPowerStatus(&energia) && energia.BatteryLifePercent!=255)
        pct=(int)energia.BatteryLifePercent;
#endif
    char porcentagem[16]="";
    if(pct>=0) snprintf(porcentagem,sizeof(porcentagem),"%d%%",pct);
    const int margem_direita=28, espacamento=18, largura_bateria=28;
    const int largura_hora=ui_texto_largura(horario,1);
    const int largura_percentual=pct>=0?ui_texto_largura(porcentagem,1):0;
    const int largura_total=largura_hora+(pct>=0?espacamento+largura_bateria+8+largura_percentual:0);
    const int inicio_x=vw-margem_direita-largura_total;
    const int texto_y=19;
    const int altura_texto=ui_texto_altura(1);
    SDL_Rect faixa={inicio_x-12,texto_y-7,largura_total+24,altura_texto+14};
    const UiOverlayPalette t=ui_overlay_palette();
    desenhar_capsula(faixa,t.panel,t.border);
    SDL_Color sombra={0,0,0,0}, tinta=t.text;
    ui_texto_desenhar(horario,inicio_x,texto_y,1,tinta,sombra);
    if(pct<0) return;

    const int bateria_x=inicio_x+largura_hora+espacamento;
    const int bateria_y=texto_y+(altura_texto-13)/2;
    SDL_Rect corpo={bateria_x,bateria_y,25,13};
    /* Mantem a bateria anterior: corpo com cantos arredondados,
       terminal lateral e preenchimento colorido. */
    arredondado(corpo,3,(SDL_Color){tinta.r,tinta.g,tinta.b,230},1);
    preencher((SDL_Rect){corpo.x+26,corpo.y+4,2,5},
             (SDL_Color){tinta.r,tinta.g,tinta.b,215});
    int capacidade=pct;
    if(capacidade<0) capacidade=0;
    if(capacidade>100) capacidade=100;
    SDL_Color carga=capacidade<20 ? (SDL_Color){244,108,101,245}
                                 : (SDL_Color){110,210,160,240};
    SDL_Rect nivel={corpo.x+2,corpo.y+2,21*capacidade/100,9};
    if(nivel.w>0) arredondado(nivel,2,carga,0);
    ui_texto_desenhar(porcentagem,bateria_x+largura_bateria+8,texto_y,1,
                     tinta,sombra);
}

void ui_menu_controle_conectado(int sim) { controle_presente=sim!=0; }

/* Papel de parede em modo "cobrir": preenche a janela cortando o excesso, sem deformar. */
static void desenhar_fundo(int vw, int vh) {
    const UiTema *tema = ui_tema_atual();

    SDL_Texture *wallpaper=ui_wallpaper_textura();
    if (!wallpaper) {
        preencher((SDL_Rect){ 0, 0, vw, vh }, tema->cor_fundo);
        return;
    }

    int tw = 0, th = 0;
    SDL_QueryTexture(wallpaper, NULL, NULL, &tw, &th);

    if (tw <= 0 || th <= 0) {
        SDL_RenderCopy(renderer, wallpaper, NULL, &(SDL_Rect){0,0,vw,vh});
        return;
    }

    float escala = (float)vw / tw;
    if ((float)vh / th > escala) escala = (float)vh / th;

    SDL_Rect origem;
    origem.w = (int)(vw / escala + 0.5f);
    origem.h = (int)(vh / escala + 0.5f);
    if (origem.w > tw) origem.w = tw;
    if (origem.h > th) origem.h = th;
    origem.x = (tw - origem.w) / 2;
    origem.y = (th - origem.h) / 2;

    SDL_RenderCopy(renderer, wallpaper, &origem, &(SDL_Rect){0,0,vw,vh});
}

/* Desenha 'tex' (w x h) encaixada e centralizada em 'caixa', sem deformar. */
static void desenhar_encaixado(SDL_Texture *tex, int w, int h, SDL_Rect caixa, Uint8 alfa) {
    if (!tex || w <= 0 || h <= 0) return;

    float escala = (float)caixa.w / w;
    if ((float)caixa.h / h < escala) escala = (float)caixa.h / h;

    int dw = (int)(w * escala + 0.5f);
    int dh = (int)(h * escala + 0.5f);
    SDL_Rect destino = { caixa.x + (caixa.w - dw) / 2, caixa.y + (caixa.h - dh) / 2, dw, dh };

    SDL_SetTextureAlphaMod(tex, alfa);
    SDL_RenderCopy(renderer, tex, NULL, &destino);
    SDL_SetTextureAlphaMod(tex, 255);
}

static void contorno_selecao_esp(SDL_Rect r,int raio,SDL_Color cor,float esp);
static void desenhar_cabecalho(int x_area, int largura_area) {
    int vw = largura_area;

    if (total_visiveis == 0) {
        ui_texto_desenhar_centro("Nenhum console ativo", x_area + vw / 2, 30, 2,
                                 cor_texto_ui(), cor_sombra_ui());
        ui_texto_desenhar_centro(total_itens && ocultar_sem_roms
                                 ? "Desative o filtro em Configurações" : "Confira a pasta cores/",
                                 x_area + vw / 2, 52, 2,
                                 cor_texto_suave_ui(), cor_sombra_ui());
        return;
    }

    CabecalhoLayout g=cabecalho_layout(x_area,vw);
    int inicio=g.inicio, mostrados=g.mostrados, x0=g.x0;
    const int y0 = g.y0;
    const int com_pilula = consoles_pilula;

    if (com_pilula) {
        const Preset preset = preset_ativo();
        SDL_Color vidro = preset==PRESET_LIGHT ? (SDL_Color){25,37,73,142}
                                               : (SDL_Color){221,238,251,148};
        SDL_Color borda = preset==PRESET_LIGHT ? (SDL_Color){218,231,255,100}
                                               : (SDL_Color){255,255,255,153};
        arredondado((SDL_Rect){g.pilula.x+2,g.pilula.y+3,g.pilula.w,g.pilula.h},
                    g.pilula.h/2,(SDL_Color){12,23,45,22},0);
        desenhar_capsula(g.pilula,vidro,borda);
        const SDL_Rect teclas[2]={g.l1,g.r1};
        const char *nomes[2]={"L1","R1"};
        for(int t=0;t<2;++t) {
            arredondado(teclas[t],10,vidro,0);
            arredondado(teclas[t],10,borda,1);
            ui_texto_desenhar_centro(nomes[t],teclas[t].x+teclas[t].w/2,
                                     teclas[t].y+(teclas[t].h-ui_texto_altura(2))/2,
                                     2,cor_texto_ui(),cor_sombra_ui());
        }
        /* Selecao em capsula, como no menu lateral. */
        int ks=sel-inicio;
        if(ks>=0 && ks<mostrados) {
            SDL_Rect cap={x0+ks*SLOT_W+6,g.pilula.y+6,SLOT_W-12,g.pilula.h-12};
            SDL_Color destaque=(preset==PRESET_LIGHT)?(SDL_Color){255,255,255,60}
                                                     :(SDL_Color){255,255,255,110};
            arredondado(cap,cap.h/2,destaque,0);
            contorno_selecao_esp(cap,cap.h/2,
                                 foco==FOCO_CABECALHO?(SDL_Color){255,255,255,235}
                                                      :(SDL_Color){255,255,255,150},
                                 foco==FOCO_CABECALHO?3.0f:2.0f);
        }
    }

    for (int k = 0; k < mostrados; ++k) {
        int pos = inicio + k;
        const ItemConsole *item = &itens[visiveis[pos]];
        int selecionado = (pos == sel);
        SDL_Rect slot = { x0 + k * SLOT_W + 4, y0, SLOT_W - 8, SLOT_H };

        int icone_w = selecionado ? ICONE_MAX_W : ICONE_MAX_W - 16;
        int icone_h = selecionado ? ICONE_MAX_H : ICONE_MAX_H - 10;
        SDL_Rect caixa_icone = { slot.x + (slot.w - icone_w) / 2,
                                 slot.y + (slot.h - icone_h) / 2,
                                 icone_w, icone_h };

        if (item->icone) {
            desenhar_encaixado(item->icone, item->icone_w, item->icone_h,
                               caixa_icone, 255);
        } else {
            /* Sem icone: mostra o identificador do console. */
            char sigla[TAM_ID];
            snprintf(sigla, sizeof(sigla), "%s", item->cfg->id);
            for (char *c = sigla; *c; ++c)
                if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 'a' + 'A');
            ui_texto_desenhar_centro(sigla, slot.x + slot.w / 2,
                                     slot.y + (slot.h - ui_texto_altura(2)) / 2, 2,
                                     cor_texto_ui(), cor_sombra_ui());
        }

        if (com_pilula) continue; /* na pilula nao ha legenda */
        /* Nome curto (id em maiusculas) embaixo de cada icone; o selecionado ganha destaque. */
        char rotulo[TAM_ID];
        snprintf(rotulo, sizeof(rotulo), "%s", item->cfg->id);
        for (char *c = rotulo; *c; ++c)
            if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 'a' + 'A');
        int rotulo_y = y0 + SLOT_H + 4;
        int rotulo_largura = ui_texto_largura(rotulo, 2);
        SDL_Rect faixa_rotulo = {slot.x + (slot.w - rotulo_largura) / 2,
                                 rotulo_y, rotulo_largura, ui_texto_altura(2)};
        SDL_Color sombra_rotulo;
        SDL_Color tinta_rotulo = cor_legenda_local(faixa_rotulo, !selecionado,
                                                  &sombra_rotulo);
        ui_texto_desenhar_centro(rotulo, slot.x + slot.w / 2, rotulo_y, 2,
                                 tinta_rotulo, sombra_rotulo);
    }
}

static void desenhar_icone_fallback(int indice,SDL_Rect caixa,SDL_Color cor);

static void desenhar_linha_titulo(int x_area, int vw, int y) {

    if (carousel_total_visiveis() == 0) return;

    char bruto[256], nome[256];
    carousel_nome_jogo_atual(bruto, sizeof(bruto));

    const bool favorito=carousel_jogo_favorito();
    const int espaco_icone=favorito?28:0;
    const int centro=x_area+vw/2+espaco_icone/2;
    int max_texto = vw - 2 * (SETA_TAM + 36) - espaco_icone;
    ui_texto_ajustar(bruto, max_texto, 2, nome, sizeof(nome));
    int titulo_largura = ui_texto_largura(nome, 2);
    SDL_Rect faixa_titulo = { centro - titulo_largura / 2, y - 15,
                              titulo_largura, ui_texto_altura(2) };
    SDL_Color sombra_titulo;
    SDL_Color tinta_titulo = cor_legenda_local(faixa_titulo, 0, &sombra_titulo);
    if(favorito) {
        /* Mesma tinta e sombra do titulo, para seguir a paleta da fonte. */
        const SDL_Rect coracao={faixa_titulo.x-espaco_icone,y-10,24,24};
        if(sombra_titulo.a)
            ui_shapes_icon(renderer,"heart",(SDL_Rect){coracao.x+1,coracao.y+2,coracao.w,coracao.h},sombra_titulo);
        ui_shapes_icon(renderer,"heart",coracao,tinta_titulo);
    }
    ui_texto_desenhar_centro(nome, centro, y - 15, 2,
                             tinta_titulo, sombra_titulo);

    if (carousel_total_visiveis() > 1) {
        int meio = ui_texto_largura(nome, 2) / 2;
        Uint8 alfa = foco == FOCO_CARROSSEL ? 255 : 130;
        SDL_Rect esq = { centro - espaco_icone - meio - 16 - SETA_TAM, y - 10, SETA_TAM, SETA_TAM };
        SDL_Rect dir = { centro + meio + 16, y - 10, SETA_TAM, SETA_TAM };

        desenhar_encaixado(seta_esq, 512, 512, esq, alfa);
        desenhar_encaixado(seta_dir, 512, 512, dir, alfa);
    }
}

/* Fallback vetorial: os PNGs ui/styles/icons podem nao estar versionados.
   O desenho usa SDL2 e respeita os presets de cor sem dependencia externa. */
static void icone_linha(int x1,int y1,int x2,int y2) {
    SDL_RenderDrawLine(renderer,x1,y1,x2,y2);
}
static void desenhar_icone_fallback(int indice,SDL_Rect caixa,SDL_Color cor) {
    int x=caixa.x,y=caixa.y,w=caixa.w,h=caixa.h;
    int l=x+3,r=x+w-4,t=y+3,b=y+h-4,cx=x+w/2,cy=y+h/2;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer,cor.r,cor.g,cor.b,255);
    switch(indice) {
    case LATERAL_CONQUISTAS: {
        SDL_Rect ta={x+7,y+4,w-14,h/2}; SDL_RenderDrawRect(renderer,&ta);
        icone_linha(l,t+3,x+7,t+3); icone_linha(r,t+3,x+w-7,t+3);
        icone_linha(cx,cy,cx,b-3); icone_linha(cx-6,b-2,cx+6,b-2);
        break;
    }
    case LATERAL_CONFIGURACOES: {
        SDL_Rect ex={x+5,y+5,w-10,h-10};
        SDL_Rect in={x+10,y+10,w-20,h-20};
        SDL_RenderDrawRect(renderer,&ex); SDL_RenderDrawRect(renderer,&in);
        icone_linha(cx,t,cx,y+5); icone_linha(cx,b-2,cx,b);
        icone_linha(l,cy,x+5,cy); icone_linha(r-2,cy,r,cy);
        break;
    }
    case LATERAL_FILTROS:
        icone_linha(l,t,r,t); icone_linha(l,t,cx-3,cy+2);
        icone_linha(r,t,cx+3,cy+2); icone_linha(cx-3,cy+2,cx-3,b);
        icone_linha(cx+3,cy+2,cx+3,b); icone_linha(cx-3,b,cx+3,b);
        break;
    case LATERAL_FAVORITOS:
        icone_linha(cx,b,l,cy-2); icone_linha(cx,b,r,cy-2);
        icone_linha(l,cy-2,l+2,t+4); icone_linha(l+2,t+4,cx,t+7);
        icone_linha(cx,t+7,r-2,t+4); icone_linha(r-2,t+4,r,cy-2);
        break;
    case LATERAL_CUSTOMIZACAO:
        icone_linha(l,b,r-3,t+2); icone_linha(l+2,b,cx-5,b);
        icone_linha(r-3,t+2,r,t+7); icone_linha(r,t+7,r-5,t+10);
        icone_linha(cx-7,cy+4,cx-3,cy+8);
        break;
    case LATERAL_SAIR: {
        SDL_Rect porta={x+9,y+5,w-14,h-10}; SDL_RenderDrawRect(renderer,&porta);
        icone_linha(l,cy,cx+3,cy); icone_linha(cx,cy-5,cx+5,cy);
        icone_linha(cx+5,cy,cx,cy+5);
        break;
    }
    }
}

/* Contorno anti-aliased, sem preenchimento. Usa a mesma textura em resolucao
   fisica dos paineis; desenhar ponto a ponto em coordenadas logicas fazia cada
   ponto virar um bloco quando a janela era ampliada. Espessura em px logicos. */
#define ESPESSURA_SIDEBAR 1.8f  /* ~traco dos icones: ~30px/512 * 29px */
static void contorno_selecao_esp(SDL_Rect r,int raio,SDL_Color cor,float esp) {
    if(r.w<=2 || r.h<=2) return;
    if(raio<2) raio=2;
    if(esp<1.0f) esp=1.0f;
    arredondado_traco(r,raio,cor,esp);
}

/* Demais usos (modais/listas) mantem o traco fino de antes. */
static void contorno_selecao(SDL_Rect r,int raio,SDL_Color cor) {
    contorno_selecao_esp(r,raio,cor,1.5f);
}

static void desenhar_sidebar(int vh) {
    const Preset preset=preset_ativo();
    SDL_Rect painel;
    int lista_y=0,h_item=0;
    obter_geometria_sidebar(vh,&painel,&lista_y,&h_item,NULL);
    /* Janela redimensionada ou tela cheia: refazer os icones na nova escala. */
    if(lado_textura_lateral!=(int)lroundf(SIDEBAR_ICON*escala_fisica_ui()))
        carregar_icones_preset();
    /* Vidro opcional: os icones podem flutuar diretamente no wallpaper. */
    SDL_Color vidro = preset==PRESET_LIGHT
        ? (SDL_Color){25,37,73,142}
        : (SDL_Color){221,238,251,148};
    SDL_Color borda = preset==PRESET_LIGHT
        ? (SDL_Color){218,231,255,100}
        : (SDL_Color){255,255,255,153};
    if(sidebar_pilula) {
        arredondado((SDL_Rect){painel.x+2,painel.y+3,painel.w,painel.h},
                    painel.w/2,(SDL_Color){12,23,45,22},0);
        desenhar_capsula(painel,vidro,borda);
    }
    for(int i=0;i<TOTAL_ACOES_LATERAIS;++i) {
        int cy=lista_y+i*h_item+h_item/2;
        SDL_Rect item={painel.x+8,cy-21,painel.w-16,42};
        SDL_Color cor=icone_cor(i);
        if(i==LATERAL_SAIR && sidebar_pilula)
            preencher((SDL_Rect){painel.x+15,cy-h_item/2-4,
                                  painel.w-30,1},
                     preset==PRESET_LIGHT ? (SDL_Color){228,235,255,82}
                                         : (SDL_Color){43,65,92,76});
        if(foco==FOCO_SIDEBAR && item_lateral==i) {
            SDL_Color destaque = preset==PRESET_COLORFUL
                ? (SDL_Color){0xC8,0x46,0x82,240}
                : (SDL_Color){cor.r,cor.g,cor.b,235};
            /* Moldura sem preenchimento para nao escurecer os icones. */
            contorno_selecao_esp(item,16,destaque,ESPESSURA_SIDEBAR);
        }
        /* Compensa levemente as margens transparentes dos PNGs originais:
           trofeu e coracao tem silhouette menor que filtro/configuracoes. */
        int lado=SIDEBAR_ICON;
        if(i==LATERAL_FAVORITOS) lado+=1;
        SDL_Rect icone={painel.x+(painel.w-lado)/2,
                        cy-lado/2,lado,lado};
        if(icones_laterais[i]) {
            int tw=0,th=0;
            SDL_QueryTexture(icones_laterais[i],NULL,NULL,&tw,&th);
            desenhar_encaixado(icones_laterais[i],tw,th,icone,255);
        } else {
            desenhar_icone_fallback(i,icone,cor);
        }
    }
}

static void desenhar_faixa_pausa(int centro,int y) {
    UiOverlayPalette t=ui_overlay_palette();
    SDL_Color sem={0,0,0,0};
    char titulo[200];
    ui_texto_ajustar(titulo_pausado,255,1,titulo,sizeof(titulo));
    const char *retomar=controle_presente?"A":"Enter";
    const char *fechar=controle_presente?"Y":"Delete";
    int nome_w=ui_texto_largura(titulo,1);
    if(nome_w<112) nome_w=112;
    int w=nome_w+155+ui_texto_largura(retomar,1)+ui_texto_largura(fechar,1)
          +ui_texto_largura("Continuar",1)+ui_texto_largura("Fechar",1);
    SDL_Rect faixa={centro-w/2,y,w,54};
    desenhar_capsula(faixa,t.panel,t.border);
    arredondado((SDL_Rect){faixa.x+9,y+9,36,36},18,t.accent,0);
    SDL_Color marca=ui_menu_preset_ativo()==UI_PRESET_LIGHT?t.panel:(SDL_Color){255,255,255,255};
    preencher((SDL_Rect){faixa.x+22,y+19,4,16},marca);
    preencher((SDL_Rect){faixa.x+29,y+19,4,16},marca);
    ui_texto_desenhar(titulo,faixa.x+54,y+7,1,t.text,sem);
    ui_texto_desenhar("Jogo em pausa",faixa.x+54,y+27,1,t.muted,sem);
    int x=faixa.x+64+nome_w;
    preencher((SDL_Rect){x,y+11,1,32},t.border);
    x+=12;
    x+=ui_shapes_keycap(renderer,retomar,x,y+13,t.selected,t.text)+8;
    ui_texto_desenhar("Continuar",x,y+17,1,t.text,sem);
    x+=ui_texto_largura("Continuar",1)+15;
    x+=ui_shapes_keycap(renderer,fechar,x,y+13,t.tile,t.text)+8;
    ui_texto_desenhar("Fechar",x,y+17,1,t.text,sem);
}

static void desenhar_favoritos(int vw,int vh) {
    const SDL_Rect area=area_biblioteca(vw,vh);
    const SDL_Rect coracao={area.x+18,25,30,30};
    if(icones_laterais[LATERAL_FAVORITOS]) {
        SDL_Texture *icone=icones_laterais[LATERAL_FAVORITOS];
        int w=0,h=0;
        SDL_QueryTexture(icone,NULL,NULL,&w,&h);
        desenhar_encaixado(icone,w,h,coracao,255);
    } else desenhar_icone_fallback(LATERAL_FAVORITOS,coracao,icone_cor(LATERAL_FAVORITOS));
    ui_texto_desenhar("Favoritos",coracao.x+coracao.w+10,
                      ui_texto_y_no_meio(coracao.y+coracao.h/2,2),2,
                      cor_texto_ui(),cor_sombra_ui());
    const ConsoleConfig *console=carousel_console_atual();
    if(console) {
        carousel_desenhar_grade_favoritos(area,modo_console);
        desenhar_linha_titulo(area.x,area.w,area.y+area.h+7);
        ui_texto_desenhar_centro(console->nome,area.x+area.w/2,area.y+area.h+28,1,
                                cor_texto_suave_ui(),cor_sombra_ui());
    } else {
        ui_texto_desenhar_centro("Nenhum jogo nos favoritos",area.x+area.w/2,vh/2-20,2,
                                 cor_texto_ui(),cor_sombra_ui());
        ui_texto_desenhar_centro("Durante o jogo, abra o menu rápido para adicioná-lo",
                                area.x+area.w/2,vh/2+21,1,cor_texto_suave_ui(),cor_sombra_ui());
    }
    if(aviso[0] && SDL_GetTicks()<aviso_ate)
        ui_texto_desenhar_centro(aviso,area.x+area.w/2,vh-36,1,cor_texto_ui(),cor_sombra_ui());
}

void ui_menu_desenhar(void) {
    int vw = 800, vh = 600;

    obter_tamanho_ui(&vw, &vh);
    if (vw <= 0) vw = 800;
    if (vh <= 0) vh = 600;

    desenhar_fundo(vw, vh);
    cores_brilho_passo(luminancia_atras_dos_cartuchos(), SDL_GetTicks());
    if(sidebar_visivel) desenhar_sidebar(vh);
    desenhar_relogio(vw);
    if(tela_biblioteca==BIBLIOTECA_FAVORITOS) {
        desenhar_favoritos(vw,vh);
        return;
    }

    /* Nunca recalcular as posicoes do carrossel ao expandir a lateral. */
    int x_area = SIDEBAR_RECOLHIDA;
    int largura_area = vw - SIDEBAR_RECOLHIDA;
    if (largura_area < 1) largura_area = 1;

    if(consoles_cabecalho_visivel)
        desenhar_cabecalho(x_area, largura_area);

    SDL_Rect area=area_biblioteca(vw,vh);
    if (area.h < 0) area.h = 0;

    const FiltrosJogos filtros=carousel_filtros();
    if (total_visiveis > 0) {
        if (carousel_total_visiveis() > 0) {
            desenhar_carousel(area);
        } else {
            char pasta[160];
            const bool sem_resultados=carousel_console_tem_jogos(console_selecionado());
            if(sem_resultados) snprintf(pasta,sizeof(pasta),"Abra o funil para ajustar os filtros");
            else snprintf(pasta,sizeof(pasta),"Coloque as ROMs em %s/",console_selecionado()->pasta_roms);
            ui_texto_desenhar_centro(sem_resultados?"Nenhum jogo com os filtros atuais":"Nenhuma ROM encontrada", x_area + largura_area / 2,
                                     area.y + area.h / 2 - 20, 2,
                                     cor_texto_ui(), cor_sombra_ui());
            ui_texto_desenhar_centro(pasta, x_area + largura_area / 2,
                                     area.y + area.h / 2 + 4, 2,
                                     cor_texto_suave_ui(), cor_sombra_ui());
        }
    } else if(total_itens>0) {
        ui_texto_desenhar_centro("Nenhum sistema visível",x_area+largura_area/2,
                                 area.y+area.h/2-20,2,cor_texto_ui(),cor_sombra_ui());
        ui_texto_desenhar_centro("Abra o funil para selecionar os sistemas",x_area+largura_area/2,
                                 area.y+area.h/2+10,1,cor_texto_ui(),cor_sombra_ui());
    }

    /* O titulo acompanha a geometria do cartucho ativo, nao uma zona independente. */
    int cart_box=(int)(area.h*0.62f);
    int limite=(int)(area.w*0.30f);
    if(cart_box>limite) cart_box=limite;
    if(cart_box>340) cart_box=340;
    if(cart_box<64) cart_box=64;
    int titulo_y=area.y+(int)(area.h*0.47f)+cart_box/2+29;
    if(ui_game_view_get()==GAME_VIEW_CARD) {
        if(ui_card_layout_get()==CARD_LAYOUT_GRID) {
            titulo_y=area.y+area.h+7;
        } else {
            int lado=(int)(area.h*(ui_card_layout_get()==CARD_LAYOUT_5?0.46f:0.52f));
            if(lado>245) lado=245;
            titulo_y=area.y+(int)(area.h*0.47f)+lado/2+34;
        }
    }
    desenhar_linha_titulo(x_area, largura_area, titulo_y);

    if(titulo_pausado[0] && (!aviso[0] || SDL_GetTicks()>=aviso_ate))
        desenhar_faixa_pausa(x_area+largura_area/2,area.y+3);

    if (aviso[0] && SDL_GetTicks() < aviso_ate) {
        UiEstiloJanela estilo=ui_menu_estilo_janela();
        char mensagem[128];
        ui_texto_ajustar(aviso,largura_area-64,1,mensagem,sizeof(mensagem));
        int larg=ui_texto_largura(mensagem,1)+32;
        SDL_Rect faixa={x_area+(largura_area-larg)/2,area.y+4,larg,36};
        desenhar_capsula(faixa,estilo.fundo,estilo.borda);
        ui_texto_desenhar_centro(mensagem,x_area+largura_area/2,
                                 ui_texto_y_no_meio(faixa.y+faixa.h/2,1),1,
                                 estilo.tinta,(SDL_Color){0,0,0,0});
    }

    if (!tela_configuracoes && !tela_aparencia && !ui_cards_editando()) {
        const char *rodape=filtros.favoritos && filtros.com_capa?"Filtros ativos: favoritos e jogos com capa"
            :filtros.favoritos?"Filtro ativo: somente favoritos"
            :filtros.com_capa?"Filtro ativo: somente jogos com capa"
            :sidebar_visivel?"Engrenagem: console e vídeo   |   Em jogo: Tab abre o menu rápido":NULL;
        if(rodape) ui_texto_desenhar_centro(rodape,x_area+largura_area/2,vh-31,1,
                                           cor_texto_ui(),cor_sombra_ui());
    }

    if (ui_cards_editando()) {
        UiCardAjuste ajuste=ui_cards_edicao_atual();
        SDL_Rect painel={x_area+65,vh-90,largura_area-130,79};
        arredondado(painel,16,(SDL_Color){15,22,41,220},0);
        arredondado(painel,16,(SDL_Color){229,240,255,130},1);
        const SDL_Color branco={244,248,255,255};
        const SDL_Color sem_sombra={0,0,0,0};
        char descricao[180];
        snprintf(descricao,sizeof(descricao),
                 "MODO: %s    ZOOM: %d%%    X: %d    Y: %d",
                 ajuste.encaixar?"ENCAIXAR":"PREENCHER",
                 ajuste.zoom_pct,ajuste.desloc_x,ajuste.desloc_y);
        ui_texto_desenhar_centro("AJUSTAR CAPA  |  SETAS: MOVER  +/-: ZOOM  F: MODO  R: RESET",
             x_area+largura_area/2,painel.y+9,1,branco,sem_sombra);
        ui_texto_desenhar_centro(descricao,
             x_area+largura_area/2,painel.y+30,1,branco,sem_sombra);
        ui_texto_desenhar_centro("ENTER: SALVAR     ESC: CANCELAR     (ZOOM EM PREENCHER)",
             x_area+largura_area/2,painel.y+51,1,branco,sem_sombra);
    }

    if(tela_previa_wallpaper) {
        SDL_Rect caixa={vw/2-230,vh/2-155,460,310};
        desenhar_capsula(caixa,(SDL_Color){22,27,43,240},(SDL_Color){255,255,255,120});
        if(preview_textura) {
            int w,h; SDL_QueryTexture(preview_textura,NULL,NULL,&w,&h);
            desenhar_encaixado(preview_textura,w,h,(SDL_Rect){caixa.x+20,caixa.y+25,420,225},255);
        }
        char cabecalho_previa[128];
        const ConsoleConfig *c=console_selecionado();
        snprintf(cabecalho_previa,sizeof(cabecalho_previa),
                 "WALLPAPER: %s",
                 wallpaper_escopo_console && c?c->id:"UNIVERSAL");
        ui_texto_desenhar_centro(cabecalho_previa,vw/2,caixa.y+258,1,
                 (SDL_Color){255,255,255,255},(SDL_Color){0,0,0,0});
        ui_texto_desenhar_centro("ENTER Aplicar   ESC Cancelar",vw/2,caixa.y+284,1,(SDL_Color){220,225,235,255},(SDL_Color){0,0,0,0});
    } else if(cores_ui_ativa()) {
        cores_ui_desenhar(renderer, vw, vh);
    } else if(tela_configuracoes==3) {
        EfeitoLayout g=efeito_layout(vw,vh);
        if(!g.painel.w) return;
        UiEstiloJanela e=ui_menu_estilo_janela();
        SDL_Color sem={0,0,0,0};
        preencher((SDL_Rect){0,0,vw,vh},e.veu);
        arredondado(g.painel,25,e.fundo,0); arredondado(g.painel,25,e.borda,1);
        char titulo[64];
        ui_texto_ajustar("Editor de efeitos",g.painel.w-108,2,titulo,sizeof(titulo));
        SDL_Rect simbolo={g.painel.x+20,g.painel.y+12,34,34};
        arredondado(simbolo,10,e.botao,0);
        if(!ui_shapes_icon(renderer,"settings-sliders",(SDL_Rect){simbolo.x+7,simbolo.y+7,20,20},e.botao_tinta))
            ui_texto_desenhar_centro("=",simbolo.x+17,ui_texto_y_no_meio(simbolo.y+17,1),1,e.botao_tinta,sem);
        ui_texto_desenhar(titulo,g.painel.x+66,ui_texto_y_no_meio(g.painel.y+28,2),2,e.tinta,sem);
        for(int i=0;i<efeito_total();++i) {
            SDL_Rect l=g.linha[i];
            arredondado(l,10,e.campo,0);
            if(i==0) {
                ui_texto_desenhar("Tipo de efeito",l.x+10,ui_texto_y_no_meio(l.y+l.h/2,1),1,e.tinta,sem);
                char nome[48]; snprintf(nome,sizeof(nome),"%s  v",efeito_familias[efeito_familia()]);
                ui_texto_desenhar_centro(nome,l.x+3*l.w/4,ui_texto_y_no_meio(l.y+l.h/2,1),1,e.tinta,sem);
            } else if(efeito_gbc_ativo() && i==1) {
                char nome[64]; snprintf(nome,sizeof(nome),"%s  (%d/%d)",efeito_gbc_nomes[efeito_gbc_variante],efeito_gbc_variante+1,GBC_VARIANTES);
                char ajustado[64];
                ui_texto_ajustar(nome,g.paleta.w>0?g.paleta.w:l.w-2*g.esquerda.w-24,1,ajustado,sizeof(ajustado));
                ui_texto_desenhar_centro(ajustado,l.x+l.w/2,ui_texto_y_no_meio(l.y+l.h/2,1),1,e.tinta,sem);
                arredondado(g.esquerda,8,e.botao,0); arredondado(g.direita,8,e.botao,0);
                ui_texto_desenhar_centro("<",g.esquerda.x+g.esquerda.w/2,ui_texto_y_no_meio(g.esquerda.y+g.esquerda.h/2,1),1,e.botao_tinta,sem);
                ui_texto_desenhar_centro(">",g.direita.x+g.direita.w/2,ui_texto_y_no_meio(g.direita.y+g.direita.h/2,1),1,e.botao_tinta,sem);
            } else if(efeito_lcd() && i==1) {
                static const SDL_Color pal[DMG_VARIANTES][4]={
                    {{213,205,73,255},{162,171,56,255},{88,107,37,255},{38,60,22,255}},
                    {{196,229,139,255},{140,184,93,255},{72,120,68,255},{24,60,37,255}},
                    {{220,229,227,255},{163,178,180,255},{99,115,120,255},{32,41,47,255}},
                    {{108,255,116,255},{45,211,89,255},{15,130,58,255},{5,48,24,255}}
                };
                int k=efeito_modo-SHADER_DMG_ORIGINAL;
                char nome[64]; snprintf(nome,sizeof(nome),"DMG %s  (%d/%d)",efeito_variantes[k],k+1,DMG_VARIANTES);
                char ajustado[64];
                ui_texto_ajustar(nome,g.paleta.w,1,ajustado,sizeof(ajustado));
                int cy=g.paleta.h>0?l.y+(g.paleta.y-l.y)/2:l.y+l.h/2;
                ui_texto_desenhar_centro(ajustado,l.x+l.w/2,ui_texto_y_no_meio(cy,1),1,e.tinta,sem);
                if(g.paleta.w>=16 && g.paleta.h>0) {
                    const int passo_bloco=g.paleta.w/4;
                    for(int j=0;j<4;++j)
                        arredondado((SDL_Rect){g.paleta.x+j*passo_bloco,g.paleta.y,
                                              passo_bloco-5,g.paleta.h},6,pal[k][j],0);
                }
                arredondado(g.esquerda,8,e.botao,0); arredondado(g.direita,8,e.botao,0);
                ui_texto_desenhar_centro("<",g.esquerda.x+g.esquerda.w/2,ui_texto_y_no_meio(g.esquerda.y+g.esquerda.h/2,1),1,e.botao_tinta,sem);
                ui_texto_desenhar_centro(">",g.direita.x+g.direita.w/2,ui_texto_y_no_meio(g.direita.y+g.direita.h/2,1),1,e.botao_tinta,sem);
            } else if(i>=2 && i<2+efeito_nsliders()) {
                const char *nomes_dmg[]={"Ghosting","Grade LCD","Sombras"};
                const char *const *nomes=efeito_gbc_ativo()?efeito_gbc_sliders:nomes_dmg;
                int *campo=efeito_campo(i); int valor=campo?*campo:0;
                SDL_Rect b=g.slider[i-2];
                static const char *const detalhes_dmg[]={
                    "Rastro do movimento","Linhas entre os pixels","Profundidade na tela"
                };
                bool legenda=!efeito_gbc_ativo() && l.h>=52;
                int cy=l.y+l.h/2;
                ui_texto_desenhar(nomes[i-2],l.x+14,ui_texto_y_no_meio(cy-(legenda?10:0),1),1,e.tinta,sem);
                if(legenda)
                    ui_texto_desenhar(detalhes_dmg[i-2],l.x+14,ui_texto_y_no_meio(cy+12,1),1,e.suave,sem);
                if(b.w>0) {
                    arredondado(b,4,e.borda,0);
                    int x=b.x+b.w*valor/100;
                    if(x>b.x) arredondado((SDL_Rect){b.x,b.y,x-b.x,b.h},4,e.destaque,0);
                    arredondado((SDL_Rect){x-6,b.y-3,12,14},6,e.destaque,0);
                }
                char pct[16]; snprintf(pct,sizeof(pct),"%d%%",valor);
                arredondado((SDL_Rect){l.x+l.w-53,cy-13,44,26},9,e.fundo,0);
                ui_texto_desenhar_centro(pct,l.x+l.w-31,ui_texto_y_no_meio(cy,1),1,e.tinta,sem);
            } else {
                int aplicar=i==efeito_idx_aplicar();
                const char *nome=aplicar?"Aplicar":efeito_nsliders()&&i==efeito_idx_restaurar()?"Restaurar variante":"Cancelar";
                if(aplicar) arredondado(l,l.h/2,e.botao,0);
                ui_texto_desenhar_centro(nome,l.x+l.w/2,ui_texto_y_no_meio(l.y+l.h/2,1),1,aplicar?e.botao_tinta:e.tinta,sem);
            }
            if(!efeito_dropdown && !efeito_previa_foco && i==efeito_foco) contorno_selecao(l,10,e.destaque);
        }
        if(g.previa.w) {
            DmgAjustes a=efeito_lcd()?efeito_dmg[efeito_modo-SHADER_DMG_ORIGINAL]:(DmgAjustes){20,62,34};
            GbcAjustes gb=efeito_gbc[efeito_gbc_variante];
            SDL_Color moldura=ui_menu_preset_ativo()==UI_PRESET_LIGHT?e.campo:e.tinta;
            arredondado((SDL_Rect){g.moldura.x-10,g.moldura.y-9,g.moldura.w+20,g.moldura.h+32},22,e.campo,0);
            arredondado(g.moldura,16,moldura,0);
            int centro=g.previa.x+g.previa.w/2;
            int faixa=(g.previa.w-100)/2;
            preencher((SDL_Rect){g.previa.x,g.previa.y-11,faixa,2},e.destaque);
            preencher((SDL_Rect){centro+50,g.previa.y-11,faixa,2},e.suave);
            ui_texto_desenhar_centro("FOFITA LCD",centro,g.previa.y-20,1,
                ui_menu_preset_ativo()==UI_PRESET_LIGHT?e.tinta:e.fundo,sem);
            int ok=previa_cena_desenhar(renderer,g.previa,efeito_modo,a,gb,efeito_previa_foco);
            if(g.teste.w) {
                arredondado(g.teste,9,previa_cena_teste_ativa()?e.destaque:e.campo,0);
                ui_texto_desenhar_centro(previa_cena_teste_ativa()?"Cena: Teste":"Cena: Fazenda",g.teste.x+g.teste.w/2,ui_texto_y_no_meio(g.teste.y+g.teste.h/2,1),1,previa_cena_teste_ativa()?e.botao_tinta:e.tinta,sem);
            }
            if(efeito_previa_foco) contorno_selecao(g.moldura,16,e.destaque);
            ui_texto_desenhar_centro(ok?(efeito_previa_foco?"Setas  X: pular  T: cena  Esc: sair":"Clique ou Tab para jogar"):"Previa sem efeito (falha)",g.previa.x+g.previa.w/2,g.moldura.y+g.moldura.h+6,1,e.suave,sem);
        } else {
            efeito_previa_foco=0;
        }
        if(efeito_dropdown) {
            for(int i=0;i<3;++i) {
                SDL_Rect l=g.popup[i];
                arredondado(l,6,e.fundo,0); arredondado(l,6,e.borda,1);
                ui_texto_desenhar_centro(efeito_familias[i],l.x+l.w/2,ui_texto_y_no_meio(l.y+l.h/2,1),1,e.tinta,sem);
                if(i==efeito_escolha) contorno_selecao(l,6,e.destaque);
            }
        }
        char rodape[128];
        ui_texto_ajustar("Setas: navegar / ajustar   Enter: confirmar   Esc: cancelar",
                         (g.previa.w?g.painel.w*2/3-52:g.painel.w-48),1,rodape,sizeof(rodape));
        ui_texto_desenhar_centro(rodape,g.painel.x+(g.previa.w?g.painel.w/3-16:g.painel.w/2),
            ui_texto_y_no_meio(g.painel.y+g.painel.h-23,1),1,e.suave,sem);
    } else if(menu_modal_atual()!=MODAL_NENHUM) {
        const MenuModal modal=menu_modal_atual();
        const int n=menu_modal_quantidade(modal);
        const UiEstiloJanela estilo=ui_menu_estilo_janela();
        SDL_Color tinta=estilo.tinta;
        SDL_Color fundo=estilo.fundo;
        SDL_Color borda=estilo.borda;
        int altura_linha=0;
        SDL_Rect painel=menu_modal_geometria(modal,vw,vh,&altura_linha);
        preencher((SDL_Rect){0,0,vw,vh},estilo.veu);
        arredondado((SDL_Rect){painel.x+3,painel.y+5,painel.w,painel.h},25,
                    (SDL_Color){10,24,46,35},0);
        arredondado(painel,25,fundo,0);
        arredondado(painel,25,borda,1);
        const char *cabecalho=modal==MODAL_CONTROLES?"CONTROLES":modal==MODAL_BARRA_LATERAL?"BARRA LATERAL":
                              modal==MODAL_CONSOLES?"CARROSSEL DE CONSOLES":
                              modal==MODAL_JOGOS?"VISUALIZACAO DOS JOGOS":
                              modal==MODAL_WALLPAPERS?"WALLPAPERS":
                              modal==MODAL_CUSTOMIZACAO?"CUSTOMIZAÇÃO":
                              (tela_configuracoes==3?"EDITOR DE EFEITOS":"CONFIGURAÇÕES");
        if(modal==MODAL_BIBLIOTECA)
            cabecalho="FILTRAR BIBLIOTECA";
        char titulo_console[160];
        const ConsoleConfig *c_titulo=modal==MODAL_CONTROLES?console_controles:console_selecionado();
        if(c_titulo && (modal==MODAL_CONTROLES || modal==MODAL_JOGOS ||
                       (modal==MODAL_CONFIG && tela_configuracoes==4))) {
            const char *prefixo=modal==MODAL_CONTROLES?"Controles":
                modal==MODAL_JOGOS?"Visualização":"Configuração do console";
            char titulo[160];
            snprintf(titulo,sizeof(titulo),"%s | %s",prefixo,c_titulo->nome);
            ui_texto_ajustar(titulo,painel.w-40,2,titulo_console,sizeof(titulo_console));
            cabecalho=titulo_console;
        }
        ui_texto_desenhar(cabecalho,painel.x+20,painel.y+17,2,tinta,
                          (SDL_Color){0,0,0,0});
        if(modal==MODAL_BIBLIOTECA && total_sistemas_biblioteca>0) {
            ui_texto_desenhar("Sistema",painel.x+42,painel.y+48,1,estilo.suave,(SDL_Color){0});
            ui_texto_desenhar("ROMs",painel.x+painel.w-72,painel.y+48,1,estilo.suave,(SDL_Color){0});
        }
        for(int i=0;i<n;++i) {
            char nome[180]={0};
            int selecionado=0;
            bool tem_caixa=false, marcado=false;
            size_t numero_roms=0;
            switch(modal) {
            case MODAL_BIBLIOTECA: {
                selecionado=opcao_biblioteca==i;
                const int acao=i-total_sistemas_biblioteca;
                const char *rotulo="Voltar";
                if(acao<0) {
                    const int j=sistemas_biblioteca[i];
                    marcado=!sistema_excluido[j];
                    tem_caixa=true;
                    numero_roms=quantidade_roms[j];
                    rotulo=itens[j].cfg->nome;
                } else if(acao==0 || acao==1) {
                    marcado=acao==0?filtros.com_capa:filtros.favoritos;
                    tem_caixa=true;
                    rotulo=acao==0?"Somente jogos com capa":"Somente favoritos";
                } else if(acao==2) {
                    rotulo=algum_sistema_excluido()?"Marcar todos os sistemas":"Desmarcar todos os sistemas";
                }
                snprintf(nome,sizeof(nome),"%s",rotulo);
                break;
            }
            case MODAL_BARRA_LATERAL:
                selecionado=opcao_estilo_lateral==i;
                switch(i) {
                case 0:
                    snprintf(nome,sizeof(nome),"Icones padrao: %s (%s)",
                             contraste_automatico?"Automatico":"Manual",
                             nomes_presets[preset_ativo()]);
                    break;
                case 1:
                    snprintf(nome,sizeof(nome),"Preset manual: %s%s",
                             nomes_presets[manual_preset],
                             contraste_automatico?" (inativo)":"");
                    break;
                case 2:
                    snprintf(nome,sizeof(nome),"Pacote de icones: %s",
                             pacote_usuario_selecionado[0]?
                             pacote_usuario_selecionado:"Padrao");
                    break;
                case 3:
                    snprintf(nome,sizeof(nome),"Fundo lateral: %s",
                             sidebar_pilula?"Pilula":"Somente icones");
                    break;
                case 4:
                    snprintf(nome,sizeof(nome),"Atualizar pacotes");
                    break;
                default: snprintf(nome,sizeof(nome),"Voltar"); break;
                }
                break;
            case MODAL_CONSOLES:
                selecionado=opcao_estilo_consoles==i;
                switch(i) {
                case 0:
                    snprintf(nome,sizeof(nome),"Pacote de icones: %s",
                             pacote_consoles[0]?pacote_consoles:"Padrao");
                    break;
                case 1:
                    snprintf(nome,sizeof(nome),"Consoles no topo: %s",
                             consoles_cabecalho_visivel?"Mostrar":"Ocultar");
                    break;
                case 2:
                    snprintf(nome,sizeof(nome),"Fundo do carrossel: %s",
                             consoles_pilula?"Pilula":"Somente icones");
                    break;
                case 3:
                    snprintf(nome,sizeof(nome),"Atualizar pacotes");
                    break;
                default: snprintf(nome,sizeof(nome),"Voltar"); break;
                }
                break;
            case MODAL_JOGOS:
                selecionado=opcao_visualizacao==i;
                switch(i) {
                case 0:
                    snprintf(nome,sizeof(nome),"Exibicao: %s",
                             ui_game_view_get()==GAME_VIEW_CARD?"Cards":"Cartuchos");
                    break;
                case 1:
                    snprintf(nome,sizeof(nome),"3 cards por carrossel%s",
                             ui_card_layout_get()==CARD_LAYOUT_3?"  (selecionado)":"");
                    break;
                case 2:
                    snprintf(nome,sizeof(nome),"5 cards por carrossel%s",
                             ui_card_layout_get()==CARD_LAYOUT_5?"  (selecionado)":"");
                    break;
                case 3:
                    snprintf(nome,sizeof(nome),"Visualizacao em grade%s",
                             ui_card_layout_get()==CARD_LAYOUT_GRID?"  (selecionado)":"");
                    break;
                case 4: snprintf(nome,sizeof(nome),"Recarregar capas digitais"); break;
                default: snprintf(nome,sizeof(nome),"Voltar"); break;
                }
                break;
            case MODAL_WALLPAPERS: {
                selecionado=opcao_wallpapers==i;
                const ConsoleConfig *c=console_selecionado();
                switch(i) {
                case 0:
                    if(wallpaper_escopo_console && c)
                        snprintf(nome,sizeof(nome),
                                 "Aplicar somente em: %s",c->nome);
                    else snprintf(nome,sizeof(nome),
                                  "Aplicar para: Todos os consoles");
                    break;
                case 1:
                    snprintf(nome,sizeof(nome),
                             "Escolher wallpaper (PNG / JPG / GIF)");
                    break;
                case 2:
                    snprintf(nome,sizeof(nome),"%s",
                        wallpaper_escopo_console && c
                        ? "Usar wallpaper universal neste console"
                        : "Restaurar wallpaper universal padrao");
                    break;
                case 3:
                    snprintf(nome,sizeof(nome),"GIFs animados: %s",
                             wallpapers_animados?"Ligados":"Desligados");
                    break;
                default: snprintf(nome,sizeof(nome),"Voltar");
                }
                break;
            }
            case MODAL_CUSTOMIZACAO:
                selecionado=opcao_aparencia==i;
                switch(i) {
                case 0: snprintf(nome,sizeof(nome),"Barra lateral"); break;
                case 1: snprintf(nome,sizeof(nome),"Carrossel de consoles"); break;
                case 2: snprintf(nome,sizeof(nome),"Visualizacao dos jogos"); break;
                case 3:
                    snprintf(nome,sizeof(nome),"Cor dos titulos: %s",
                             nomes_modos_texto[modo_texto]);
                    break;
                case 4: snprintf(nome,sizeof(nome),"Wallpapers"); break;
                case 5: snprintf(nome,sizeof(nome),"Cor do cartucho"); break;
                default: snprintf(nome,sizeof(nome),"Voltar"); break;
                }
                break;
            case MODAL_CONTROLES: {
                selecionado=opcao_controles==i;
        static const char *const labels[INPUT_BIND_COUNT]={
            "Cima", "Baixo", "Esquerda", "Direita", "Botao A", "Botao B",
            "Start", "Select", "Botao X", "Botao Y", "Botao L", "Botao R"
        };
                if(i<INPUT_BIND_COUNT) {
                    if(capturando_controle && i==opcao_controles) {
                        snprintf(nome,sizeof(nome),"%s: Pressione %s...",
                                 labels[i],dispositivo_controles?"um botao":"uma tecla");
                    } else {
                        const char *keyname=dispositivo_controles
                            ? SDL_GameControllerGetStringForButton(
                                  input_bindings_gamepad((InputBindAction)i))
                            : SDL_GetScancodeName(
                                  input_bindings_keyboard((InputBindAction)i));
                        snprintf(nome,sizeof(nome),"%s: %s",
                                 labels[i],keyname?keyname:"?");
                    }
                } else if(i==INPUT_BIND_COUNT)
                    snprintf(nome,sizeof(nome),"Dispositivo: %s",
                             dispositivo_controles?"Controle":"Teclado");
                else if(i==INPUT_BIND_COUNT+1)
                    snprintf(nome,sizeof(nome),"Restaurar botoes padrao");
                else snprintf(nome,sizeof(nome),"Voltar");
                break;
            }
            case MODAL_CONFIG:
                selecionado=opcao_configuracoes==i;
                if(tela_configuracoes==2) {
                    switch(i) {
                    case 0: snprintf(nome,sizeof(nome),"Proporcao: %s",video_proporcao==VIDEO_PROP_CONVENCIONAL?"Widescreen":"Original do console"); break;
                    case 1: snprintf(nome,sizeof(nome),"Editor de efeitos: %s%s",shader_temporal(video_shader)?"LCD":video_shader==SHADER_GBC_LCD?"LCD GBC":"Nenhum",shader_falhou()?" - falhou":""); break;
                    case 2: snprintf(nome,sizeof(nome),"Restaurar padroes"); break;
                    default: snprintf(nome,sizeof(nome),"Voltar"); break;
                    }
                } else if(tela_configuracoes==4)
                    snprintf(nome,sizeof(nome),"%s",i==0?"Remapear controles":"Voltar");
                else if(i==0)
                    snprintf(nome,sizeof(nome),"Ocultar consoles sem ROMs: %s",ocultar_sem_roms?"Sim":"Não");
                else snprintf(nome,sizeof(nome),"%s",i==1?"Configurações de vídeo":i==2?"Configuração do console":"Voltar");
                break;
            default: break;
            }
            SDL_Rect linha={painel.x+11,painel.y+(modal==MODAL_BIBLIOTECA?76:59)+i*altura_linha,
                            painel.w-22,altura_linha-6};
            if(selecionado) {
                contorno_selecao(linha,14,estilo.destaque);
            }
            int texto_x=linha.x+11;
            int reserva=0;
            if(tem_caixa) {
                SDL_Rect caixa={texto_x,linha.y+(linha.h-16)/2,16,16};
                arredondado(caixa,4,marcado?estilo.destaque:estilo.suave,marcado?0:1);
                if(marcado) {
                    SDL_SetRenderDrawColor(renderer,fundo.r,fundo.g,fundo.b,255);
                    SDL_RenderDrawLine(renderer,caixa.x+3,caixa.y+8,caixa.x+6,caixa.y+11);
                    SDL_RenderDrawLine(renderer,caixa.x+6,caixa.y+11,caixa.x+13,caixa.y+4);
                }
                texto_x+=25;
            }
            if(modal==MODAL_BIBLIOTECA && i<total_sistemas_biblioteca) {
                char numero[24];
                snprintf(numero,sizeof(numero),"%zu",numero_roms);
                reserva=68;
                ui_texto_desenhar(numero,linha.x+linha.w-13-ui_texto_largura(numero,1),
                                  ui_texto_y_no_meio(linha.y+linha.h/2,1),1,estilo.suave,(SDL_Color){0});
            }
            char nome_ajustado[180];
            ui_texto_ajustar(nome,linha.w-(texto_x-linha.x)-11-reserva,1,
                             nome_ajustado,sizeof(nome_ajustado));
            ui_texto_desenhar(nome_ajustado,texto_x,
                              ui_texto_y_no_meio(linha.y+linha.h/2,1),1,
                              tinta,(SDL_Color){0,0,0,0});
        }
    }
}
