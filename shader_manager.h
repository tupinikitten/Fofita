#ifndef SHADER_MANAGER_H
#define SHADER_MANAGER_H
#include <SDL2/SDL.h>
#include "video_config.h"

typedef enum {
    SHADER_NENHUM = 0,
    SHADER_PASSTHROUGH = 1, /* GLSL 1.20, apenas diagnostico */
    SHADER_SLANG_TESTE = 2, /* preset .slangp executado pelo librashader */
    SHADER_DMG_ORIGINAL = 3,
    SHADER_DMG_VERDE = 4,
    SHADER_DMG_POCKET = 5,
    SHADER_DMG_CLASSICO = 6,
    SHADER_GBC_LCD = 7,
    SHADER_TOTAL
} ShaderModo;

static inline int shader_usa_slang(int modo) { return modo >= SHADER_SLANG_TESTE && modo < SHADER_TOTAL; }
static inline int shader_temporal(int modo) { return modo >= SHADER_DMG_ORIGINAL && modo <= SHADER_DMG_CLASSICO; }

/* Configuracao validada, aplicada no contexto GL na proxima renderizacao. */
int shader_dmg_definir(int modo, DmgAjustes ajustes);
DmgAjustes shader_dmg_obter(int modo);
/* Ajustes do LCD GBC (variante escolhida), aplicados como parametros do shader. */
int shader_gbc_definir(GbcAjustes ajustes);
GbcAjustes shader_gbc_obter(void);
extern int video_shader; /* ShaderModo escolhido nas Configuracoes de video */

/* Passthrough offscreen, na resolucao do jogo. Retorna NULL se desativado ou
   em falha; o chamador deve entao exibir o frame original. */
const void *shader_processar(const void *data, int w, int h, int pitch,
                             Uint32 format, int *out_pitch);

/* Executa o preset Slang e devolve pixels RGBA32 (saida_w*4 bytes por linha),
   de cima para baixo. Mesmo contrato de fallback do passthrough. */
const void *shader_slang_processar(const void *data, int w, int h, int pitch,
                                   Uint32 format, int saida_w, int saida_h);

/* Libera os recursos GPU. A proxima chamada tenta inicializar novamente. */
void shader_fechar(void);

/* 1 se o modo selecionado falhou na ultima tentativa (para avisar no menu). */
int shader_falhou(void);
const char *shader_ultimo_erro(void);
void shader_limpar_falha(void);

/* Substitui os caminhos padrao (NULL = ao lado do executavel). Para testes. */
void shader_slang_definir_caminhos(const char *biblioteca, const char *preset);
#endif
