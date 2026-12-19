#include "cartridge_color_ui.h"
#include "cartridge_visual.h"
#include "ui_carousel.h"
#include "ui_menu.h"
#include "ui_text.h"
#include "video_audio.h"
#include <math.h>
#include <stdio.h>

/* Layout em 1280x720 logicos. */
#define PAINEL_X 100
#define PAINEL_Y 40
#define PAINEL_W 1080
#define PAINEL_H 640
#define PREVIA_X (PAINEL_X + 24)
#define PREVIA_Y (PAINEL_Y + 70)
#define PREVIA_W 360
#define PREVIA_H 470
#define CONTEUDO_X (PAINEL_X + 412)

#define GRADE_COLUNAS 7
#define CELULA_W 92
#define CELULA_H 76
#define GRADE_Y (PAINEL_Y + 78)
#define BOTOES_Y (PAINEL_Y + PAINEL_H - 66)

#define RODA_CX (CONTEUDO_X + 160)
#define RODA_CY (PAINEL_Y + 270)
#define RODA_RAIO 128
#define VALOR_X (CONTEUDO_X + 320)
#define VALOR_W 26
#define SELETOR_X (CONTEUDO_X + 122)
#define SELETOR_W 400
#define LINHA_BARRA_Y (PAINEL_Y + 170)
#define LINHA_BARRA_H 42
#define TRILHO_X (CONTEUDO_X + 160)
#define TRILHO_W 380

/* Itens do editor. Cada modo usa somente parte deles. */
enum { L_EDITOR, L_RODA, L_MATIZ, L_SATURACAO, L_BRILHO, L_VERMELHO, L_VERDE,
       L_AZUL, L_MATERIAL, L_SALVAR, L_CANCELAR, L_TOTAL };
enum { ARRASTE_NADA, ARRASTE_RODA, ARRASTE_VALOR, ARRASTE_LINHA };

static int ativa = 0, editando = 0;
static int movendo_roda = 0;     /* setas movem o ponto dentro da roda */
static const ConsoleConfig *console = NULL;
static int cursor = 0;
static int confirmar_apagar = -1;
static char mensagem[128] = "";

static float ed_h, ed_s, ed_v;
static Uint8 ed_r, ed_g, ed_b;
static MaterialCartucho ed_material = MAT_PLASTICO;
static int ed_indice = -1;       /* -1: cor nova */
static int ed_linha = L_RODA;
static int arraste = ARRASTE_NADA, arraste_linha = 0;

static CartuchoCamadas camadas;
static CartuchoVisual previa;
static int previa_aberta = 0;
static Uint8 molde_r = 128, molde_g = 128, molde_b = 128; /* cor real do molde */
static Uint32 previa_atualizada = 0;
static SDL_Texture *roda = NULL;
static int roda_lado = 0;

static UiEstiloJanela estilo;    /* atualizado a cada quadro */
static const SDL_Color SEM_SOMBRA = {0, 0, 0, 0};

static const char *rom_atual(void) { return obter_caminho_jogo_atual(); }

/* Sistemas sem verso/placa so aceitam plastico e metalico. */
static int material_permitido(MaterialCartucho m) {
    return cores_material_permitido(console, m);
}
static MaterialCartucho material_seguinte(MaterialCartucho atual, int passo) {
    if (atual < MAT_PLASTICO || atual > MAT_METALICO) atual = MAT_PLASTICO;
    for (int tentativa = 0; tentativa < 4; ++tentativa) {
        int m = (int)atual - MAT_PLASTICO;
        atual = (MaterialCartucho)(MAT_PLASTICO + (m + (passo > 0 ? 1 : 3)) % 4);
        if (material_permitido(atual)) return atual;
    }
    return MAT_PLASTICO;
}

static void fechar_previa(void) {
    cartucho_visual_liberar(&previa);
    if (previa_aberta) cartucho_camadas_fechar(&camadas);
    previa_aberta = 0;
}

/* Recarrega as camadas somente quando o console muda. */
static void atualizar_console(void) {
    const ConsoleConfig *novo = carousel_console_atual();
    if (novo == console) return;
    fechar_previa();
    console = novo;
    previa_aberta = console && cartucho_camadas_abrir(&camadas, console);
    molde_r = molde_g = molde_b = 128;
    if (previa_aberta)
        cores_cor_do_molde(camadas.molde, console, &molde_r, &molde_g, &molde_b);
    previa_atualizada = 0;
}

static int indice_aplicado(void) {
    int i = cores_indice(cores_do_jogo(rom_atual())->id);
    return i < 0 ? 0 : i;
}

static int tem_mais(void) {
    return cores_total() - cores_total_fixas() < CORES_MAX_PERSONALIZADAS;
}
/* Cores de materiais que o cartucho nao mostra (translucido, glitter e brilho
   no escuro em moldes so com a frente) ficam ocultas: nao ocupam celula nem
   entram na navegacao. "cursor" continua sendo o indice da cor; so a grade
   trabalha com celulas. */
static int cor_visivel(int idx) {
    return cores_material_permitido(console, cores_obter(idx)->material);
}
static int total_visiveis(void) {
    int n = 0;
    for (int i = 0; i < cores_total(); ++i) n += cor_visivel(i);
    return n;
}
static int total_celulas(void) { return total_visiveis() + tem_mais(); }
/* Celula -> indice da cor (a ultima celula, "+", vale cores_total()). */
static int cor_da_celula(int cel) {
    for (int i = 0, v = 0; i < cores_total(); ++i)
        if (cor_visivel(i) && v++ == cel) return i;
    return cores_total();
}
/* Indice da cor -> celula (cor oculta cai na primeira celula, "Original"). */
static int celula_da_cor(int idx) {
    if (idx >= cores_total()) return total_visiveis();
    int v = 0;
    for (int i = 0; i < idx; ++i) v += cor_visivel(i);
    return cor_visivel(idx) ? v : 0;
}
/* Cor aplicada ao cartucho, ou Original se ela estiver oculta neste molde. */
static int cursor_inicial(void) {
    const int i = indice_aplicado();
    return cor_visivel(i) ? i : 0;
}
static int cursor_no_mais(void) { return tem_mais() && cursor == cores_total(); }
static int cursor_do_usuario(void) {
    return cursor >= cores_total_fixas() && cursor < cores_total();
}

int cores_ui_abrir(void) {
    if (!rom_atual()) return 0;
    ativa = 1;
    editando = movendo_roda = 0;
    arraste = ARRASTE_NADA;
    confirmar_apagar = -1;
    mensagem[0] = '\0';
    console = NULL;
    atualizar_console();
    cursor = cursor_inicial();
    return 1;
}

int cores_ui_ativa(void) { return ativa; }

void cores_ui_liberar(void) {
    fechar_previa();
    console = NULL;
    if (roda) SDL_DestroyTexture(roda);
    roda = NULL;
    roda_lado = 0;
    ativa = editando = movendo_roda = 0;
    arraste = ARRASTE_NADA;
}

static void gravar(const char *sucesso) {
    if (cores_salvar(CORES_ARQUIVO))
        snprintf(mensagem, sizeof(mensagem), "%s", sucesso);
    else
        snprintf(mensagem, sizeof(mensagem), "Não foi possível salvar %s",
                 CORES_ARQUIVO);
}

/* Anda no mesmo carrossel que esta atras da janela. */
static void mudar_cartucho(int direcao) {
    if (carousel_total_visiveis() < 2) return;
    if (direcao < 0) mover_carousel_esquerda();
    else mover_carousel_direita();
    atualizar_console();
    cursor = cursor_inicial();
    confirmar_apagar = -1;
    mensagem[0] = '\0';
    ui_som_tocar(UI_SOM_NAVEGACAO);
}

/* ---------- editor ---------- */

static void de_hsv(void) { cores_hsv_para_rgb(ed_h, ed_s, ed_v, &ed_r, &ed_g, &ed_b); }
static void de_rgb(void) {
    float h, s, v;
    cores_rgb_para_hsv(ed_r, ed_g, ed_b, &h, &s, &v);
    if (s > 0 && v > 0) ed_h = h;   /* cinza nao apaga o matiz escolhido */
    if (v > 0) ed_s = s;
    ed_v = v;
}

static void abrir_editor(int indice) {
    /* Cor nova: parte da cor do cartucho em questao (a aplicada, ou a do
       proprio molde quando esta no Original). */
    const CorCartucho *c = indice >= 0 ? cores_obter(indice)
                                       : cores_do_jogo(rom_atual());
    ed_indice = indice;
    if (indice < 0 && c->material == MAT_ORIGINAL) {
        ed_r = molde_r; ed_g = molde_g; ed_b = molde_b;
    } else {
        ed_r = c->r; ed_g = c->g; ed_b = c->b;
    }
    ed_material = (c->material >= MAT_PLASTICO && c->material <= MAT_METALICO)
                  ? c->material : c->material == MAT_BRILHO_ESCURO
                  ? MAT_TRANSLUCIDO : MAT_PLASTICO;
    if (!material_permitido(ed_material)) ed_material = MAT_PLASTICO;
    ed_h = 0; ed_s = 0; ed_v = 0;
    de_rgb();
    ed_linha = cores_editor() == EDITOR_BARRAS ? L_MATIZ : L_RODA;
    movendo_roda = 0;
    editando = 1;
    confirmar_apagar = -1;
    mensagem[0] = '\0';
}

static void salvar_edicao(void) {
    if (!material_permitido(ed_material)) {
        snprintf(mensagem, sizeof(mensagem),
                 "Este sistema so aceita plastico e metalico");
        return;
    }
    int i = ed_indice >= 0
            ? cores_atualizar(ed_indice, ed_r, ed_g, ed_b, ed_material)
            : cores_adicionar(ed_r, ed_g, ed_b, ed_material);
    editando = movendo_roda = 0;
    arraste = ARRASTE_NADA;
    if (i < 0) {
        snprintf(mensagem, sizeof(mensagem), "Não foi possível guardar a cor");
        return;
    }
    cursor = i;
    cores_definir_jogo(rom_atual(), cores_obter(i)->id);
    gravar("Cor salva e aplicada neste cartucho");
    ui_som_tocar(UI_SOM_TROCA);
}

static void cancelar_edicao(void) {
    editando = movendo_roda = 0;
    arraste = ARRASTE_NADA;
}

/* Itens do editor atual, na ordem de navegacao. */
static int itens_editor(int *saida) {
    static const int roda_[] = {L_EDITOR, L_RODA, L_BRILHO, L_MATERIAL,
                                L_SALVAR, L_CANCELAR};
    static const int barras[] = {L_EDITOR, L_MATIZ, L_SATURACAO, L_BRILHO,
        L_VERMELHO, L_VERDE, L_AZUL, L_MATERIAL, L_SALVAR, L_CANCELAR};
    const int usa_barras = cores_editor() == EDITOR_BARRAS;
    const int n = usa_barras ? 10 : 6;
    for (int i = 0; i < n; ++i) saida[i] = usa_barras ? barras[i] : roda_[i];
    return n;
}

static void navegar_editor(int direcao) {
    int itens[L_TOTAL];
    const int n = itens_editor(itens);
    int atual = 0;
    for (int i = 0; i < n; ++i)
        if (itens[i] == ed_linha) atual = i;
    ed_linha = itens[(atual + n + direcao) % n];
    ui_som_tocar(UI_SOM_NAVEGACAO);
}

static void alternar_editor(void) {
    cores_definir_editor(cores_editor() == EDITOR_RODA ? EDITOR_BARRAS
                                                       : EDITOR_RODA);
    arraste = ARRASTE_NADA;
    movendo_roda = 0;
    ed_linha = L_EDITOR;
    mensagem[0] = '\0';
    if (!cores_salvar(CORES_ARQUIVO))
        snprintf(mensagem, sizeof(mensagem), "Não foi possível salvar %s",
                 CORES_ARQUIVO);
    ui_som_tocar(UI_SOM_TROCA);
}

/* Move o ponto da roda com teclado ou controle. */
static void mover_na_roda(float dx, float dy) {
    float ang = ed_h * 3.14159265f / 180.0f;
    float x = cosf(ang) * ed_s + dx, y = sinf(ang) * ed_s + dy;
    float d = sqrtf(x * x + y * y);
    if (d > 0.005f) {
        float h = atan2f(y, x) * 180.0f / 3.14159265f;
        ed_h = h < 0 ? h + 360 : h;
    }
    ed_s = fminf(1, d);
    if (ed_v < 0.08f) ed_v = 1.0f;
    de_hsv();
}

static void ajustar(int linha, int passo) {
    switch (linha) {
    case L_EDITOR: alternar_editor(); break;
    case L_RODA: /* gira o matiz sem entrar no modo livre */
    case L_MATIZ:
        ed_h = fmodf(ed_h + passo * 4.0f + 360.0f, 360.0f); de_hsv(); break;
    case L_SATURACAO:
        ed_s = fminf(1, fmaxf(0, ed_s + passo * 0.02f)); de_hsv(); break;
    case L_BRILHO:
        ed_v = fminf(1, fmaxf(0, ed_v + passo * 0.02f)); de_hsv(); break;
    case L_VERMELHO: case L_VERDE: case L_AZUL: {
        Uint8 *p = linha == L_VERMELHO ? &ed_r : linha == L_VERDE ? &ed_g : &ed_b;
        int v = *p + passo * 3;
        *p = (Uint8)(v < 0 ? 0 : v > 255 ? 255 : v);
        de_rgb();
        break;
    }
    case L_MATERIAL:
        ed_material = material_seguinte(ed_material, passo);
        ui_som_tocar(UI_SOM_TROCA);
        break;
    default: break;
    }
}

/* Valor de 0 a 1 de uma barra. */
static void definir_barra(int linha, float f) {
    f = fminf(1, fmaxf(0, f));
    Uint8 byte = (Uint8)lroundf(f * 255);
    switch (linha) {
    case L_MATIZ: ed_h = f * 359.0f; de_hsv(); break;
    case L_SATURACAO: ed_s = f; de_hsv(); break;
    case L_BRILHO: ed_v = f; de_hsv(); break;
    case L_VERMELHO: ed_r = byte; de_rgb(); break;
    case L_VERDE: ed_g = byte; de_rgb(); break;
    case L_AZUL: ed_b = byte; de_rgb(); break;
    default: break;
    }
}

static void definir_roda(int x, int y) {
    float dx = (float)(x - RODA_CX), dy = (float)(y - RODA_CY);
    float h = atan2f(dy, dx) * 180.0f / 3.14159265f;
    ed_h = h < 0 ? h + 360 : h;
    ed_s = fminf(1, sqrtf(dx * dx + dy * dy) / RODA_RAIO);
    /* Com brilho quase zero a roda nao teria efeito visivel. */
    if (ed_v < 0.08f) ed_v = 1.0f;
    de_hsv();
}

/* ---------- entrada ---------- */

static void usar_cursor(void) {
    if (cursor_no_mais()) { abrir_editor(-1); return; }
    if (!material_permitido(cores_obter(cursor)->material)) {
        snprintf(mensagem, sizeof(mensagem),
                 "Material indisponivel neste cartucho");
        ui_som_tocar(UI_SOM_NAVEGACAO);
        return;
    }
    cores_definir_jogo(rom_atual(), cores_obter(cursor)->id);
    gravar("Cor aplicada neste cartucho");
    ui_som_tocar(UI_SOM_TROCA);
}

/* Editar e apagar existem somente para cores criadas pelo usuario. */
static void editar_cursor(void) {
    if (cursor_do_usuario()) abrir_editor(cursor);
}

static void apagar_cursor(void) {
    if (!cursor_do_usuario()) return;
    if (confirmar_apagar != cursor) {
        confirmar_apagar = cursor;
        snprintf(mensagem, sizeof(mensagem), "Repita Apagar para confirmar");
        return;
    }
    confirmar_apagar = -1;
    cores_remover(cursor);
    gravar("Cor apagada");
    if (cursor > cores_total() - 1 + tem_mais())
        cursor = cores_total() - 1 + tem_mais();
    while (cursor < cores_total() && !cor_visivel(cursor)) --cursor;
}

static void tecla_editor(SDL_Keycode t, int confirma) {
    if (movendo_roda) {
        if (t == SDLK_ESCAPE || confirma) {
            movendo_roda = 0;
            ui_som_tocar(UI_SOM_TROCA);
        } else if (t == SDLK_LEFT) mover_na_roda(-0.05f, 0);
        else if (t == SDLK_RIGHT) mover_na_roda(0.05f, 0);
        else if (t == SDLK_UP) mover_na_roda(0, -0.05f);
        else if (t == SDLK_DOWN) mover_na_roda(0, 0.05f);
        return;
    }
    if (t == SDLK_ESCAPE) cancelar_edicao();
    else if (t == SDLK_UP) navegar_editor(-1);
    else if (t == SDLK_DOWN) navegar_editor(1);
    else if (t == SDLK_LEFT || t == SDLK_RIGHT) {
        if (ed_linha == L_SALVAR || ed_linha == L_CANCELAR) {
            ed_linha = ed_linha == L_SALVAR ? L_CANCELAR : L_SALVAR;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else ajustar(ed_linha, t == SDLK_RIGHT ? 1 : -1);
    } else if (confirma) {
        if (ed_linha == L_CANCELAR) cancelar_edicao();
        else if (ed_linha == L_SALVAR) salvar_edicao();
        else if (ed_linha == L_EDITOR || ed_linha == L_MATERIAL)
            ajustar(ed_linha, 1);
        else if (ed_linha == L_RODA) {
            movendo_roda = 1;
            ui_som_tocar(UI_SOM_TROCA);
        } else ed_linha = L_SALVAR;
    }
}

void cores_ui_tecla(SDL_Keycode t) {
    if (!ativa) return;
    const int confirma = t == SDLK_RETURN || t == SDLK_KP_ENTER || t == SDLK_x;
    if (editando) { tecla_editor(t, confirma); return; }
    const int n = total_celulas();
    const int cel = celula_da_cor(cursor);
    int novo = cel;
    if (t == SDLK_ESCAPE) { cores_ui_liberar(); return; }
    else if (t == SDLK_LEFT) novo = (cel + n - 1) % n;
    else if (t == SDLK_RIGHT) novo = (cel + 1) % n;
    else if (t == SDLK_UP && cel >= GRADE_COLUNAS) novo = cel - GRADE_COLUNAS;
    else if (t == SDLK_DOWN && cel / GRADE_COLUNAS < (n - 1) / GRADE_COLUNAS)
        novo = cel + GRADE_COLUNAS < n ? cel + GRADE_COLUNAS : n - 1;
    else if (t == SDLK_MINUS || t == SDLK_KP_MINUS) mudar_cartucho(-1);
    else if (t == SDLK_EQUALS || t == SDLK_PLUS || t == SDLK_KP_PLUS)
        mudar_cartucho(1);
    else if (confirma) usar_cursor();
    else if (t == SDLK_e) editar_cursor();
    /* no controle, o botao X envia 'f' */
    else if (t == SDLK_f || t == SDLK_DELETE) apagar_cursor();
    if (novo != cel) {
        cursor = cor_da_celula(novo);
        confirmar_apagar = -1;
        mensagem[0] = '\0';
        ui_som_tocar(UI_SOM_NAVEGACAO);
    }
}

static int dentro(int x, int y, SDL_Rect r) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

static SDL_Rect celula(int i) {
    return (SDL_Rect){CONTEUDO_X + (i % GRADE_COLUNAS) * CELULA_W,
                      GRADE_Y + (i / GRADE_COLUNAS) * CELULA_H,
                      CELULA_W - 14, CELULA_H - 14};
}
static SDL_Rect botao_grade(int i) { /* 0 Editar, 1 Apagar, 2 Voltar */
    return (SDL_Rect){CONTEUDO_X + (i == 2 ? 486 : i * 162), BOTOES_Y, 148, 40};
}
static SDL_Rect seta_cartucho(int direita) {
    return (SDL_Rect){PREVIA_X + (direita ? PREVIA_W - 44 : 0),
                      PREVIA_Y + PREVIA_H + 16, 44, 44};
}
static SDL_Rect area_item(int item) {
    switch (item) {
    case L_EDITOR:
        return (SDL_Rect){SELETOR_X, PAINEL_Y + 68, SELETOR_W, 40};
    case L_RODA:
        return (SDL_Rect){RODA_CX - RODA_RAIO - 10, RODA_CY - RODA_RAIO - 10,
                          2 * RODA_RAIO + 20, 2 * RODA_RAIO + 20};
    case L_MATERIAL:
        return (SDL_Rect){SELETOR_X, PAINEL_Y + 450, SELETOR_W, 40};
    case L_SALVAR:
        return (SDL_Rect){SELETOR_X, PAINEL_Y + 512, 190, 42};
    case L_CANCELAR:
        return (SDL_Rect){SELETOR_X + 210, PAINEL_Y + 512, 190, 42};
    default: break;
    }
    if (cores_editor() == EDITOR_RODA) /* barra vertical de brilho */
        return (SDL_Rect){VALOR_X - 10, RODA_CY - RODA_RAIO - 10,
                          VALOR_W + 20, 2 * RODA_RAIO + 20};
    return (SDL_Rect){CONTEUDO_X + 22,
                      LINHA_BARRA_Y + (item - L_MATIZ) * LINHA_BARRA_H,
                      600, LINHA_BARRA_H - 6};
}

static void clique_editor(int x, int y) {
    int itens[L_TOTAL];
    const int n = itens_editor(itens);
    movendo_roda = 0;
    for (int i = 0; i < n; ++i) {
        const int item = itens[i];
        if (!dentro(x, y, area_item(item))) continue;
        if (item == L_RODA) {
            float dx = (float)(x - RODA_CX), dy = (float)(y - RODA_CY);
            if (dx * dx + dy * dy > (RODA_RAIO + 8) * (RODA_RAIO + 8)) return;
            ed_linha = item;
            arraste = ARRASTE_RODA;
            definir_roda(x, y);
            return;
        }
        ed_linha = item;
        if (item == L_SALVAR) salvar_edicao();
        else if (item == L_CANCELAR) cancelar_edicao();
        else if (item == L_EDITOR) alternar_editor();
        else if (item == L_MATERIAL)
            ajustar(item, x < SELETOR_X + SELETOR_W / 2 ? -1 : 1);
        else if (cores_editor() == EDITOR_RODA) {
            arraste = ARRASTE_VALOR;
            cores_ui_arrastar(x, y);
        } else if (x >= TRILHO_X - 10 && x <= TRILHO_X + TRILHO_W + 10) {
            arraste = ARRASTE_LINHA;
            arraste_linha = item;
            cores_ui_arrastar(x, y);
        }
        return;
    }
}

void cores_ui_clique(int x, int y) {
    if (!ativa) return;
    if (editando) { clique_editor(x, y); return; }
    for (int i = 0; i < total_celulas(); ++i) {
        if (!dentro(x, y, celula(i))) continue;
        cursor = cor_da_celula(i);
        confirmar_apagar = -1;
        usar_cursor();      /* clicar ja aplica */
        return;
    }
    if (dentro(x, y, seta_cartucho(0))) mudar_cartucho(-1);
    else if (dentro(x, y, seta_cartucho(1))) mudar_cartucho(1);
    else if (cursor_do_usuario() && dentro(x, y, botao_grade(0))) editar_cursor();
    else if (cursor_do_usuario() && dentro(x, y, botao_grade(1))) apagar_cursor();
    else if (dentro(x, y, botao_grade(2))) cores_ui_liberar();
}

void cores_ui_arrastar(int x, int y) {
    if (!ativa || !editando) return;
    if (arraste == ARRASTE_RODA) definir_roda(x, y);
    else if (arraste == ARRASTE_VALOR) {
        definir_barra(L_BRILHO,
                      1.0f - (float)(y - (RODA_CY - RODA_RAIO)) / (2 * RODA_RAIO));
    } else if (arraste == ARRASTE_LINHA)
        definir_barra(arraste_linha, (float)(x - TRILHO_X) / TRILHO_W);
}

void cores_ui_soltar(void) { arraste = ARRASTE_NADA; }

/* ---------- desenho ---------- */

static void caixa(SDL_Rect r, int raio, SDL_Color c) {
    ui_menu_retangulo(r, raio, c, 0);
}
static void borda(SDL_Rect r, int raio, SDL_Color c, int e) {
    ui_menu_retangulo(r, raio, c, e);
}
static void texto(const char *s, int x, int y, int escala, SDL_Color c) {
    ui_texto_desenhar(s, x, y, escala, c, SEM_SOMBRA);
}
static void centro(const char *s, int x, int y, int escala, SDL_Color c) {
    ui_texto_desenhar_centro(s, x, y, escala, c, SEM_SOMBRA);
}
static void centro_em(const char *s, SDL_Rect r, SDL_Color c) {
    centro(s, r.x + r.w / 2, ui_texto_y_no_meio(r.y + r.h / 2, 1), 1, c);
}
static SDL_Color fraca(SDL_Color c, Uint8 alfa) { c.a = alfa; return c; }
/* Mesmo padrao das outras janelas: o foco e um contorno, sem preencher. */
static void botao(SDL_Rect r, const char *rotulo, int selecionado) {
    caixa(r, 14, estilo.botao);
    if (selecionado) {
        /* Botao preenchido com a cor do destaque: o foco vai por fora. */
        if (estilo.botao_cheio)
            borda((SDL_Rect){r.x - 5, r.y - 5, r.w + 10, r.h + 10}, 19,
                  estilo.destaque, 2);
        else borda(r, 14, estilo.destaque, 2);
    }
    centro_em(rotulo, r, estilo.botao_tinta);
}
static void ponto(SDL_Renderer *r, int cx, int cy, int raio, SDL_Color c) {
    (void)r;
    caixa((SDL_Rect){cx - raio, cy - raio, 2 * raio, 2 * raio}, raio, c);
}

/* Amostra pequena que sugere o material. */
static void amostra(SDL_Renderer *r, SDL_Rect a, const CorCartucho *c) {
    if (c->material == MAT_ORIGINAL) {
        /* A cor que o cartucho ja tem de fabrica, sem texto. */
        caixa(a, 12, (SDL_Color){molde_r, molde_g, molde_b, 255});
        borda(a, 12, fraca(estilo.tinta, 55), 1);
        return;
    }
    SDL_Color cor = {c->r, c->g, c->b, 255};
    if (c->material == MAT_BRILHO_ESCURO) {
        caixa(a, 12, cor);
        caixa((SDL_Rect){a.x + a.w / 2, a.y, a.w - a.w / 2, a.h}, 12,
              (SDL_Color){COR_BRILHO_R, COR_BRILHO_G, COR_BRILHO_B, 255});
        return;
    }
    if (c->material == MAT_TRANSLUCIDO || c->material == MAT_GLITTER) {
        caixa(a, 12, (SDL_Color){226, 230, 238, 255});
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 60, 66, 86, 150);
        for (int x = a.x + 12; x < a.x + a.w - 8; x += 16)
            SDL_RenderFillRect(r, &(SDL_Rect){x, a.y + 6, 6, a.h - 12});
        cor.a = 185;
    }
    caixa(a, 12, cor);
    if (c->material == MAT_METALICO) {
        caixa((SDL_Rect){a.x + 7, a.y + 7, a.w - 14, 9}, 4,
              (SDL_Color){255, 255, 255, 150});
        caixa((SDL_Rect){a.x + 12, a.y + a.h - 15, a.w - 24, 5}, 2,
              (SDL_Color){255, 255, 255, 85});
    } else if (c->material == MAT_GLITTER) {
        int n = c->multicolor || c->flocos > 3000 ? 26 : 11;
        static const SDL_Color brilhos[] = {
            {255,255,255,255}, {150,210,255,255}, {220,180,255,255},
            {160,255,225,255}
        };
        Uint32 s = 0x2545F491u; /* posicoes espalhadas e sempre iguais */
        for (int i = 0; i < n; ++i) {
            SDL_Color k = brilhos[c->multicolor ? i % 4 : 0];
            s = s * 1664525u + 1013904223u;
            int px = a.x + 5 + (int)((s >> 8) % (Uint32)(a.w - 11));
            s = s * 1664525u + 1013904223u;
            int py = a.y + 5 + (int)((s >> 8) % (Uint32)(a.h - 11));
            SDL_SetRenderDrawColor(r, k.r, k.g, k.b, 235);
            SDL_RenderFillRect(r, &(SDL_Rect){px, py, 2, 2});
        }
    }
    borda(a, 12, fraca(estilo.tinta, 55), 1);
}

/* A arte do jogo, no mesmo lugar em que aparece no carrossel. */
static void desenhar_etiqueta(SDL_Renderer *r, SDL_Rect cart) {
    SDL_Texture *capa = carousel_capa_atual();
    if (!capa || !console || console->label_w <= 0 || !camadas.molde) return;
    float ex = (float)cart.w / camadas.molde->w;
    float ey = (float)cart.h / camadas.molde->h;
    int x0 = cart.x + (int)lroundf(console->off_x * ex);
    int y0 = cart.y + (int)lroundf(console->off_y * ey);
    SDL_Rect arte = {x0, y0,
        cart.x + (int)lroundf((console->off_x + console->label_w) * ex) - x0,
        cart.y + (int)lroundf((console->off_y + console->label_h) * ey) - y0};
    SDL_RenderCopy(r, capa, NULL, &arte);
}

static void desenhar_previa(SDL_Renderer *r, const CorCartucho *cor) {
    SDL_Rect fundo = {PREVIA_X, PREVIA_Y, PREVIA_W, PREVIA_H};
    const int brilha = cor->material == MAT_BRILHO_ESCURO;
    /* O brilho precisa de um fundo escuro para ser visto em qualquer estilo. */
    caixa(fundo, 22, brilha ? (SDL_Color){10, 14, 32, 255} : estilo.campo);
    if (!previa_aberta) {
        centro("Este console não tem molde", fundo.x + fundo.w / 2,
               fundo.y + fundo.h / 2, 1, brilha ? estilo.borda : estilo.suave);
        return;
    }
    /* Recompor custa alguns quadros: limitar enquanto o mouse arrasta. */
    Uint32 agora = SDL_GetTicks();
    if (!cartucho_visual_serve(&previa, &camadas, cor) &&
        (!previa.pronto || arraste == ARRASTE_NADA ||
         agora - previa_atualizada >= 90)) {
        cartucho_visual_aplicar(&previa, &camadas, r, cor);
        previa_atualizada = SDL_GetTicks();
    }
    /* Cabe no espaco de 340x389 mantendo a proporcao do molde: em pe (NES,
       GB, GBC) preenche tudo; deitado (GBA, SNES, N64...) fica centralizado;
       cartuchos pequenos (DS) seguem a escala do registro. */
    SDL_Rect cart = {fundo.x + 10, fundo.y + (fundo.h - 389) / 2, 340, 389};
    if (camadas.molde && camadas.molde->w > 0 && camadas.molde->h > 0) {
        float esc = fminf(340.0f / camadas.molde->w, 389.0f / camadas.molde->h) *
                    console_escala_cartucho(console);
        cart.w = (int)lroundf(camadas.molde->w * esc);
        cart.h = (int)lroundf(camadas.molde->h * esc);
        cart.x = fundo.x + 10 + (340 - cart.w) / 2;
        cart.y = fundo.y + (fundo.h - cart.h) / 2;
    }
    float luz = 0;
    if (brilha) /* alterna apagado e aceso */
        luz = fminf(1, fmaxf(0, 0.5f + 1.4f * sinf(agora / 900.0f)));
    cartucho_visual_desenhar(&previa, r, &cart, 255, luz);
    desenhar_etiqueta(r, cart);
    if (brilha)
        centro("Acende em wallpapers escuros", fundo.x + fundo.w / 2,
               fundo.y + fundo.h - 30, 1, (SDL_Color){190, 204, 236, 255});
}

static void desenhar_nome_cartucho(void) {
    char nome[256] = "", ajustado[256];
    carousel_nome_jogo_atual(nome, sizeof(nome));
    ui_texto_ajustar(nome, PREVIA_W - 108, 1, ajustado, sizeof(ajustado));
    const int cx = PREVIA_X + PREVIA_W / 2, y = PREVIA_Y + PREVIA_H + 16;
    centro(ajustado, cx, y + 2, 1, estilo.tinta);
    if (console) centro(console->nome, cx, y + 24, 1, estilo.suave);
}

static void criar_roda(SDL_Renderer *r) {
    float sx = 1, sy = 1;
    SDL_RenderGetScale(r, &sx, &sy);
    int lado = (int)lroundf(2 * RODA_RAIO * fminf(sx, sy));
    if (lado < 2 * RODA_RAIO) lado = 2 * RODA_RAIO;
    if (lado > 1024) lado = 1024;
    if (roda && lado == roda_lado) return;
    if (roda) SDL_DestroyTexture(roda);
    roda = NULL;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, lado, lado, 32,
                                                    SDL_PIXELFORMAT_RGBA32);
    if (!s) return;
    float raio = lado / 2.0f;
    for (int y = 0; y < lado; ++y) {
        Uint8 *p = (Uint8 *)s->pixels + y * s->pitch;
        for (int x = 0; x < lado; ++x, p += 4) {
            float dx = x + 0.5f - raio, dy = y + 0.5f - raio;
            float d = sqrtf(dx * dx + dy * dy);
            float h = atan2f(dy, dx) * 180.0f / 3.14159265f;
            cores_hsv_para_rgb(h, d / raio, 1, &p[0], &p[1], &p[2]);
            float cobertura = fminf(1, fmaxf(0, raio - d));
            p[3] = (Uint8)(255 * cobertura);
        }
    }
    roda = SDL_CreateTextureFromSurface(r, s);
    SDL_FreeSurface(s);
    if (roda) {
        SDL_SetTextureBlendMode(roda, SDL_BLENDMODE_BLEND);
#if SDL_VERSION_ATLEAST(2,0,12)
        SDL_SetTextureScaleMode(roda, SDL_ScaleModeLinear);
#endif
        roda_lado = lado;
    }
}

/* Cor que a barra teria na posicao f. */
static SDL_Color cor_trilho(int linha, float f) {
    SDL_Color c = {ed_r, ed_g, ed_b, 255};
    if (linha == L_MATIZ) cores_hsv_para_rgb(f * 359, 1, 1, &c.r, &c.g, &c.b);
    else if (linha == L_SATURACAO) cores_hsv_para_rgb(ed_h, f, ed_v, &c.r, &c.g, &c.b);
    else if (linha == L_BRILHO) cores_hsv_para_rgb(ed_h, ed_s, f, &c.r, &c.g, &c.b);
    else if (linha == L_VERMELHO) c.r = (Uint8)(f * 255);
    else if (linha == L_VERDE) c.g = (Uint8)(f * 255);
    else if (linha == L_AZUL) c.b = (Uint8)(f * 255);
    return c;
}

static void barra_horizontal(SDL_Renderer *r, int item) {
    SDL_Rect l = area_item(item);
    static const char *const rotulos[] = {
        "Matiz", "Saturação", "Brilho", "Vermelho", "Verde", "Azul"
    };
    if (ed_linha == item) borda(l, 12, estilo.destaque, 2);
    int ty = ui_texto_y_no_meio(l.y + l.h / 2, 1);
    texto(rotulos[item - L_MATIZ], l.x + 14, ty, 1, estilo.tinta);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    for (int x = 0; x < TRILHO_W; x += 2) {
        SDL_Color c = cor_trilho(item, x / (float)(TRILHO_W - 2));
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
        SDL_RenderFillRect(r, &(SDL_Rect){TRILHO_X + x, l.y + l.h / 2 - 5, 2, 10});
    }
    int valor;
    float f;
    if (item == L_MATIZ) { valor = (int)lroundf(ed_h) % 360; f = ed_h / 359.0f; }
    else if (item == L_SATURACAO) { f = ed_s; valor = (int)lroundf(f * 100); }
    else if (item == L_BRILHO) { f = ed_v; valor = (int)lroundf(f * 100); }
    else {
        valor = item == L_VERMELHO ? ed_r : item == L_VERDE ? ed_g : ed_b;
        f = valor / 255.0f;
    }
    int kx = TRILHO_X + (int)lroundf(fminf(1, f) * TRILHO_W);
    ponto(r, kx, l.y + l.h / 2, 11, (SDL_Color){30, 40, 66, 255});
    ponto(r, kx, l.y + l.h / 2, 9, (SDL_Color){255, 255, 255, 255});
    ponto(r, kx, l.y + l.h / 2, 5, cor_trilho(item, fminf(1, f)));
    char numero[16];
    snprintf(numero, sizeof(numero), "%d", valor);
    texto(numero, l.x + l.w - 12 - ui_texto_largura(numero, 1), ty, 1,
          estilo.suave);
}

static void desenhar_roda(SDL_Renderer *r) {
    criar_roda(r);
    if (roda) {
        Uint8 v = (Uint8)lroundf(ed_v * 255);
        SDL_SetTextureColorMod(roda, v, v, v);
        SDL_RenderCopy(r, roda, NULL, &(SDL_Rect){RODA_CX - RODA_RAIO,
            RODA_CY - RODA_RAIO, 2 * RODA_RAIO, 2 * RODA_RAIO});
    }
    borda((SDL_Rect){RODA_CX - RODA_RAIO - 1, RODA_CY - RODA_RAIO - 1,
          2 * RODA_RAIO + 2, 2 * RODA_RAIO + 2}, RODA_RAIO + 1,
          fraca(estilo.tinta, 70), 1);
    if (ed_linha == L_RODA)
        borda((SDL_Rect){RODA_CX - RODA_RAIO - 8, RODA_CY - RODA_RAIO - 8,
              2 * RODA_RAIO + 16, 2 * RODA_RAIO + 16}, RODA_RAIO + 8,
              estilo.destaque, movendo_roda ? 4 : 2);
    float ang = ed_h * 3.14159265f / 180.0f;
    int mx = RODA_CX + (int)lroundf(cosf(ang) * ed_s * RODA_RAIO);
    int my = RODA_CY + (int)lroundf(sinf(ang) * ed_s * RODA_RAIO);
    ponto(r, mx, my, 11, (SDL_Color){0, 0, 0, 255});
    ponto(r, mx, my, 9, (SDL_Color){255, 255, 255, 255});
    ponto(r, mx, my, 6, (SDL_Color){ed_r, ed_g, ed_b, 255});

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    for (int i = 0; i < 2 * RODA_RAIO; ++i) {
        SDL_Color c = cor_trilho(L_BRILHO, 1.0f - i / (2.0f * RODA_RAIO - 1));
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
        /* 2 px sobrepostos: sem frestas quando a janela e ampliada */
        SDL_RenderFillRect(r, &(SDL_Rect){VALOR_X, RODA_CY - RODA_RAIO + i, VALOR_W,
                                          i < 2 * RODA_RAIO - 1 ? 2 : 1});
    }
    if (ed_linha == L_BRILHO) borda(area_item(L_BRILHO), 12, estilo.destaque, 2);
    int vy = RODA_CY - RODA_RAIO + (int)lroundf((1 - ed_v) * 2 * RODA_RAIO);
    borda((SDL_Rect){VALOR_X - 6, vy - 6, VALOR_W + 12, 12}, 6,
          (SDL_Color){20, 28, 50, 255}, 4);
    borda((SDL_Rect){VALOR_X - 5, vy - 5, VALOR_W + 10, 10}, 5,
          (SDL_Color){255, 255, 255, 255}, 2);
}

/* Seletor "< opcao >" usado para o editor e para o material. */
static void carrossel(int item, const char *rotulo, const char *valor) {
    SDL_Rect a = area_item(item);
    caixa(a, 14, estilo.campo);
    if (ed_linha == item) borda(a, 14, estilo.destaque, 2);
    const int ty = ui_texto_y_no_meio(a.y + a.h / 2, 1);
    /* Setas em selos; no estilo colorful ficam rosa, como os botoes. */
    for (int lado = 0; lado < 2; ++lado) {
        const int d = a.h - 8;
        SDL_Rect selo = {lado ? a.x + a.w - 6 - d : a.x + 6, a.y + 4, d, d};
        if (estilo.botao_cheio) caixa(selo, d / 2, estilo.botao);
        centro_em(lado ? ">" : "<", selo,
                  estilo.botao_cheio ? estilo.botao_tinta : estilo.tinta);
    }
    char t[96];
    snprintf(t, sizeof(t), "%s: %s", rotulo, valor);
    centro(t, a.x + a.w / 2, ty, 1, estilo.tinta);
}

static void desenhar_editor(SDL_Renderer *r) {
    const int barras = cores_editor() == EDITOR_BARRAS;
    carrossel(L_EDITOR, "Editor", barras ? "Barras" : "Roda de cores");

    char hex[24];
    snprintf(hex, sizeof(hex), "#%02X%02X%02X", ed_r, ed_g, ed_b);
    SDL_Rect mostra = barras
        ? (SDL_Rect){SELETOR_X, PAINEL_Y + 122, 270, 36}
        : (SDL_Rect){CONTEUDO_X + 392, RODA_CY - 80, 236, 120};
    caixa(mostra, 16, (SDL_Color){ed_r, ed_g, ed_b, 255});
    borda(mostra, 16, fraca(estilo.tinta, 80), 1);
    if (barras) {
        texto(hex, mostra.x + mostra.w + 20,
              ui_texto_y_no_meio(mostra.y + mostra.h / 2, 1), 1, estilo.tinta);
        for (int i = L_MATIZ; i <= L_AZUL; ++i) barra_horizontal(r, i);
    } else {
        centro(hex, mostra.x + mostra.w / 2, mostra.y + mostra.h + 18, 2,
               estilo.tinta);
        desenhar_roda(r);
    }

    carrossel(L_MATERIAL, "Material", cores_nome_material(ed_material));
    botao(area_item(L_SALVAR), "Salvar", ed_linha == L_SALVAR);
    botao(area_item(L_CANCELAR), "Cancelar", ed_linha == L_CANCELAR);

    const char *dica = movendo_roda
        ? "Setas: mover na roda   Enter: concluir"
        : !barras && ed_linha == L_RODA
            ? "Arraste na roda, ou Enter para mover com as setas"
            : "Setas: escolher e ajustar   Esc: cancelar";
    if (mensagem[0]) dica = mensagem;
    centro(dica, SELETOR_X + SELETOR_W / 2, PAINEL_Y + PAINEL_H - 40, 1,
           mensagem[0] ? estilo.alerta : estilo.suave);
}

static void desenhar_grade(SDL_Renderer *r) {
    const int aplicada = indice_aplicado();
    for (int i = 0; i < total_celulas(); ++i) {
        SDL_Rect c = celula(i);
        const int idx = cor_da_celula(i);
        if (idx == cores_total()) {
            caixa(c, 12, estilo.campo);
            centro("+", c.x + c.w / 2, ui_texto_y_no_meio(c.y + c.h / 2, 2), 2,
                   estilo.tinta);
        } else amostra(r, c, cores_obter(idx));
        if (idx == aplicada) { /* marca a cor deste cartucho */
            ponto(r, c.x + c.w - 4, c.y + 4, 9, estilo.tinta);
            ponto(r, c.x + c.w - 4, c.y + 4, 5, estilo.fundo);
        }
        if (idx == cursor)
            borda((SDL_Rect){c.x - 5, c.y - 5, c.w + 10, c.h + 10}, 16,
                  estilo.destaque, 3);
    }
    char nome[96];
    if (cursor_no_mais())
        snprintf(nome, sizeof(nome), "Criar uma cor");
    else {
        const CorCartucho *c = cores_obter(cursor);
        if (c->material == MAT_ORIGINAL || c->material == MAT_BRILHO_ESCURO)
            snprintf(nome, sizeof(nome), "%s", c->nome);
        else snprintf(nome, sizeof(nome), "%s  -  %s", c->nome,
                      cores_nome_material(c->material));
    }
    const int y = BOTOES_Y - 104;
    texto(nome, CONTEUDO_X, y, 2, estilo.tinta);
    if (mensagem[0]) texto(mensagem, CONTEUDO_X, y + 34, 1, estilo.alerta);
    else if (!cursor_no_mais() &&
             !material_permitido(cores_obter(cursor)->material))
        texto("Material indisponivel neste cartucho", CONTEUDO_X, y + 34, 1,
              estilo.alerta);
    texto(cursor_do_usuario()
              ? "Clique ou Enter: aplicar   E: editar   F: apagar"
              : "Clique ou Enter: aplicar   - e =: trocar de cartucho",
          CONTEUDO_X, y + 64, 1, estilo.suave);
    if (cursor_do_usuario()) {
        botao(botao_grade(0), "Editar", 0);
        botao(botao_grade(1), "Apagar", 0);
    }
    botao(botao_grade(2), "Voltar", 0);
}

void cores_ui_desenhar(SDL_Renderer *r, int vw, int vh) {
    if (!ativa) return;
    atualizar_console();
    if (!console) { cores_ui_liberar(); return; }
    estilo = ui_menu_estilo_janela();
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, estilo.veu.r, estilo.veu.g, estilo.veu.b,
                           estilo.veu.a);
    SDL_RenderFillRect(r, &(SDL_Rect){0, 0, vw, vh});
    SDL_Rect painel = {PAINEL_X, PAINEL_Y, PAINEL_W, PAINEL_H};
    caixa((SDL_Rect){painel.x + 3, painel.y + 5, painel.w, painel.h}, 25,
          (SDL_Color){10, 24, 46, 35});
    caixa(painel, 25, estilo.fundo);
    borda(painel, 25, estilo.borda, 1);
    texto(editando ? (ed_indice >= 0 ? "EDITAR COR" : "CRIAR COR")
                   : "COR DO CARTUCHO",
          PAINEL_X + 24, PAINEL_Y + 22, 2, estilo.tinta);

    CorCartucho temporaria;
    const CorCartucho *mostrar = cursor_no_mais() ? cores_do_jogo(rom_atual())
                                                  : cores_obter(cursor);
    if (editando) {
        SDL_zero(temporaria);
        SDL_strlcpy(temporaria.id, "previa", sizeof(temporaria.id));
        cores_montar_personalizada(&temporaria, ed_r, ed_g, ed_b, ed_material);
        mostrar = &temporaria;
    }
    desenhar_previa(r, mostrar);
    desenhar_nome_cartucho();
    if (!editando) {
        if (carousel_total_visiveis() > 1) {
            botao(seta_cartucho(0), "<", 0);
            botao(seta_cartucho(1), ">", 0);
        }
        desenhar_grade(r);
    } else desenhar_editor(r);
}
