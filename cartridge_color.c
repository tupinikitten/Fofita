#include "cartridge_color.h"
#include "config_atomica.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Tons aproximados das fotos de referencia (fotos tem iluminacoes diferentes).
   Orange ainda nao tem foto: tom provisorio. */
#define PLASTICO(id,nome,r,g,b) \
    {id,nome,r,g,b,MAT_PLASTICO,255,0,0,0}
#define TRANSL(id,nome,r,g,b,op,dif) \
    {id,nome,r,g,b,MAT_TRANSLUCIDO,op,dif,0,0}

static const CorCartucho fixas[] = {
    {"original","Original",0,0,0,MAT_ORIGINAL,255,0,0,0},
    PLASTICO("opaque-red","Opaque Red",0xB0,0x1E,0x32),
    PLASTICO("orange","Orange",0xE8,0x73,0x1C),
    PLASTICO("pink","Pink",0xDC,0x85,0xB6),
    PLASTICO("yellow","Yellow",0xE2,0xBC,0x2C),
    PLASTICO("green","Green",0x5A,0x8A,0x0C),
    PLASTICO("seafoam-green","Seafoam Green",0xA6,0xCB,0xB8),
    PLASTICO("blue","Blue",0x12,0x3A,0x78),
    PLASTICO("light-purple","Light Purple",0x85,0x6A,0x9C),
    PLASTICO("claret","Claret",0x62,0x27,0x25),
    PLASTICO("grey","Grey",0x8E,0x86,0x82),
    PLASTICO("white","White",0xDC,0xDD,0xDD),
    TRANSL("clear-white","Clear White",0xE2,0xE4,0xE6,122,2),
    TRANSL("ice-blue","Ice Blue",0x8C,0xC2,0xB4,184,6),
    TRANSL("clear-blue","Clear Blue",0x3E,0xC4,0xD4,128,1),
    TRANSL("clear-purple","Clear Purple",0xA4,0x8C,0xAC,138,1),
    TRANSL("clear-yellow","Clear Yellow",0xF0,0xDC,0x00,138,1),
    TRANSL("clear-black","Clear Black",0x3E,0x44,0x42,158,1),
    {"holographic-prism","Holographic Prism",0x66,0x70,0x7C,MAT_GLITTER,134,1,7000,1},
    {"crystal","Crystal",0x78,0xB4,0xBE,MAT_GLITTER,156,2,1700,0},
    {"gold-plated","Gold Plated",0xDD,0xAA,0x30,MAT_METALICO,255,0,0,0},
    {"glow","Glow in the Dark",0xDE,0xE6,0xE2,MAT_BRILHO_ESCURO,128,2,0,0},
};
#define TOTAL_FIXAS ((int)(sizeof(fixas)/sizeof(fixas[0])))

static CorCartucho personalizadas[CORES_MAX_PERSONALIZADAS];
static int total_personalizadas = 0;

typedef struct { Uint64 chave; char cor[24]; } Escolha;
static Escolha *escolhas = NULL;
static int total_escolhas = 0, capacidade_escolhas = 0;
static EditorCores editor_preferido = EDITOR_RODA;

/* ---------- paleta ---------- */

int cores_total(void) { return TOTAL_FIXAS + total_personalizadas; }
int cores_total_fixas(void) { return TOTAL_FIXAS; }

const CorCartucho *cores_obter(int i) {
    if (i >= 0 && i < TOTAL_FIXAS) return &fixas[i];
    if (i >= TOTAL_FIXAS && i < cores_total())
        return &personalizadas[i - TOTAL_FIXAS];
    return &fixas[0];
}

int cores_indice(const char *id) {
    if (!id) return -1;
    for (int i = 0; i < cores_total(); ++i)
        if (!strcmp(cores_obter(i)->id, id)) return i;
    return -1;
}

const char *cores_nome_material(MaterialCartucho m) {
    static const char *const nomes[MAT_TOTAL] = {
        "Original", "Plástico", "Translúcido", "Glitter", "Metálico",
        "Brilha no escuro"
    };
    return (m >= 0 && m < MAT_TOTAL) ? nomes[m] : nomes[0];
}

static int material_personalizavel(MaterialCartucho m) {
    return m == MAT_PLASTICO || m == MAT_TRANSLUCIDO ||
           m == MAT_GLITTER || m == MAT_METALICO;
}

int cores_material_permitido(const ConsoleConfig *console, MaterialCartucho m) {
    if (m < 0 || m >= MAT_TOTAL) return 0;
    if (console && console->somente_materiais_solidos &&
        (m == MAT_TRANSLUCIDO || m == MAT_GLITTER || m == MAT_BRILHO_ESCURO))
        return 0;
    return 1;
}

void cores_respeitar_console(const ConsoleConfig *console, CorCartucho *cor) {
    if (!cor || cores_material_permitido(console, cor->material)) return;
    cor->material = MAT_PLASTICO;
    cor->opacidade = 255;
    cor->difusao = 0;
    cor->flocos = 0;
    cor->multicolor = 0;
}

void cores_montar_personalizada(CorCartucho *c, Uint8 r, Uint8 g, Uint8 b,
                                MaterialCartucho m) {
    if (!material_personalizavel(m)) m = MAT_PLASTICO;
    c->r = r; c->g = g; c->b = b;
    c->material = m;
    c->opacidade = m == MAT_TRANSLUCIDO ? 138 : m == MAT_GLITTER ? 150 : 255;
    c->difusao = (m == MAT_TRANSLUCIDO || m == MAT_GLITTER) ? 1 : 0;
    c->flocos = m == MAT_GLITTER ? 4500 : 0;
    c->multicolor = 0;
}

static void nomear_personalizadas(void) {
    for (int i = 0; i < total_personalizadas; ++i)
        snprintf(personalizadas[i].nome, sizeof(personalizadas[i].nome),
                 "Minha cor %d", i + 1);
}

/* Cria a entrada com um id estavel (o nome exibido segue a posicao). */
static int inserir_personalizada(const char *id, Uint8 r, Uint8 g, Uint8 b,
                                 MaterialCartucho m) {
    if (total_personalizadas >= CORES_MAX_PERSONALIZADAS) return -1;
    CorCartucho *c = &personalizadas[total_personalizadas];
    memset(c, 0, sizeof(*c));
    snprintf(c->id, sizeof(c->id), "%s", id);
    cores_montar_personalizada(c, r, g, b, m);
    ++total_personalizadas;
    nomear_personalizadas();
    return TOTAL_FIXAS + total_personalizadas - 1;
}

int cores_adicionar(Uint8 r, Uint8 g, Uint8 b, MaterialCartucho m) {
    if (!material_personalizavel(m)) return -1;
    char id[24];
    for (int n = 1; n <= CORES_MAX_PERSONALIZADAS; ++n) {
        snprintf(id, sizeof(id), "custom-%d", n);
        if (cores_indice(id) < 0) return inserir_personalizada(id, r, g, b, m);
    }
    return -1;
}

int cores_atualizar(int indice, Uint8 r, Uint8 g, Uint8 b, MaterialCartucho m) {
    if (indice < TOTAL_FIXAS || indice >= cores_total() ||
        !material_personalizavel(m)) return -1;
    cores_montar_personalizada(&personalizadas[indice - TOTAL_FIXAS], r, g, b, m);
    return indice;
}

int cores_remover(int indice) {
    if (indice < TOTAL_FIXAS || indice >= cores_total()) return 0;
    int p = indice - TOTAL_FIXAS;
    for (int i = total_escolhas - 1; i >= 0; --i)
        if (!strcmp(escolhas[i].cor, personalizadas[p].id))
            escolhas[i] = escolhas[--total_escolhas];
    memmove(&personalizadas[p], &personalizadas[p + 1],
            (size_t)(total_personalizadas - p - 1) * sizeof(CorCartucho));
    --total_personalizadas;
    nomear_personalizadas();
    return 1;
}

/* ---------- escolha por cartucho ---------- */

/* FNV-1a de 64 bits do caminho da ROM (mesmo criterio de ui_cards.c). */
static Uint64 chave_rom(const char *rom) {
    Uint64 h = 14695981039346656037ULL;
    for (const unsigned char *p = (const unsigned char *)rom; *p; ++p)
        h = (h ^ *p) * 1099511628211ULL;
    return h;
}

static int localizar_escolha(Uint64 chave) {
    for (int i = 0; i < total_escolhas; ++i)
        if (escolhas[i].chave == chave) return i;
    return -1;
}

static int guardar_escolha(Uint64 chave, const char *cor_id) {
    int cor = cores_indice(cor_id);
    if (cor < 0) return 0;
    int i = localizar_escolha(chave);
    if (cores_obter(cor)->material == MAT_ORIGINAL) {
        if (i >= 0) escolhas[i] = escolhas[--total_escolhas];
        return 1;
    }
    if (i < 0) {
        if (total_escolhas >= CORES_MAX_JOGOS) return 0;
        if (total_escolhas == capacidade_escolhas) {
            int nova = capacidade_escolhas ? capacidade_escolhas * 2 : 32;
            Escolha *e = (Escolha *)realloc(escolhas, (size_t)nova * sizeof(*e));
            if (!e) return 0;
            escolhas = e;
            capacidade_escolhas = nova;
        }
        i = total_escolhas++;
        escolhas[i].chave = chave;
    }
    snprintf(escolhas[i].cor, sizeof(escolhas[i].cor), "%s", cor_id);
    return 1;
}

int cores_definir_jogo(const char *rom, const char *cor_id) {
    return rom && *rom ? guardar_escolha(chave_rom(rom), cor_id) : 0;
}

const CorCartucho *cores_do_jogo(const char *rom) {
    int i = rom && *rom ? localizar_escolha(chave_rom(rom)) : -1;
    return i >= 0 ? cores_obter(cores_indice(escolhas[i].cor)) : &fixas[0];
}

EditorCores cores_editor(void) { return editor_preferido; }
void cores_definir_editor(EditorCores e) {
    editor_preferido = e == EDITOR_BARRAS ? EDITOR_BARRAS : EDITOR_RODA;
}

/* ---------- persistencia ---------- */

void cores_reiniciar(void) {
    free(escolhas);
    escolhas = NULL;
    total_escolhas = capacidade_escolhas = 0;
    total_personalizadas = 0;
    editor_preferido = EDITOR_RODA;
}

void cores_carregar(const char *caminho) {
    cores_reiniciar();
    FILE *f = fopen(caminho, "r");
    if (!f) return;
    char linha[128];
    while (fgets(linha, sizeof(linha), f)) {
        linha[strcspn(linha, "\r\n")] = '\0';
        char a[24];
        unsigned r, g, bl;
        unsigned long long chave;
        int m;
        if (sscanf(linha, "custom=%23[^|]|%2x%2x%2x|%d", a, &r, &g, &bl, &m) == 5) {
            if (!strncmp(a, "custom-", 7) && cores_indice(a) < 0 &&
                m > 0 && m < MAT_TOTAL &&
                material_personalizavel((MaterialCartucho)m))
                inserir_personalizada(a, (Uint8)r, (Uint8)g, (Uint8)bl,
                                      (MaterialCartucho)m);
        } else if (sscanf(linha, "jogo=%16llx|%23s", &chave, a) == 2) {
            guardar_escolha((Uint64)chave, a); /* cor desconhecida e ignorada */
        } else if (!strcmp(linha, "editor=barras")) {
            editor_preferido = EDITOR_BARRAS;
        }
    }
    fclose(f);
}

int cores_salvar(const char *caminho) {
    char *temp=NULL;
    FILE *f=config_abrir(caminho,&temp);
    if (!f) return 0;
    /* Cores primeiro: as escolhas dos jogos dependem delas na leitura. */
    for (int i = 0; i < total_personalizadas; ++i) {
        const CorCartucho *c = &personalizadas[i];
        fprintf(f, "custom=%s|%02X%02X%02X|%d\n",
                c->id, c->r, c->g, c->b, (int)c->material);
    }
    fprintf(f, "editor=%s\n",
            editor_preferido == EDITOR_BARRAS ? "barras" : "roda");
    for (int i = 0; i < total_escolhas; ++i)
        fprintf(f, "jogo=%016llx|%s\n",
                (unsigned long long)escolhas[i].chave, escolhas[i].cor);
    return config_finalizar(f,temp,caminho,1);
}

/* ---------- utilitarios de pixel ---------- */

static float limitar(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float misturar(float a, float b, float t) { return a + (b - a) * t; }
static Uint8 cor_byte(float v) {
    return (Uint8)(v <= 0 ? 0 : v >= 255 ? 255 : v + 0.5f);
}
static Uint8 *pixel(SDL_Surface *s, int x, int y) {
    return (Uint8 *)s->pixels + (size_t)y * s->pitch + (size_t)x * 4;
}
static SDL_Surface *nova_rgba(int w, int h) {
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32,
                                                    SDL_PIXELFORMAT_RGBA32);
    if (s) SDL_memset(s->pixels, 0, (size_t)s->pitch * h);
    return s;
}
static int superficie_valida(SDL_Surface *s) {
    return s && s->format->format == SDL_PIXELFORMAT_RGBA32 &&
           s->w > 0 && s->h > 0;
}

/* Media movel separavel (3 passadas aproximam um desfoque gaussiano). */
static void desfocar_linha(const float *src, float *dst, int n, int passo, int r) {
    float soma = 0;
    for (int i = -r; i <= r; ++i)
        if (i >= 0 && i < n) soma += src[i * passo];
    for (int i = 0; i < n; ++i) {
        dst[i * passo] = soma / (2 * r + 1);
        if (i + r + 1 < n) soma += src[(i + r + 1) * passo];
        if (i - r >= 0) soma -= src[(i - r) * passo];
    }
}
static void desfocar(float *p, float *tmp, int w, int h, int r) {
    if (r < 1) return;
    for (int vez = 0; vez < 3; ++vez) {
        for (int y = 0; y < h; ++y)
            desfocar_linha(p + (size_t)y * w, tmp + (size_t)y * w, w, 1, r);
        for (int x = 0; x < w; ++x)
            desfocar_linha(tmp + x, p + x, h, w, r);
    }
}

/* Dentro da area da etiqueta (com 1 px de folga e os cantos arredondados). */
static int no_painel(const ConsoleConfig *c, int w, int h, int x, int y) {
    if (!c || c->molde_w <= 0 || c->molde_h <= 0 || c->label_w <= 0) return 0;
    float px = (x + 0.5f) * c->molde_w / w, py = (y + 0.5f) * c->molde_h / h;
    float x0 = c->off_x - 1.0f, y0 = c->off_y - 1.0f;
    float x1 = c->off_x + c->label_w + 1.0f, y1 = c->off_y + c->label_h + 1.0f;
    if (px < x0 || px > x1 || py < y0 || py > y1) return 0;
    float rt = (float)c->raio_cantos_superiores;
    float rb = (float)c->raio_cantos_inferiores;
    float raio = py < y0 + rt ? rt : py > y1 - rb ? rb : 0.0f;
    if (raio <= 0) return 1;
    float cx = px < x0 + raio ? x0 + raio : px > x1 - raio ? x1 - raio : px;
    float cy = py < y0 + raio ? y0 + raio : py > y1 - raio ? y1 - raio : py;
    float dx = px - cx, dy = py - cy;
    return dx * dx + dy * dy <= raio * raio;
}

static float luma(const Uint8 *p) {
    return 0.2126f * p[0] + 0.7152f * p[1] + 0.0722f * p[2];
}
static int mediana(const unsigned *hist, unsigned total, int padrao) {
    unsigned soma = 0;
    if (!total) return padrao;
    for (int i = 0; i < 256; ++i) {
        soma += hist[i];
        if (soma * 2 >= total) return i;
    }
    return padrao;
}

/* Gerador deterministico: o mesmo cartucho tem sempre o mesmo glitter. */
static Uint32 sortear(Uint32 *s) {
    Uint32 x = *s;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *s = x;
}
static Uint32 semente(const char *texto) {
    Uint32 h = 2166136261u;
    while (*texto) h = (h ^ (Uint8)*texto++) * 16777619u;
    return h ? h : 1;
}

static void cor_floco(const CorCartucho *cor, Uint32 sorteio, float rgb[3]) {
    static const Uint8 holo[][3] = {
        {120,190,255}, {190,150,255}, {120,255,220},
        {255,255,255}, {255,190,230}, {255,240,170}
    };
    if (cor->multicolor) {
        const Uint8 *h = holo[sorteio % 6];
        rgb[0] = h[0]; rgb[1] = h[1]; rgb[2] = h[2];
    } else { /* branco levemente tingido pela cor da carcaca */
        float t = 0.55f + (sorteio % 46) / 100.0f;
        rgb[0] = misturar(cor->r, 255, t);
        rgb[1] = misturar(cor->g, 255, t);
        rgb[2] = misturar(cor->b, 255, t);
    }
}

/* Pinta um ponto sobre um pixel ja composto, sem sair do cartucho. */
static void salpicar(SDL_Surface *s, SDL_Surface *molde, int x, int y,
                     const float rgb[3], float forca) {
    if (x < 0 || y < 0 || x >= s->w || y >= s->h) return;
    if (pixel(molde, x, y)[3] < 220) return;
    Uint8 *p = pixel(s, x, y);
    for (int k = 0; k < 3; ++k) p[k] = cor_byte(misturar(p[k], rgb[k], forca));
    p[3] = cor_byte(p[3] + (255 - p[3]) * forca);
}

static void aplicar_flocos(SDL_Surface *s, SDL_Surface *molde,
                           const CorCartucho *cor) {
    Uint32 estado = semente(cor->id);
    long total = (long)cor->flocos * s->w / 730 * s->h / 835;
    for (long i = 0; i < total; ++i) {
        int x = (int)(sortear(&estado) % s->w);
        int y = (int)(sortear(&estado) % s->h);
        Uint32 tamanho = sortear(&estado) % 20;
        int lado = cor->multicolor ? (tamanho == 0 ? 5 : tamanho < 7 ? 3 : 2)
                                   : (tamanho < 4 ? 3 : 2);
        float forca = (cor->multicolor ? 0.35f : 0.25f) +
                      (sortear(&estado) % 60) / 100.0f;
        float rgb[3];
        cor_floco(cor, sortear(&estado), rgb);
        for (int dy = 0; dy < lado; ++dy)
            for (int dx = 0; dx < lado; ++dx)
                salpicar(s, molde, x + dx, y + dy, rgb, forca);
    }
}

/* ---------- composicao ---------- */

static float gauss(float u, float centro, float largura) {
    float d = (u - centro) / largura;
    return expf(-d * d);
}

/* Junta o verso (tingido na cor do material) e a placa na camada que fica
   atras da carcaca da frente. */
static SDL_Surface *montar_interior(SDL_Surface *verso, SDL_Surface *placa,
                                    int w, int h, const float base[3],
                                    float opacidade_verso) {
    SDL_Surface *s = nova_rgba(w, h);
    if (!s) return NULL;
    int ref = 190;
    if (verso) {
        unsigned hist[256] = {0}, total = 0;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const Uint8 *p = pixel(verso, x, y);
                if (p[3] >= 220) { ++hist[cor_byte(luma(p))]; ++total; }
            }
        ref = mediana(hist, total, ref);
    }
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            Uint8 *o = pixel(s, x, y);
            float a = 0, rgb[3] = {0, 0, 0};
            if (verso) {
                const Uint8 *p = pixel(verso, x, y);
                float relevo = (luma(p) - ref) / 255.0f;
                a = p[3] / 255.0f * opacidade_verso;
                for (int k = 0; k < 3; ++k) /* um pouco mais escuro: fica atras */
                    rgb[k] = limitar((base[k] * 0.78f) / 255.0f + relevo) * 255;
            }
            if (placa) {
                const Uint8 *p = pixel(placa, x, y);
                float pa = p[3] / 255.0f, novo = pa + a * (1 - pa);
                if (novo > 0)
                    for (int k = 0; k < 3; ++k)
                        rgb[k] = (p[k] * pa + rgb[k] * a * (1 - pa)) / novo;
                a = novo;
            }
            for (int k = 0; k < 3; ++k) o[k] = cor_byte(rgb[k]);
            o[3] = cor_byte(a * 255);
        }
    return s;
}

int cores_cor_do_molde(SDL_Surface *molde, const ConsoleConfig *console,
                       Uint8 *r, Uint8 *g, Uint8 *b) {
    if (!superficie_valida(molde) || !r || !g || !b) return 0;
    unsigned hist[3][256];
    unsigned total = 0;
    memset(hist, 0, sizeof(hist));
    for (int y = 0; y < molde->h; ++y)
        for (int x = 0; x < molde->w; ++x) {
            const Uint8 *p = pixel(molde, x, y);
            if (p[3] < 220 || no_painel(console, molde->w, molde->h, x, y)) continue;
            for (int c = 0; c < 3; ++c) ++hist[c][p[c]];
            ++total;
        }
    if (!total) return 0;
    *r = (Uint8)mediana(hist[0], total, 128);
    *g = (Uint8)mediana(hist[1], total, 128);
    *b = (Uint8)mediana(hist[2], total, 128);
    return 1;
}

SDL_Surface *cores_compor(SDL_Surface *molde, SDL_Surface *verso,
                          SDL_Surface *placa,
                          const ConsoleConfig *console,
                          const CorCartucho *cor, int aceso) {
    if (!superficie_valida(molde) || !cor) return NULL;
    CorCartucho efetiva = *cor;
    cores_respeitar_console(console, &efetiva);
    cor = &efetiva;
    const int w = molde->w, h = molde->h;
    if (verso && (!superficie_valida(verso) ||
                  verso->w != w || verso->h != h)) verso = NULL;
    if (placa && (!superficie_valida(placa) ||
                  placa->w != w || placa->h != h)) placa = NULL;

    SDL_Surface *saida = nova_rgba(w, h);
    if (!saida) return NULL;
    if (cor->material == MAT_ORIGINAL) {
        for (int y = 0; y < h; ++y)
            memcpy(pixel(saida, 0, y), pixel(molde, 0, y), (size_t)w * 4);
        return saida;
    }

    const int aceso_agora = cor->material == MAT_BRILHO_ESCURO && aceso;
    const int transparente = cor->material == MAT_TRANSLUCIDO ||
                             cor->material == MAT_GLITTER ||
                             cor->material == MAT_BRILHO_ESCURO;
    const float base[3] = {
        aceso_agora ? COR_BRILHO_R : cor->r,
        aceso_agora ? COR_BRILHO_G : cor->g,
        aceso_agora ? COR_BRILHO_B : cor->b
    };

    /* Tom de referencia do corpo e do painel: o que for mais escuro que ele
       vira a camada de sombra; o que for mais claro, a camada de brilho. */
    unsigned hist[2][256];
    unsigned total[2] = {0, 0};
    memset(hist, 0, sizeof(hist));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const Uint8 *p = pixel(molde, x, y);
            if (p[3] < 220) continue;
            int zona = no_painel(console, w, h, x, y);
            ++hist[zona][cor_byte(luma(p))];
            ++total[zona];
        }
    const int ref_corpo = mediana(hist[0], total[0], 160);
    const int ref_painel = mediana(hist[1], total[1], ref_corpo);

    const size_t area = (size_t)w * h;
    float *borda = NULL, *tmp = NULL, *canais = NULL;
    SDL_Surface *interior = NULL;
    if (transparente && (verso || placa)) {
        interior = montar_interior(verso, placa, w, h, base,
            (aceso_agora ? 200 : cor->opacidade) / 255.0f * 0.65f);
        if (!interior) { SDL_FreeSurface(saida); return NULL; }
    }
    if (transparente) {
        borda = (float *)malloc(area * sizeof(float));
        tmp = (float *)malloc(area * sizeof(float));
        if (interior) canais = (float *)malloc(area * 4 * sizeof(float));
        if (!borda || !tmp || (interior && !canais)) {
            free(borda); free(tmp); free(canais);
            SDL_FreeSurface(interior);
            SDL_FreeSurface(saida);
            return NULL;
        }
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                borda[(size_t)y * w + x] = pixel(molde, x, y)[3] / 255.0f;
        desfocar(borda, tmp, w, h, 7);
        if (interior) {
            /* Alfa pre-multiplicado, para o desfoque nao escurecer a borda. */
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x) {
                    const Uint8 *p = pixel(interior, x, y);
                    float a = p[3] / 255.0f;
                    size_t i = (size_t)y * w + x;
                    for (int k = 0; k < 3; ++k) canais[area * k + i] = p[k] * a;
                    canais[area * 3 + i] = a;
                }
            for (int k = 0; k < 4; ++k)
                desfocar(canais + area * k, tmp, w, h, cor->difusao);
        }
    }

    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const Uint8 *m = pixel(molde, x, y);
            if (!m[3]) continue;
            Uint8 *o = pixel(saida, x, y);
            const int painel = no_painel(console, w, h, x, y);
            const float ref = (float)(painel ? ref_painel : ref_corpo);
            const float d = luma(m) - ref;
            const float sombra = d < 0 ? limitar(-d / (ref + 1) * 1.2f) : 0;
            const float brilho = d > 0 ? limitar(d / (256 - ref)) * 0.75f : 0;
            const float tom = painel ? 0.93f : 1.0f; /* painel rebaixado */
            float rgb[3];
            float alfa = 1.0f;

            if (cor->material == MAT_METALICO) {
                /* So luz suave em diagonal. Nenhuma faixa escura no centro:
                   a mancha das fotos era sombra, nao parte do material. */
                float u = (x * 0.35f + y) / (h + w * 0.35f);
                float v = 0.42f + 0.42f * gauss(u, 0.24f, 0.13f)
                                + 0.10f * gauss(u, 0.55f, 0.22f)
                                + 0.34f * gauss(u, 0.83f, 0.12f)
                                + d / 255.0f * 1.9f;
                if (painel) v -= 0.015f;
                v = limitar(v);
                for (int k = 0; k < 3; ++k) {
                    float escuro = base[k] * 0.22f;
                    float claro = misturar(base[k], 255, 0.78f);
                    rgb[k] = v < 0.5f ? misturar(escuro, base[k], v * 2)
                                      : misturar(base[k], claro, (v - 0.5f) * 2);
                }
            } else if (!transparente) { /* plastico */
                /* Em cores escuras a sombra quase some; clarear o relevo. */
                float lc = (0.2126f * base[0] + 0.7152f * base[1] +
                            0.0722f * base[2]) / 255.0f;
                float realce = brilho * (1.0f - 0.35f * lc) +
                               (lc < 0.3f ? sombra * (0.3f - lc) * 0.25f : 0);
                for (int k = 0; k < 3; ++k) {
                    float v = base[k] * tom * (1 - sombra);
                    rgb[k] = misturar(v, 255, limitar(realce));
                }
            } else {
                size_t i = (size_t)y * w + x;
                /* 1) interior */
                float ia = canais ? limitar(canais[area * 3 + i]) : 0;
                float ir[3] = {0, 0, 0};
                if (ia > 0.001f)
                    for (int k = 0; k < 3; ++k) ir[k] = canais[area * k + i] / ia;
                /* 2) carcaca: mais densa e clara nas bordas (parede grossa) */
                float espessura = limitar((1.0f - borda[i]) * 2.2f);
                float as = (aceso_agora ? 226 : cor->opacidade) / 255.0f;
                if (!interior) as += (1 - as) * 0.35f;
                as += (1 - as) * 0.55f * espessura;
                alfa = as + ia * (1 - as);
                for (int k = 0; k < 3; ++k) {
                    float casca = base[k] * (aceso_agora ? 1.0f : tom);
                    rgb[k] = (casca * as + ir[k] * ia * (1 - as)) / alfa;
                }
                /* 3) sombra: o relevo continua visivel mesmo transparente */
                float sa = sombra * (aceso_agora ? 0.75f : 0.9f);
                float novo = sa + alfa * (1 - sa);
                for (int k = 0; k < 3; ++k)
                    rgb[k] = rgb[k] * alfa * (1 - sa) / (novo > 0 ? novo : 1);
                alfa = novo;
                /* 4) brilho: relevo claro, borda iluminada e reflexo suave */
                float u = (x * 0.55f + y) / (h + w * 0.55f);
                float ha = limitar(brilho * 1.15f + espessura * 0.20f +
                                   (aceso_agora ? 0 : 0.13f * gauss(u, 0.27f, 0.07f)));
                novo = ha + alfa * (1 - ha);
                for (int k = 0; k < 3; ++k) {
                    float luz = aceso_agora ? misturar(base[k], 255, 0.65f) : 255;
                    rgb[k] = (luz * ha + rgb[k] * alfa * (1 - ha)) /
                             (novo > 0 ? novo : 1);
                }
                alfa = novo;
            }
            for (int k = 0; k < 3; ++k) o[k] = cor_byte(rgb[k]);
            o[3] = cor_byte(alfa * m[3]);
        }

    free(borda); free(tmp); free(canais);
    SDL_FreeSurface(interior);
    if (cor->material == MAT_GLITTER) aplicar_flocos(saida, molde, cor);
    return saida;
}

SDL_Surface *cores_compor_halo(SDL_Surface *molde) {
    if (!superficie_valida(molde)) return NULL;
    const int w = (molde->w + 2 * HALO_MARGEM) / 2;
    const int h = (molde->h + 2 * HALO_MARGEM) / 2;
    const size_t area = (size_t)w * h;
    float *perto = (float *)calloc(area, sizeof(float));
    float *longe = (float *)calloc(area, sizeof(float));
    float *tmp = (float *)malloc(area * sizeof(float));
    SDL_Surface *s = nova_rgba(w, h);
    if (!perto || !longe || !tmp || !s) {
        free(perto); free(longe); free(tmp);
        if (s) SDL_FreeSurface(s);
        return NULL;
    }
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            int mx = x * 2 - HALO_MARGEM, my = y * 2 - HALO_MARGEM;
            if (mx >= 0 && my >= 0 && mx < molde->w && my < molde->h)
                perto[(size_t)y * w + x] = pixel(molde, mx, my)[3] / 255.0f;
        }
    memcpy(longe, perto, area * sizeof(float));
    desfocar(perto, tmp, w, h, 5);
    desfocar(longe, tmp, w, h, 13);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            size_t i = (size_t)y * w + x;
            /* Some antes da borda da textura, para nao formar um retangulo. */
            int dist = x < y ? x : y;
            if (w - 1 - x < dist) dist = w - 1 - x;
            if (h - 1 - y < dist) dist = h - 1 - y;
            float fim = limitar(dist / 12.0f);
            Uint8 *p = pixel(s, x, y);
            p[0] = COR_BRILHO_R; p[1] = COR_BRILHO_G; p[2] = COR_BRILHO_B;
            p[3] = cor_byte(limitar(perto[i] * 0.60f + longe[i] * 0.55f) * fim * 255);
        }
    free(perto); free(longe); free(tmp);
    return s;
}

SDL_Surface *cores_compor_cintilacao(SDL_Surface *molde,
                                     const CorCartucho *cor, int fase) {
    if (!superficie_valida(molde) || !cor || cor->material != MAT_GLITTER)
        return NULL;
    SDL_Surface *s = nova_rgba(molde->w, molde->h);
    if (!s) return NULL;
    Uint32 estado = semente(cor->id) ^ (fase ? 0x9E3779B9u : 0x517CC1B7u);
    if (!estado) estado = 1;
    int total = cor->flocos / 75;
    for (int i = 0; i < total; ++i) {
        int x = (int)(sortear(&estado) % s->w);
        int y = (int)(sortear(&estado) % s->h);
        float rgb[3];
        cor_floco(cor, sortear(&estado), rgb);
        for (int d = -3; d <= 3; ++d) { /* pequena estrela */
            float forca = 1.0f - abs(d) / 4.0f;
            salpicar(s, molde, x + d, y, rgb, forca);
            if (d) salpicar(s, molde, x, y + d, rgb, forca);
        }
    }
    return s;
}

/* ---------- brilho no escuro ---------- */

static int brilho_ligado = 0;
static float brilho_nivel = 0.0f;
static Uint32 brilho_instante = 0;
static int brilho_iniciado = 0;

void cores_brilho_reiniciar(void) {
    brilho_ligado = brilho_iniciado = 0;
    brilho_nivel = 0.0f;
}

float cores_brilho_passo(float lum, Uint32 agora) {
    if (lum < 85.0f) brilho_ligado = 1;
    else if (lum > 105.0f) brilho_ligado = 0;
    float dt = brilho_iniciado ? (Uint32)(agora - brilho_instante) / 1000.0f : 0;
    brilho_instante = agora;
    brilho_iniciado = 1;
    if (dt > 0.1f) dt = 0.1f; /* volta de um jogo nao pula a transicao */
    brilho_nivel = limitar(brilho_nivel + (brilho_ligado ? dt : -dt));
    return brilho_nivel;
}

float cores_brilho_atual(void) { return brilho_nivel; }

/* ---------- HSV ---------- */

void cores_hsv_para_rgb(float h, float s, float v,
                        Uint8 *r, Uint8 *g, Uint8 *b) {
    h = fmodf(h, 360.0f);
    if (h < 0) h += 360.0f;
    s = limitar(s); v = limitar(v);
    float c = v * s, hp = h / 60.0f;
    float x = c * (1 - fabsf(fmodf(hp, 2.0f) - 1));
    float rr = 0, gg = 0, bb = 0;
    if (hp < 1) { rr = c; gg = x; }
    else if (hp < 2) { rr = x; gg = c; }
    else if (hp < 3) { gg = c; bb = x; }
    else if (hp < 4) { gg = x; bb = c; }
    else if (hp < 5) { rr = x; bb = c; }
    else { rr = c; bb = x; }
    float base = v - c;
    *r = cor_byte((rr + base) * 255);
    *g = cor_byte((gg + base) * 255);
    *b = cor_byte((bb + base) * 255);
}

void cores_rgb_para_hsv(Uint8 r, Uint8 g, Uint8 b,
                        float *h, float *s, float *v) {
    float rr = r / 255.0f, gg = g / 255.0f, bb = b / 255.0f;
    float max = fmaxf(rr, fmaxf(gg, bb)), min = fminf(rr, fminf(gg, bb));
    float d = max - min;
    *v = max;
    *s = max > 0 ? d / max : 0;
    if (d <= 0) *h = 0;
    else if (max == rr) *h = 60 * fmodf((gg - bb) / d, 6.0f);
    else if (max == gg) *h = 60 * ((bb - rr) / d + 2);
    else *h = 60 * ((rr - gg) / d + 4);
    if (*h < 0) *h += 360;
}
