#ifndef CARTRIDGE_COLOR_H
#define CARTRIDGE_COLOR_H

/* Cores e materiais dos cartuchos: paleta, cores do usuario e composicao das
   camadas em memoria. Nao usa o renderer (pode ser testado sem janela). */

#include <SDL2/SDL.h>
#include "console_registry.h"

typedef enum {
    MAT_ORIGINAL = 0,     /* o PNG do molde, sem alteracao */
    MAT_PLASTICO,
    MAT_TRANSLUCIDO,
    MAT_GLITTER,
    MAT_METALICO,
    MAT_BRILHO_ESCURO,    /* transparente que acende em wallpapers escuros */
    MAT_TOTAL
} MaterialCartucho;

typedef struct {
    char id[24];
    char nome[32];
    Uint8 r, g, b;
    MaterialCartucho material;
    Uint8 opacidade;      /* opacidade da camada de carcaca */
    Uint8 difusao;        /* desfoque do interior (plastico leitoso) */
    Uint16 flocos;        /* quantidade de glitter no canvas 730x835 */
    Uint8 multicolor;     /* glitter holografico */
} CorCartucho;

/* Degrada para plastico material indisponivel no console (inclusive em cor
   persistida por versao anterior). Nao altera MAT_ORIGINAL. */
void cores_respeitar_console(const ConsoleConfig *console, CorCartucho *cor);

#define CORES_MAX_PERSONALIZADAS 12
#define CORES_ARQUIVO "fofita_cores.cfg"

/* Verde do cartucho aceso. */
#define COR_BRILHO_R 0x00
#define COR_BRILHO_G 0xE5
#define COR_BRILHO_B 0x3E
/* Margem do halo em volta do canvas do molde, em pixels do molde. */
#define HALO_MARGEM 90

/* ---------- paleta ---------- */
int cores_total(void);                       /* fixas + personalizadas */
int cores_total_fixas(void);
const CorCartucho *cores_obter(int indice);  /* indice invalido = Original */
int cores_indice(const char *id);            /* -1 se nao existir */
const char *cores_nome_material(MaterialCartucho m);
/* Materiais que dependem de verso/placa so sao validos quando o console tem
   essas camadas. MAT_ORIGINAL, plastico e metalico sao sempre validos. */
/* Cor do proprio cartucho (mediana por canal do corpo, fora da etiqueta);
   0 se o molde for invalido. */
int cores_cor_do_molde(SDL_Surface *molde, const ConsoleConfig *console,
                       Uint8 *r, Uint8 *g, Uint8 *b);
int cores_material_permitido(const ConsoleConfig *console, MaterialCartucho m);

/* Personalizadas. Materiais aceitos: plastico, translucido, glitter e
   metalico. Devolvem o indice da cor, ou -1. */
int cores_adicionar(Uint8 r, Uint8 g, Uint8 b, MaterialCartucho m);
int cores_atualizar(int indice, Uint8 r, Uint8 g, Uint8 b, MaterialCartucho m);
int cores_remover(int indice);
/* Preenche os parametros de um material (usado tambem na previa). */
void cores_montar_personalizada(CorCartucho *c, Uint8 r, Uint8 g, Uint8 b,
                                MaterialCartucho m);

/* ---------- escolha por cartucho (jogo) ---------- */
/* O cartucho e identificado pelo caminho da ROM, como em fofita_cards.cfg.
   "original" apaga a escolha. Retorna 0 se nao for possivel guardar. */
#define CORES_MAX_JOGOS 4096
int cores_definir_jogo(const char *rom, const char *cor_id);
const CorCartucho *cores_do_jogo(const char *rom);

/* ---------- editor preferido ---------- */
typedef enum { EDITOR_RODA = 0, EDITOR_BARRAS } EditorCores;
EditorCores cores_editor(void);
void cores_definir_editor(EditorCores e);

/* ---------- persistencia ---------- */
void cores_reiniciar(void);                  /* esquece escolhas e cores */
void cores_carregar(const char *caminho);
int cores_salvar(const char *caminho);

/* ---------- composicao ---------- */
/* Camadas, de tras para frente: 'verso' (carcaca traseira, que recebe a cor),
   'placa' (mantem as cores proprias) e 'molde' (carcaca da frente). Todas em
   SDL_PIXELFORMAT_RGBA32 e do mesmo tamanho; verso e placa podem ser NULL e so
   aparecem em materiais transparentes. MAT_ORIGINAL copia o molde.
   'aceso' so vale para MAT_BRILHO_ESCURO. Devolve uma nova superficie. */
SDL_Surface *cores_compor(SDL_Surface *molde, SDL_Surface *verso,
                          SDL_Surface *placa,
                          const ConsoleConfig *console,
                          const CorCartucho *cor, int aceso);
/* Luz em volta do cartucho, ja na cor do brilho (usar com blend aditivo).
   Tem o tamanho do molde mais HALO_MARGEM em cada lado, em meia resolucao. */
SDL_Surface *cores_compor_halo(SDL_Surface *molde);
/* Pontos que cintilam sobre o glitter; 'fase' 0 ou 1. */
SDL_Surface *cores_compor_cintilacao(SDL_Surface *molde,
                                     const CorCartucho *cor, int fase);

/* ---------- brilho no escuro ---------- */
/* Informa o brilho medio (0-255) do fundo atras dos cartuchos. Devolve a
   intensidade atual da luz (0 a 1), que muda em cerca de um segundo. Acende
   abaixo de 85 e so apaga acima de 105, para nao piscar. */
float cores_brilho_passo(float luminancia_fundo, Uint32 agora_ms);
float cores_brilho_atual(void);
void cores_brilho_reiniciar(void);

/* ---------- conversoes da roda de cores ---------- */
void cores_hsv_para_rgb(float h, float s, float v,
                        Uint8 *r, Uint8 *g, Uint8 *b);
void cores_rgb_para_hsv(Uint8 r, Uint8 g, Uint8 b,
                        float *h, float *s, float *v);

#endif
