#ifndef CONSOLE_REGISTRY_H
#define CONSOLE_REGISTRY_H

#include <stddef.h>
#include <stdbool.h>

typedef enum {
    CAPA_STRETCH = 0, /* preenche a etiqueta, podendo deformar */
    CAPA_CONTAIN = 1, /* mostra a imagem inteira, sem deformar */
    CAPA_CROP = 2,    /* preenche a etiqueta, recortando o excesso */
    CAPA_AUTO = 3     /* escolhe sozinho: recorta se a proporcao for parecida com a da
                         etiqueta; senao mostra a arte inteira sobre um fundo suave */
} ModoEncaixeCapa;

typedef struct {
    const char *id;
    const char *nome;
    const char *const *extensoes;
    size_t quantidade_extensoes;
    const char *pasta_roms;
    const char *pasta_capas;
    const char *caminho_molde;
    int molde_w, molde_h;
    int off_x, off_y, label_w, label_h;
    ModoEncaixeCapa modo_encaixe_capa;
    int raio_cantos_inferiores; /* raio da mascara da etiqueta, em pixels do molde */
    /* Campos finais: ficam NULL (zero) quando um console ainda nao os define. */
    const char *caminho_core;   /* DLL do nucleo principal */
    const char *caminho_icone;  /* icone do console no menu; NULL = mostra so o nome */
    const char *familia;        /* grupo de navegacao (ex.: "Sega"); NULL = sistema individual */
    const char *core_alternativo;
    const char *core_legado;
    const char *nome_core_principal;
    const char *nome_core_alternativo;
    int raio_cantos_superiores;
    /* Sistemas cujo molde e apenas a frente (sem verso/placa) nao podem usar
       materiais que mostram o interior: transparente, glitter ou brilho. */
    int somente_materiais_solidos;
    /* Tamanho do cartucho na tela em % do encaixe (0 = 100). O cartucho do DS
       e fisicamente bem menor que os demais e fica a 70%. */
    int escala_cartucho_pct;
} ConsoleConfig;

/* Fator de tela do cartucho (1.0 = encaixe inteiro). */
static inline float console_escala_cartucho(const ConsoleConfig *c) {
    return c && c->escala_cartucho_pct > 0 ? c->escala_cartucho_pct / 100.0f : 1.0f;
}

const ConsoleConfig *console_registry_get_all(size_t *quantidade);
const ConsoleConfig *console_registry_find_by_extension(const char *extensao);

/* Prioridade: principal, alternativo, legado. NULL se nenhum estiver instalado. */
const char *console_registry_core_instalado(const ConsoleConfig *console);
const char *console_registry_core_opcao(const ConsoleConfig *console, bool alternativo);
const char *console_registry_core_preferido(const ConsoleConfig *console, bool alternativo);
int console_registry_esta_ativo(const ConsoleConfig *console);

#endif