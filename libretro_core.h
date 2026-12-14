#ifndef LIBRETRO_CORE_H
#define LIBRETRO_CORE_H

#include <stdbool.h>
#include <stddef.h>
#include "state_store.h"

/* Snapshot depois de retro_load_game. API de cheats presente nao garante
   que um determinado codigo de cheat sera aceito pelo nucleo. */
typedef struct {
    bool save_states_available;
    size_t save_state_bytes;
    bool save_ram_available;
    size_t save_ram_bytes;
    bool cheat_api_present;
} CoreCapabilities;

const CoreCapabilities *core_get_capabilities(void);
bool init_core(const char* core_path);
bool load_game(const char* game_path);
/* Mensagem fixa da ultima tentativa, sem caminhos; sobrevive ao fechamento. */
const char *core_start_error(void);
void run_core(void);
double core_frame_rate(void);
/* B2.2: chamadas somente na thread de emulacao, apos o primeiro quadro.
   Nunca alteram o jogo quando nao ha slot valido. */
StateIOResult core_save_state(unsigned slot);
StateIOResult core_load_state(unsigned slot);
/* Consulta integridade e disponibilidade sem aplicar o estado ao emulador.
   Usada pelo menu visual ao abrir a lista de slots. */
StateIOResult core_state_slot_status(unsigned slot);
bool core_state_file_path(unsigned slot, char *out, size_t cap);
bool core_state_thumbnail_path(unsigned slot, char *out, size_t cap);
/* Layouts DS: bits 0..7 = vertical, invertido, horizontal, horizontal
   invertido, superior, inferior, hibrido superior, hibrido inferior.
   Mascara zero / indice -1 indicam indisponibilidade. Thread de emulacao. */
unsigned core_ds_layout_mask(void);
int core_ds_layout_current(void);
bool core_ds_layout_set(unsigned index);
void unload_game(void);
void close_core(void);

#endif