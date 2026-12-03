#ifndef FOFITA_THUMBNAIL_BMP_H
#define FOFITA_THUMBNAIL_BMP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <SDL2/SDL.h>

/* Dimensoes fixas do preview produzido por state_thumbnail_capture. */
#define FOFITA_THUMB_W 216
#define FOFITA_THUMB_H 122
#define FOFITA_THUMB_FILE_MAX (1024u * 1024u)

/* Preflight antes de qualquer decodificacao SDL de conteudo em disco.
   Testavel com headers artificiais, sem acessar arquivos/ROMs. */
bool thumbnail_bmp_header_valid(const unsigned char *header,
                                size_t header_len, uint64_t file_bytes);

/* Usa o mesmo SDL_RWops para conferir o header e decodificar (sem
   reabrir o pathname entre a checagem e o parser SDL). */
SDL_Surface *thumbnail_bmp_load_checked(const char *path);

#endif
