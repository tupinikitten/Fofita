#ifndef FOFITA_APP_PATHS_H
#define FOFITA_APP_PATHS_H

#include <stdbool.h>
#ifdef _WIN32
#include <windows.h>
#include <wchar.h>
#include <stdlib.h>

/* O loader Libretro abre cores ao lado do executavel. Fixar a mesma raiz
   para os caminhos relativos de ROMs, menu, assets e preferencias locais,
   inclusive quando o app e iniciado por um atalho com outro "Iniciar em". */
static inline bool app_enter_install_directory(void) {
    const DWORD capacity = 32768;
    wchar_t *path = calloc(capacity, sizeof(*path));
    if (!path) return false;
    DWORD len = GetModuleFileNameW(NULL, path, capacity);
    bool ok = false;
    if (len && len < capacity) {
        wchar_t *separator = wcsrchr(path, L'\\');
        if (separator) {
            /* Manter a barra para suportar inclusive a raiz de uma unidade. */
            separator[1] = L'\0';
            ok = SetCurrentDirectoryW(path) != 0;
        }
    }
    free(path);
    return ok;
}
#else
/* A previa Linux continua usando a raiz de assets do ambiente de teste. */
static inline bool app_enter_install_directory(void) { return true; }
#endif
#endif
