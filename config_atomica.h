#ifndef CONFIG_ATOMICA_H
#define CONFIG_ATOMICA_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#else
#include <unistd.h>
#endif

/* Temporario exclusivo no mesmo diretorio; nunca truncar o destino
   antes de concluir a escrita. Chamador deve finalizar mesmo em erro. */
static inline FILE *config_abrir(const char *destino,char **temp) {
    *temp=NULL;
    if(!destino || !*destino) return NULL;
    size_t n=strlen(destino);
    if(n>4096) return NULL;
    char *p=malloc(n+32);
    if(!p) return NULL;
    memcpy(p,destino,n);
    memcpy(p+n,".tmp.XXXXXX",12);
#ifdef _WIN32
    if(_mktemp_s(p,n+32)!=0) { free(p); return NULL; }
    int fd=_open(p,_O_CREAT|_O_EXCL|_O_WRONLY|_O_BINARY,_S_IREAD|_S_IWRITE);
    if(fd<0) { free(p); return NULL; }
    FILE *f=_fdopen(fd,"wb");
    if(!f) { _close(fd); remove(p); free(p); return NULL; }
#else
    int fd=mkstemp(p);
    if(fd<0) { free(p); return NULL; }
    FILE *f=fdopen(fd,"wb");
    if(!f) { close(fd); remove(p); free(p); return NULL; }
#endif
    *temp=p;
    return f;
}
static inline int config_finalizar(FILE *f,char *temp,const char *destino,int ok) {
    if(ferror(f) || fflush(f)!=0) ok=0;
    if(ok) {
#ifdef _WIN32
        if(_commit(_fileno(f))!=0) ok=0;
#else
        if(fsync(fileno(f))!=0) ok=0;
#endif
    }
    if(fclose(f)!=0) ok=0;
    if(ok) {
#ifdef _WIN32
        if(!MoveFileExA(temp,destino,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) ok=0;
#else
        if(rename(temp,destino)!=0) ok=0;
#endif
    }
    if(!ok) remove(temp);
    free(temp);
    return ok;
}
#endif
