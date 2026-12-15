#include "game_favorites.h"
#include "config_atomica.h"
#include <errno.h>

#define FAVORITES_LIMIT 8192
#define FAVORITE_PATH_SIZE 1024

static char *roms[FAVORITES_LIMIT];
static size_t total;
static char *filename;
static bool writable;

static bool valid_rom(const char *path) {
    return path && strncmp(path,"roms/",5)==0 && path[5] &&
        strlen(path)<FAVORITE_PATH_SIZE && !strpbrk(path,"\r\n");
}

static size_t position(const char *path) {
    size_t first=0, last=total;
    while(first<last) {
        size_t mid=first+(last-first)/2;
        if(strcmp(roms[mid],path)<0) first=mid+1;
        else last=mid;
    }
    return first;
}

static int compare(const void *a,const void *b) {
    return strcmp(*(char *const *)a,*(char *const *)b);
}

void game_favorites_close(void) {
    for(size_t i=0;i<total;++i) free(roms[i]);
    free(filename);
    filename=NULL;
    total=0;
    writable=false;
}

bool game_favorites_load(const char *file) {
    game_favorites_close();
    if(!file || !file[0]) return false;
    filename=strdup(file);
    if(!filename) return false;
    FILE *f=fopen(filename,"rb");
    if(!f) {
        writable=errno==ENOENT;
        return writable;
    }
    char line[FAVORITE_PATH_SIZE+2];
    bool ok=true;
    while(fgets(line,sizeof(line),f)) {
        char *end=strchr(line,'\n');
        if(!end) { ok=false; break; }
        if(end>line && end[-1]=='\r') --end;
        *end='\0';
        if(!valid_rom(line) || total==FAVORITES_LIMIT) { ok=false; break; }
        char *path=strdup(line);
        if(!path) { ok=false; break; }
        roms[total++]=path;
    }
    if(ferror(f)) ok=false;
    if(fclose(f)!=0) ok=false;
    if(!ok) {
        game_favorites_close();
        return false;
    }
    qsort(roms,total,sizeof(*roms),compare);
    size_t n=0;
    for(size_t i=0;i<total;++i) {
        if(n && strcmp(roms[n-1],roms[i])==0) free(roms[i]);
        else roms[n++]=roms[i];
    }
    total=n;
    writable=true;
    return true;
}

bool game_favorites_contains(const char *rom) {
    if(!rom) return false;
    size_t i=position(rom);
    return i<total && strcmp(roms[i],rom)==0;
}

bool game_favorites_toggle(const char *rom) {
    if(!writable || !valid_rom(rom)) return false;
    size_t i=position(rom);
    bool remove_entry=i<total && strcmp(roms[i],rom)==0;
    if(!remove_entry && total==FAVORITES_LIMIT) return false;
    char *added=remove_entry?NULL:strdup(rom);
    if(!remove_entry && !added) return false;

    char *temp=NULL;
    FILE *f=config_abrir(filename,&temp);
    if(!f) { free(added); return false; }
    bool ok=true;
    for(size_t j=0;j<total && ok;++j) {
        if(j==i) {
            if(remove_entry) continue;
            ok=fprintf(f,"%s\n",added)>=0;
        }
        if(ok) ok=fprintf(f,"%s\n",roms[j])>=0;
    }
    if(ok && i==total) ok=fprintf(f,"%s\n",added)>=0;
    if(!config_finalizar(f,temp,filename,ok)) { free(added); return false; }

    if(remove_entry) {
        free(roms[i]);
        --total;
        memmove(roms+i,roms+i+1,(total-i)*sizeof(*roms));
    } else {
        memmove(roms+i+1,roms+i,(total-i)*sizeof(*roms));
        roms[i]=added;
        ++total;
    }
    return true;
}
