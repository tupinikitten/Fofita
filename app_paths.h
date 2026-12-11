#ifndef FOFITA_APP_PATHS_H
#define FOFITA_APP_PATHS_H

#include <stdbool.h>
#ifdef _WIN32
#include <windows.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>

/* Fonte unica para a descoberta e o carregamento: apenas DLLs cadastradas
   diretamente em cores/, ao lado do executavel, sem busca por CWD/PATH. */
static inline wchar_t *app_core_absolute_path(const char *path) {
    if (!path || strncmp(path,"cores/",6)!=0) return NULL;
    const char *nome=path+6;
    size_t n=strlen(nome);
    if(n<5 || n>128 || strcmp(nome+n-4,".dll")!=0) return NULL;
    for(size_t i=0;i<n-4;++i) {
        unsigned char c=(unsigned char)nome[i];
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
             (c>='0'&&c<='9')||c=='_'||c=='-')) return NULL;
    }
    wchar_t *full=calloc(32768,sizeof(*full));
    if(!full) return NULL;
    DWORD len=GetModuleFileNameW(NULL,full,32768);
    wchar_t *sep=(len && len<32768)?wcsrchr(full,L'\\'):NULL;
    if(!sep || (size_t)(sep-full)+7+n>=32768) { free(full); return NULL; }
    wchar_t *dst=sep+1;
    const wchar_t prefix[]=L"cores\\";
    for(size_t i=0;i<6;++i) *dst++=prefix[i];
    for(size_t i=0;i<=n;++i) *dst++=(wchar_t)(unsigned char)nome[i];
    return full;
}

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
