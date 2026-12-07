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

static bool console_config_dir(const char *root, char *out, size_t cap) {
    if(!root || !root[0]) return false;
    size_t n=strlen(root);
    const char *sep=(root[n-1]=='/' || root[n-1]=='\\') ? "" : "/";
    int length=snprintf(out,cap,"%s%sconsole_configs",root,sep);
    return length>=0 && (size_t)length<cap;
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
    /* Preferencias opcionais: falha nao impede SRAM ou emulacao. */
    if(console_config_dir(root,cfg,sizeof(cfg)) && ensure_directory(cfg))
        memcpy(config_path,cfg,strlen(cfg)+1);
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
static bool write_config(const char *path, const char *tmp, const char *bytes, size_t size) {
    /* Exclusivo: nunca seguir um arquivo temporario preexistente. */
#ifdef _WIN32
    /* CRT MinGW/MSVCRT pode nao aceitar o modo C11 "x". */
    HANDLE file=CreateFileA(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,
                            FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE) return false;
    DWORD written=0;
    bool ok=WriteFile(file,bytes,(DWORD)size,&written,NULL)!=0 &&
            written==(DWORD)size;
    if(ok && !FlushFileBuffers(file)) ok=false;
    if(!CloseHandle(file)) ok=false;
#else
    FILE *f=fopen(tmp,"wbx");
    if(!f) return false;
    bool ok=fwrite(bytes,1,size,f)==size;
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

bool core_paths_ds_layout_save(unsigned index) {
    char path[CORE_PATH_MAX],tmp[CORE_PATH_MAX];
    if(index>7 || !ds_config_file(path,sizeof(path),"") ||
       !ds_config_file(tmp,sizeof(tmp),".tmp")) return false;
    char bytes[]="v1\nlayout=0\n";
    bytes[10]=(char)('0'+index);
    return write_config(path,tmp,bytes,sizeof(bytes)-1);
}

static bool core_preference_file(const char *dir, const char *id, const char *suffix,
                                 char *out, size_t cap) {
    if(!id || !id[0]) return false;
    for(const char *p=id; *p; ++p)
        if((*p<'a' || *p>'z') && (*p<'0' || *p>'9')) return false;
    int length=snprintf(out,cap,"%s/core-%s.cfg%s",dir,id,suffix);
    return length>=0 && (size_t)length<cap;
}

bool core_paths_core_preference(const char *root, const char *console_id) {
    char dir[CORE_PATH_MAX],path[CORE_PATH_MAX],bytes[11];
    if(!console_config_dir(root,dir,sizeof(dir)) ||
       !core_preference_file(dir,console_id,"",path,sizeof(path))) return false;
    FILE *f=fopen(path,"rb");
    if(!f) return false;
    size_t n=fread(bytes,1,sizeof(bytes),f);
    bool alternate=!ferror(f) && n==10 && memcmp(bytes,"v1\ncore=1\n",10)==0;
    if(fclose(f)!=0) return false;
    return alternate;
}

bool core_paths_core_preference_save(const char *root, const char *console_id, bool alternate) {
    char dir[CORE_PATH_MAX],path[CORE_PATH_MAX],tmp[CORE_PATH_MAX];
    if(!console_config_dir(root,dir,sizeof(dir)) ||
       !core_preference_file(dir,console_id,"",path,sizeof(path)) ||
       !core_preference_file(dir,console_id,".tmp",tmp,sizeof(tmp)) ||
       !ensure_directory(dir)) return false;
    const char *bytes=alternate ? "v1\ncore=1\n" : "v1\ncore=0\n";
    return write_config(path,tmp,bytes,10);
}
