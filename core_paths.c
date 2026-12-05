#include "core_paths.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/types.h>
#endif

#define CORE_PATH_MAX 1024
static char system_path[CORE_PATH_MAX];
static char save_path[CORE_PATH_MAX];
static char state_path[CORE_PATH_MAX];
static char config_path[CORE_PATH_MAX];

static bool ensure_directory(const char *path) {
    struct stat st;
    if(stat(path,&st)==0) return (st.st_mode&S_IFMT)==S_IFDIR;
#ifdef _WIN32
    if(_mkdir(path)!=0 && errno!=EEXIST) return false;
#else
    if(mkdir(path,0700)!=0 && errno!=EEXIST) return false;
#endif
    return stat(path,&st)==0 && (st.st_mode&S_IFMT)==S_IFDIR;
}

void core_paths_clear(void) {
    system_path[0]='\0';
    save_path[0]='\0';
    state_path[0]='\0';
    config_path[0]='\0';
}

bool core_paths_init(const char *root) {
    core_paths_clear();
    if(!root || !root[0]) return false;

    size_t n=strlen(root);
    const char *sep=(root[n-1]=='/' || root[n-1]=='\\') ? "" : "/";
    char sys[CORE_PATH_MAX],save[CORE_PATH_MAX],states[CORE_PATH_MAX];
    int a=snprintf(sys,sizeof(sys),"%s%ssystem",root,sep);
    int b=snprintf(save,sizeof(save),"%s%ssaves",root,sep);
    int c=snprintf(states,sizeof(states),"%s%sstates",root,sep);
    if(a<0 || b<0 || c<0 || (size_t)a>=sizeof(sys) ||
       (size_t)b>=sizeof(save) || (size_t)c>=sizeof(states))
        return false;
    if(!ensure_directory(sys) || !ensure_directory(save) ||
       !ensure_directory(states)) return false;

    memcpy(system_path,sys,(size_t)a+1);
    memcpy(save_path,save,(size_t)b+1);
    memcpy(state_path,states,(size_t)c+1);
    char cfg[CORE_PATH_MAX];
    int d=snprintf(cfg,sizeof(cfg),"%s%sconsole_configs",root,sep);
    /* Preferencias opcionais: falha nao impede SRAM ou emulacao. */
    if(d>=0 && (size_t)d<sizeof(cfg) && ensure_directory(cfg))
        memcpy(config_path,cfg,(size_t)d+1);
    return true;
}
const char *core_paths_system_dir(void) {
    return system_path[0] ? system_path : NULL;
}
const char *core_paths_save_dir(void) {
    return save_path[0] ? save_path : NULL;
}
const char *core_paths_state_dir(void) {
    return state_path[0] ? state_path : NULL;
}

/* Formato pequeno e versionado; nenhuma chave arbitraria ou caminho externo. */
static bool ds_config_file(char *out,size_t cap,const char *suffix) {
    if(!config_path[0]) return false;
    int n=snprintf(out,cap,"%s/melondsds.cfg%s",config_path,suffix);
    return n>=0 && (size_t)n<cap;
}
bool core_paths_ds_layout_load(unsigned *index) {
    char path[CORE_PATH_MAX], bytes[16];
    if(!index || !ds_config_file(path,sizeof(path),"")) return false;
    FILE *f=fopen(path,"rb");
    if(!f) return false;
    size_t n=fread(bytes,1,sizeof(bytes),f);
    bool ok=!ferror(f) && n==12 && memcmp(bytes,"v1\nlayout=",10)==0 &&
        bytes[10]>='0' && bytes[10]<='7' && bytes[11]=='\n';
    if(fclose(f)!=0) ok=false;
    if(ok) *index=(unsigned)(bytes[10]-'0');
    return ok;
}
bool core_paths_ds_layout_save(unsigned index) {
    char path[CORE_PATH_MAX],tmp[CORE_PATH_MAX];
    if(index>7 || !ds_config_file(path,sizeof(path),"") ||
       !ds_config_file(tmp,sizeof(tmp),".tmp")) return false;
    /* Exclusivo: nunca seguir um arquivo temporario preexistente. */
#ifdef _WIN32
    /* CRT MinGW/MSVCRT pode nao aceitar o modo C11 "x". */
    HANDLE file=CreateFileA(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,
                            FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE) return false;
    char bytes[]="v1\nlayout=0\n";
    bytes[10]=(char)('0'+index);
    DWORD written=0;
    bool ok=WriteFile(file,bytes,(DWORD)(sizeof(bytes)-1),&written,NULL)!=0 &&
            written==(DWORD)(sizeof(bytes)-1);
    if(ok && !FlushFileBuffers(file)) ok=false;
    if(!CloseHandle(file)) ok=false;
#else
    FILE *f=fopen(tmp,"wbx");
    if(!f) return false;
    bool ok=fprintf(f,"v1\nlayout=%u\n",index)==12;
    if(ok && fflush(f)!=0) ok=false;
    if(fclose(f)!=0) ok=false;
#endif
    if(ok) {
#ifdef _WIN32
        ok=MoveFileExA(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        ok=rename(tmp,path)==0;
#endif
    }
    if(!ok) remove(tmp);
    return ok;
}
