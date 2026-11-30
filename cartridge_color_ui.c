#include "cartridge_color_ui.h"
#include "cartridge_visual.h"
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

#define RODA_CX (CONTEUDO_X + 118)
#define RODA_CY (PAINEL_Y + 208)
#define RODA_RAIO 112
#define VALOR_X (CONTEUDO_X + 256)
#define VALOR_W 24
#define LINHAS_X (CONTEUDO_X + 306)
#define LINHAS_W 338
#define LINHA_Y (PAINEL_Y + 86)
#define LINHA_H 48
#define TRILHO_X (LINHAS_X + 104)
#define TRILHO_W 170

enum { L_MATIZ, L_SATURACAO, L_BRILHO, L_VERMELHO, L_VERDE, L_AZUL,
       L_MATERIAL, L_SALVAR, L_CANCELAR, L_TOTAL };
enum { ARRASTE_NADA, ARRASTE_RODA, ARRASTE_VALOR, ARRASTE_LINHA };

static int ativa = 0, editando = 0;
static const ConsoleConfig *console = NULL;
static int cursor = 0;
static int confirmar_apagar = -1;
static char mensagem[128] = "";

static float ed_h, ed_s, ed_v;
static Uint8 ed_r, ed_g, ed_b;
static MaterialCartucho ed_material = MAT_PLASTICO;
static int ed_indice = -1;       /* -1: cor nova */
static int ed_linha = L_MATIZ;
static int arraste = ARRASTE_NADA, arraste_linha = 0;

static CartuchoVisual previa;
static int previa_aberta = 0;
static Uint32 previa_atualizada = 0;
static SDL_Texture *roda = NULL;
static int roda_lado = 0;

static const SDL_Color TINTA = {242, 245, 255, 255};
static const SDL_Color SUAVE = {174, 186, 220, 255};
static const SDL_Color SEM_SOMBRA = {0, 0, 0, 0};

static void trocar_previa(void) {
    if (previa_aberta) cartucho_visual_fechar(&previa);
    previa_aberta = console && cartucho_visual_abrir(&previa, console);
    previa_atualizada = 0;
}

static int indice_aplicado(void) {
    int i = cores_indice(cores_do_console(console ? console->id : NULL)->id);
    return i < 0 ? 0 : i;
}

static int tem_mais(void) {
    return cores_total() - cores_total_fixas() < CORES_MAX_PERSONALIZADAS;
}
static int total_celulas(void) { return cores_total() + tem_mais(); }
static int cursor_no_mais(void) { return tem_mais() && cursor == cores_total(); }

void cores_ui_abrir(const ConsoleConfig *c) {
    size_t n = 0;
    const ConsoleConfig *todos = console_registry_get_all(&n);
    console = c ? c : (n ? &todos[0] : NULL);
    if (!console) return;
    ativa = 1;
    editando = 0;
    arraste = ARRASTE_NADA;
    confirmar_apagar = -1;
    mensagem[0] = '\0';
    cursor = indice_aplicado();
    trocar_previa();
}

int cores_ui_ativa(void) { return ativa; }

void cores_ui_liberar(void) {
    if (previa_aberta) cartucho_visual_fechar(&previa);
    previa_aberta = 0;
    if (roda) SDL_DestroyTexture(roda);
    roda = NULL;
    roda_lado = 0;
    ativa = editando = 0;
    arraste = ARRASTE_NADA;
}

static void gravar(const char *sucesso) {
    if (cores_salvar(CORES_ARQUIVO))
        snprintf(mensagem, sizeof(mensagem), "%s", sucesso);
    else
        snprintf(mensagem, sizeof(mensagem), "Não foi possível salvar %s",
                 CORES_ARQUIVO);
}

/* Passa para o proximo console com molde disponivel. */
static void mudar_console(int direcao) {
    size_t n = 0;
    const ConsoleConfig *todos = console_registry_get_all(&n);
    if (!n) return;
    size_t atual = 0;
    for (size_t i = 0; i < n; ++i)
        if (&todos[i] == console) atual = i;
    for (size_t p = 1; p < n; ++p) {
        size_t i = (atual + n + (size_t)(direcao > 0 ? (long)p : -(long)p)) % n;
        if (!todos[i].caminho_molde) continue;
        SDL_RWops *f = SDL_RWFromFile(todos[i].caminho_molde, "rb");
        if (!f) continue;
        SDL_RWclose(f);
        console = &todos[i];
        cursor = indice_aplicado();
        confirmar_apagar = -1;
        mensagem[0] = '\0';
        trocar_previa();
        ui_som_tocar(UI_SOM_NAVEGACAO);
        return;
    }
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
    const CorCartucho *c = cores_obter(indice >= 0 ? indice : cursor);
    ed_indice = indice;
    if (indice < 0 && c->material == MAT_ORIGINAL) {
        ed_r = 60; ed_g = 130; ed_b = 220;
    } else {
        ed_r = c->r; ed_g = c->g; ed_b = c->b;
    }
    ed_material = (c->material >= MAT_PLASTICO && c->material <= MAT_METALICO)
                  ? c->material : c->material == MAT_BRILHO_ESCURO
                  ? MAT_TRANSLUCIDO : MAT_PLASTICO;
    ed_h = 0; ed_s = 0; ed_v = 0;
    de_rgb();
    ed_linha = L_MATIZ;
    editando = 1;
    confirmar_apagar = -1;
    mensagem[0] = '\0';
}

static void salvar_edicao(void) {
    int i = ed_indice >= 0
            ? cores_atualizar(ed_indice, ed_r, ed_g, ed_b, ed_material)
            : cores_adicionar(ed_r, ed_g, ed_b, ed_material);
    editando = 0;
    arraste = ARRASTE_NADA;
    if (i < 0) {
        snprintf(mensagem, sizeof(mensagem), "Não foi possível guardar a cor");
        return;
    }
    cursor = i;
    cores_definir_console(console->id, cores_obter(i)->id);
    gravar("Cor salva e aplicada");
    ui_som_tocar(UI_SOM_TROCA);
}

static void cancelar_edicao(void) {
    editando = 0;
    arraste = ARRASTE_NADA;
}

static void ajustar(int linha, int passo) {
    switch (linha) {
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
    case L_MATERIAL: {
        int m = (int)ed_material - MAT_PLASTICO;
        ed_material = (MaterialCartucho)(MAT_PLASTICO + (m + (passo > 0 ? 1 : 3)) % 4);
        ui_som_tocar(UI_SOM_TROCA);
        break;
    }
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
    cores_definir_console(console->id, cores_obter(cursor)->id);
    gravar("Cor aplicada neste console");
    ui_som_tocar(UI_SOM_TROCA);
}

static void editar_cursor(void) {
    if (cursor_no_mais()) abrir_editor(-1);
    else if (cursor >= cores_total_fixas()) abrir_editor(cursor);
    else snprintf(mensagem, sizeof(mensagem),
                  "As cores prontas não mudam. Use + para criar a sua.");
}

static void apagar_cursor(void) {
    if (cursor < cores_total_fixas() || cursor >= cores_total()) {
        snprintf(mensagem, sizeof(mensagem),
                 "Só as cores criadas por você podem ser apagadas");
        return;
    }
    if (confirmar_apagar != cursor) {
        confirmar_apagar = cursor;
        snprintf(mensagem, sizeof(mensagem), "Repita Apagar para confirmar");
        return;
    }
    confirmar_apagar = -1;
    cores_remover(cursor);
    gravar("Cor apagada");
    if (cursor >= total_celulas()) cursor = total_celulas() - 1;
}

void cores_ui_tecla(SDL_Keycode t) {
    if (!ativa) return;
    const int confirma = t == SDLK_RETURN || t == SDLK_KP_ENTER || t == SDLK_x;
    if (editando) {
        if (t == SDLK_ESCAPE) cancelar_edicao();
        else if (t == SDLK_UP || t == SDLK_DOWN) {
            ed_linha = (ed_linha + (t == SDLK_UP ? L_TOTAL - 1 : 1)) % L_TOTAL;
            ui_som_tocar(UI_SOM_NAVEGACAO);
        } else if (t == SDLK_LEFT || t == SDLK_RIGHT) {
            int passo = t == SDLK_RIGHT ? 1 : -1;
            if (ed_linha >= L_SALVAR) {
                ed_linha = ed_linha == L_SALVAR ? L_CANCELAR : L_SALVAR;
                ui_som_tocar(UI_SOM_NAVEGACAO);
            } else ajustar(ed_linha, passo);
        } else if (confirma) {
            if (ed_linha == L_CANCELAR) cancelar_edicao();
            else if (ed_linha == L_MATERIAL) ajustar(L_MATERIAL, 1);
            else if (ed_linha == L_SALVAR) salvar_edicao();
            else ed_linha = L_SALVAR;
        }
        return;
    }
    const int n = total_celulas();
    int novo = cursor;
    if (t == SDLK_ESCAPE) { cores_ui_liberar(); return; }
    else if (t == SDLK_LEFT) novo = (cursor + n - 1) % n;
    else if (t == SDLK_RIGHT) novo = (cursor + 1) % n;
    else if (t == SDLK_UP && cursor >= GRADE_COLUNAS) novo = cursor - GRADE_COLUNAS;
    else if (t == SDLK_DOWN && cursor / GRADE_COLUNAS < (n - 1) / GRADE_COLUNAS)
        novo = cursor + GRADE_COLUNAS < n ? cursor + GRADE_COLUNAS : n - 1;
    else if (t == SDLK_MINUS || t == SDLK_KP_MINUS) mudar_console(-1);
    else if (t == SDLK_EQUALS || t == SDLK_PLUS || t == SDLK_KP_PLUS)
        mudar_console(1);
    else if (confirma) usar_cursor();
    else if (t == SDLK_e) editar_cursor();
    else if (t == SDLK_f || t == SDLK_DELETE) apagar_cursor();
    if (novo != cursor) {
        cursor = novo;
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
static SDL_Rect botao_grade(int i) { /* Usar, Editar, Apagar, Voltar */
    return (SDL_Rect){CONTEUDO_X + i * 162, BOTOES_Y, 148, 40};
}
static SDL_Rect seta_console(int direita) {
    return (SDL_Rect){PREVIA_X + (direita ? PREVIA_W - 44 : 0),
                      PREVIA_Y + PREVIA_H + 14, 44, 40};
}
static SDL_Rect linha_editor(int i) {
    if (i >= L_SALVAR)
        return (SDL_Rect){LINHAS_X + (i - L_SALVAR) * 174,
                          LINHA_Y + L_SALVAR * LINHA_H + 14, 164, 42};
    return (SDL_Rect){LINHAS_X, LINHA_Y + i * LINHA_H, LINHAS_W, LINHA_H - 8};
}

void cores_ui_clique(int x, int y) {
    if (!ativa) return;
    if (editando) {
        float dx = (float)(x - RODA_CX), dy = (float)(y - RODA_CY);
        if (dx * dx + dy * dy <= (RODA_RAIO + 8) * (RODA_RAIO + 8)) {
            arraste = ARRASTE_RODA;
            definir_roda(x, y);
            return;
        }
        SDL_Rect valor = {VALOR_X - 8, RODA_CY - RODA_RAIO - 6,
                          VALOR_W + 16, 2 * RODA_RAIO + 12};
        if (dentro(x, y, valor)) {
            arraste = ARRASTE_VALOR;
            cores_ui_arrastar(x, y);
            return;
        }
        for (int i = 0; i < L_TOTAL; ++i) {
            if (!dentro(x, y, linha_editor(i))) continue;
            ed_linha = i;
            if (i == L_SALVAR) salvar_edicao();
            else if (i == L_CANCELAR) cancelar_edicao();
            else if (i == L_MATERIAL) ajustar(L_MATERIAL, 1);
            else if (x >= TRILHO_X - 8 && x <= TRILHO_X + TRILHO_W + 8) {
                arraste = ARRASTE_LINHA;
                arraste_linha = i;
                cores_ui_arrastar(x, y);
            }
            return;
        }
        return;
    }
    for (int i = 0; i < total_celulas(); ++i) {
        if (!dentro(x, y, celula(i))) continue;
        cursor = i;
        confirmar_apagar = -1;
        usar_cursor();
        return;
    }
    if (dentro(x, y, seta_console(0))) mudar_console(-1);
    else if (dentro(x, y, seta_console(1))) mudar_console(1);
    else if (dentro(x, y, botao_grade(0))) usar_cursor();
    else if (dentro(x, y, botao_grade(1))) editar_cursor();
    else if (dentro(x, y, botao_grade(2))) apagar_cursor();
    else if (dentro(x, y, botao_grade(3))) cores_ui_liberar();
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
static void botao(SDL_Rect r, const char *rotulo, int selecionado) {
    caixa(r, 14, (SDL_Color){50, 66, 112, 255});
    borda(r, 14, selecionado ? (SDL_Color){255, 255, 255, 255}
                             : (SDL_Color){150, 170, 220, 90},
          selecionado ? 2 : 1);
    centro(rotulo, r.x + r.w / 2, r.y + r.h / 2 - ui_texto_altura(1) / 2, 1, TINTA);
}
static void ponto(SDL_Renderer *r, int cx, int cy, int raio, SDL_Color c) {
    (void)r;
    caixa((SDL_Rect){cx - raio, cy - raio, 2 * raio, 2 * raio}, raio, c);
}

/* Amostra pequena que sugere o material. */
static void amostra(SDL_Renderer *r, SDL_Rect a, const CorCartucho *c) {
    if (c->material == MAT_ORIGINAL) {
        caixa(a, 12, (SDL_Color){150, 150, 156, 255});
        centro("PNG", a.x + a.w / 2, a.y + a.h / 2 - ui_texto_altura(1) / 2, 1,
               (SDL_Color){30, 32, 40, 255});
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
    borda(a, 12, (SDL_Color){255, 255, 255, 60}, 1);
}

static void desenhar_previa(SDL_Renderer *r, const CorCartucho *cor) {
    SDL_Rect fundo = {PREVIA_X, PREVIA_Y, PREVIA_W, PREVIA_H};
    caixa(fundo, 22, (SDL_Color){10, 14, 32, 255});
    if (!previa_aberta) {
        centro("Molde não encontrado", fundo.x + fundo.w / 2,
               fundo.y + fundo.h / 2, 1, SUAVE);
        return;
    }
    /* Recompor custa alguns quadros: limitar enquanto o mouse arrasta. */
    Uint32 agora = SDL_GetTicks();
    if (!previa.pronto || arraste == ARRASTE_NADA ||
        agora - previa_atualizada >= 90) {
        int antes = previa.pronto && previa.cor.r == cor->r &&
                    previa.cor.g == cor->g && previa.cor.b == cor->b &&
                    previa.cor.material == cor->material;
        cartucho_visual_aplicar(&previa, r, cor);
        if (!antes) previa_atualizada = SDL_GetTicks();
    }
    SDL_Rect cart = {fundo.x + 10, fundo.y + (fundo.h - 389) / 2, 340, 389};
    float luz = 0;
    if (cor->material == MAT_BRILHO_ESCURO) /* alterna apagado e aceso */
        luz = fminf(1, fmaxf(0, 0.5f + 1.4f * sinf(agora / 900.0f)));
    cartucho_visual_desenhar(&previa, r, &cart, 255, luz);
    if (cor->material == MAT_BRILHO_ESCURO)
        centro("Acende em wallpapers escuros", fundo.x + fundo.w / 2,
               fundo.y + fundo.h - 30, 1, SUAVE);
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

static void desenhar_editor(SDL_Renderer *r) {
    criar_roda(r);
    if (roda) {
        Uint8 v = (Uint8)lroundf(ed_v * 255);
        SDL_SetTextureColorMod(roda, v, v, v);
        SDL_RenderCopy(r, roda, NULL, &(SDL_Rect){RODA_CX - RODA_RAIO,
            RODA_CY - RODA_RAIO, 2 * RODA_RAIO, 2 * RODA_RAIO});
    }
    borda((SDL_Rect){RODA_CX - RODA_RAIO - 1, RODA_CY - RODA_RAIO - 1,
          2 * RODA_RAIO + 2, 2 * RODA_RAIO + 2}, RODA_RAIO + 1,
          (SDL_Color){255, 255, 255, 80}, 1);
    float ang = ed_h * 3.14159265f / 180.0f;
    int mx = RODA_CX + (int)lroundf(cosf(ang) * ed_s * RODA_RAIO);
    int my = RODA_CY + (int)lroundf(sinf(ang) * ed_s * RODA_RAIO);
    ponto(r, mx, my, 10, (SDL_Color){0, 0, 0, 255});
    ponto(r, mx, my, 8, (SDL_Color){255, 255, 255, 255});
    ponto(r, mx, my, 5, (SDL_Color){ed_r, ed_g, ed_b, 255});

    /* barra vertical de brilho */
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    for (int i = 0; i < 2 * RODA_RAIO; ++i) {
        SDL_Color c = cor_trilho(L_BRILHO, 1.0f - i / (2.0f * RODA_RAIO - 1));
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
        /* 2 px sobrepostos: sem frestas quando a janela e ampliada */
        SDL_RenderFillRect(r, &(SDL_Rect){VALOR_X, RODA_CY - RODA_RAIO + i, VALOR_W,
                                          i < 2 * RODA_RAIO - 1 ? 2 : 1});
    }
    int vy = RODA_CY - RODA_RAIO + (int)lroundf((1 - ed_v) * 2 * RODA_RAIO);
    borda((SDL_Rect){VALOR_X - 5, vy - 5, VALOR_W + 10, 10}, 5,
          (SDL_Color){255, 255, 255, 255}, 2);

    SDL_Rect mostra = {CONTEUDO_X + 6, RODA_CY + RODA_RAIO + 28, 274, 64};
    caixa(mostra, 16, (SDL_Color){ed_r, ed_g, ed_b, 255});
    borda(mostra, 16, (SDL_Color){255, 255, 255, 90}, 1);
    char hex[24];
    snprintf(hex, sizeof(hex), "#%02X%02X%02X", ed_r, ed_g, ed_b);
    centro(hex, mostra.x + mostra.w / 2, mostra.y + mostra.h + 12, 2, TINTA);

    static const char *const rotulos[L_TOTAL] = {
        "Matiz", "Saturação", "Brilho", "Vermelho", "Verde", "Azul",
        "Material", "Salvar", "Cancelar"
    };
    for (int i = 0; i < L_TOTAL; ++i) {
        SDL_Rect l = linha_editor(i);
        if (i >= L_SALVAR) { botao(l, rotulos[i], ed_linha == i); continue; }
        if (ed_linha == i) {
            caixa(l, 12, (SDL_Color){48, 63, 108, 255});
            borda(l, 12, (SDL_Color){220, 230, 255, 220}, 1);
        }
        int ty = l.y + l.h / 2 - ui_texto_altura(1) / 2;
        texto(rotulos[i], l.x + 10, ty, 1, TINTA);
        if (i == L_MATERIAL) {
            char m[64];
            snprintf(m, sizeof(m), "<  %s  >", cores_nome_material(ed_material));
            centro(m, TRILHO_X + TRILHO_W / 2, ty, 1, TINTA);
            continue;
        }
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
        for (int x = 0; x < TRILHO_W; x += 2) {
            SDL_Color c = cor_trilho(i, x / (float)(TRILHO_W - 2));
            SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
            SDL_RenderFillRect(r, &(SDL_Rect){TRILHO_X + x, l.y + l.h / 2 - 5, 2, 10});
        }
        int valor; float f;
        if (i == L_MATIZ) { valor = (int)lroundf(ed_h) % 360; f = ed_h / 359.0f; }
        else if (i == L_SATURACAO) { f = ed_s; valor = (int)lroundf(f * 100); }
        else if (i == L_BRILHO) { f = ed_v; valor = (int)lroundf(f * 100); }
        else {
            valor = i == L_VERMELHO ? ed_r : i == L_VERDE ? ed_g : ed_b;
            f = valor / 255.0f;
        }
        int kx = TRILHO_X + (int)lroundf(fminf(1, f) * TRILHO_W);
        ponto(r, kx, l.y + l.h / 2, 9, (SDL_Color){255, 255, 255, 255});
        ponto(r, kx, l.y + l.h / 2, 5, cor_trilho(i, fminf(1, f)));
        char numero[16];
        snprintf(numero, sizeof(numero), "%d", valor);
        texto(numero, l.x + l.w - 8 - ui_texto_largura(numero, 1), ty, 1, SUAVE);
    }
    texto("Arraste na roda ou use as setas. Enter: confirmar   Esc: cancelar",
          CONTEUDO_X, PAINEL_Y + PAINEL_H - 40, 1, SUAVE);
}

static void desenhar_grade(SDL_Renderer *r) {
    const int aplicada = indice_aplicado();
    for (int i = 0; i < total_celulas(); ++i) {
        SDL_Rect c = celula(i);
        if (i == cores_total()) {
            caixa(c, 12, (SDL_Color){44, 58, 100, 255});
            centro("+", c.x + c.w / 2, c.y + c.h / 2 - ui_texto_altura(2) / 2, 2, TINTA);
        } else amostra(r, c, cores_obter(i));
        if (i == aplicada) { /* marca a cor em uso */
            ponto(r, c.x + c.w - 4, c.y + 4, 9, (SDL_Color){22, 32, 66, 255});
            ponto(r, c.x + c.w - 4, c.y + 4, 6, (SDL_Color){255, 255, 255, 255});
        }
        if (i == cursor)
            borda((SDL_Rect){c.x - 5, c.y - 5, c.w + 10, c.h + 10}, 16,
                  (SDL_Color){255, 255, 255, 255}, 3);
    }
    char nome[96];
    if (cursor_no_mais())
        snprintf(nome, sizeof(nome), "Criar uma cor com a roda RGB");
    else {
        const CorCartucho *c = cores_obter(cursor);
        if (c->material == MAT_ORIGINAL || c->material == MAT_BRILHO_ESCURO)
            snprintf(nome, sizeof(nome), "%s", c->nome);
        else snprintf(nome, sizeof(nome), "%s  -  %s", c->nome,
                      cores_nome_material(c->material));
    }
    const int y = BOTOES_Y - 104;
    texto(nome, CONTEUDO_X, y, 2, TINTA);
    if (mensagem[0]) texto(mensagem, CONTEUDO_X, y + 34, 1,
                           (SDL_Color){255, 224, 150, 255});
    texto("Enter: usar   E: editar   F: apagar   - e =: trocar console",
          CONTEUDO_X, y + 64, 1, SUAVE);
    botao(botao_grade(0), cursor_no_mais() ? "Criar" : "Usar", 0);
    botao(botao_grade(1), "Editar", 0);
    botao(botao_grade(2), "Apagar", 0);
    botao(botao_grade(3), "Voltar", 0);
}

void cores_ui_desenhar(SDL_Renderer *r, int vw, int vh) {
    if (!ativa || !console) return;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 5, 8, 18, 200);
    SDL_RenderFillRect(r, &(SDL_Rect){0, 0, vw, vh});
    SDL_Rect painel = {PAINEL_X, PAINEL_Y, PAINEL_W, PAINEL_H};
    caixa(painel, 28, (SDL_Color){22, 32, 66, 255});
    borda(painel, 28, (SDL_Color){194, 209, 245, 115}, 1);
    texto(editando ? (ed_indice >= 0 ? "EDITAR COR" : "CRIAR COR")
                   : "CORES DOS CARTUCHOS",
          PAINEL_X + 24, PAINEL_Y + 22, 2, TINTA);

    CorCartucho temporaria;
    const CorCartucho *mostrar = cores_obter(cursor_no_mais() ? indice_aplicado()
                                                              : cursor);
    if (editando) {
        SDL_zero(temporaria);
        SDL_strlcpy(temporaria.id, "previa", sizeof(temporaria.id));
        cores_montar_personalizada(&temporaria, ed_r, ed_g, ed_b, ed_material);
        mostrar = &temporaria;
    }
    desenhar_previa(r, mostrar);
    centro(console->nome, PREVIA_X + PREVIA_W / 2,
           PREVIA_Y + PREVIA_H + 24, 1, TINTA);
    if (!editando) {
        botao(seta_console(0), "<", 0);
        botao(seta_console(1), ">", 0);
        desenhar_grade(r);
    } else desenhar_editor(r);
}
