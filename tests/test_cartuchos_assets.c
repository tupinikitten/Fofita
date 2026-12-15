/* Moldes e camadas dos cartuchos: o tamanho de cada PNG precisa ser o do
   registro, ou a etiqueta sai deslocada e a camada e ignorada pelo motor
   ("precisa ter o tamanho do molde"). Le somente o cabecalho IHDR dos PNGs.
   Executar na raiz do repositorio. */
#include <stdio.h>
#include <string.h>
#include "../console_registry.h"
#include "test_util.h"

/* 0 se o arquivo nao existir ou nao for um PNG valido. */
static int tamanho_png(const char *caminho, int *w, int *h) {
    static const unsigned char assinatura[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    unsigned char c[24];
    FILE *f = fopen(caminho, "rb");
    if (!f) return 0;
    size_t n = fread(c, 1, sizeof(c), f);
    fclose(f);
    if (n != sizeof(c) || memcmp(c, assinatura, 8) != 0 || memcmp(c + 12, "IHDR", 4) != 0)
        return 0;
    unsigned long lw = ((unsigned long)c[16] << 24) | ((unsigned long)c[17] << 16) |
                       ((unsigned long)c[18] << 8) | c[19];
    unsigned long lh = ((unsigned long)c[20] << 24) | ((unsigned long)c[21] << 16) |
                       ((unsigned long)c[22] << 8) | c[23];
    if (lw == 0 || lh == 0 || lw > 8192 || lh > 8192) return 0;
    *w = (int)lw;
    *h = (int)lh;
    return 1;
}

static const ConsoleConfig *achar(const char *id) {
    size_t qtd = 0;
    const ConsoleConfig *todos = console_registry_get_all(&qtd);
    for (size_t i = 0; i < qtd; ++i)
        if (!strcmp(todos[i].id, id)) return &todos[i];
    return NULL;
}

/* Camada na mesma pasta do molde. Devolve 1 se existir, 0 se nao existir. */
static int camada(const ConsoleConfig *c, const char *nome, int *w, int *h) {
    const char *barra = strrchr(c->caminho_molde, '/');
    char caminho[256];
    if (!barra) return 0;
    snprintf(caminho, sizeof(caminho), "%.*s%s",
             (int)(barra - c->caminho_molde + 1), c->caminho_molde, nome);
    return tamanho_png(caminho, w, h);
}

static void verificar_console(const char *id, int verso, int placa) {
    const ConsoleConfig *c = achar(id);
    int w = 0, h = 0;
    VERIFICAR(c && c->caminho_molde, "%s: registrado com molde", id);
    if (!c || !c->caminho_molde) return;
    VERIFICAR(tamanho_png(c->caminho_molde, &w, &h), "%s: molde existe", id);
    VERIFICAR(w == c->molde_w && h == c->molde_h,
              "%s: molde %dx%d, registro %dx%d", id, w, h, c->molde_w, c->molde_h);
    VERIFICAR(c->label_w > 0 && c->label_h > 0 && c->off_x >= 0 && c->off_y >= 0 &&
              c->off_x + c->label_w <= c->molde_w &&
              c->off_y + c->label_h <= c->molde_h,
              "%s: etiqueta dentro do molde", id);
    VERIFICAR(c->raio_cantos_inferiores >= 0 && c->raio_cantos_superiores >= 0 &&
              2 * c->raio_cantos_inferiores <= c->label_h &&
              2 * c->raio_cantos_superiores <= c->label_h &&
              2 * c->raio_cantos_inferiores <= c->label_w &&
              2 * c->raio_cantos_superiores <= c->label_w,
              "%s: raios cabem na etiqueta", id);
    int cw = 0, ch = 0;
    int tem_verso = camada(c, "cartridge_back.png", &cw, &ch);
    VERIFICAR(tem_verso == verso, "%s: verso %s", id, verso ? "presente" : "ausente");
    VERIFICAR(!tem_verso || (cw == w && ch == h), "%s: verso com o tamanho do molde", id);
    int tem_placa = camada(c, "cartridge_chipset.png", &cw, &ch);
    VERIFICAR(tem_placa == placa, "%s: placa %s", id, placa ? "presente" : "ausente");
    VERIFICAR(!tem_placa || (cw == w && ch == h), "%s: placa com o tamanho do molde", id);
}

int main(void) {
    verificar_console("nes", 1, 1);
    verificar_console("gb", 0, 0);
    verificar_console("gbc", 1, 1);
    verificar_console("gba", 1, 1);

    /* Medidas das etiquetas, tiradas dos moldes (tools/preparar_camadas_cartucho.py medir <molde> <x> <y>). */
    const ConsoleConfig *nes = achar("nes"), *gba = achar("gba");
    VERIFICAR(nes && nes->molde_w == 730 && nes->molde_h == 835 &&
              nes->off_x == 301 && nes->off_y == 30 &&
              nes->label_w == 321 && nes->label_h == 517, "etiqueta do NES");
    VERIFICAR(gba && gba->molde_w == 598 && gba->molde_h == 326 &&
              gba->off_x == 82 && gba->off_y == 75 &&
              gba->label_w == 433 && gba->label_h == 204, "etiqueta do GBA");
    VERIFICAR(gba && gba->label_w > gba->label_h, "GBA e deitado");
    VERIFICAR(gba && gba->pasta_capas && !strcmp(gba->pasta_capas, "labels/gba"),
              "capas do GBA em labels/gba");
    return testes_resumo("test_cartuchos_assets");
}
