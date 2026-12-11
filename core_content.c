#include "core_content.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void core_content_release(CoreContent *content) {
    if(!content) return;
    free(content->data);
    free(content->path);
    *content=(CoreContent){0};
}

bool core_content_open(CoreContent *out, const char *path, bool need_fullpath, size_t max_bytes) {
    if(!out || out->path || out->data || out->size || !path || !path[0])
        return false;

    FILE *file=fopen(path,"rb");
    if(!file) return false;

    CoreContent prepared={0};
    size_t len=strlen(path);
    prepared.path=(char*)malloc(len+1);
    if(!prepared.path) goto error;
    memcpy(prepared.path,path,len+1);

    long file_size = 0;
    if(!need_fullpath || max_bytes) {
        /* Verificar o limite antes de alocar ou entregar o arquivo ao core. */
        if(fseek(file,0,SEEK_END)!=0) goto error;
        file_size=ftell(file);
        if(file_size<=0 || (max_bytes && (size_t)file_size>max_bytes) ||
           fseek(file,0,SEEK_SET)!=0) goto error;
    } else if(fgetc(file)==EOF) {
        /* Cores fullpath podem usar imagens grandes; evitar ftell de 32 bits. */
        goto error;
    }

    if(!need_fullpath) {
        prepared.size=(size_t)file_size;
        prepared.data=malloc(prepared.size);
        if(!prepared.data) goto error;
        if(fread(prepared.data,1,prepared.size,file)!=prepared.size) goto error;
    }

    fclose(file);
    *out=prepared;
    return true;

error:
    fclose(file);
    core_content_release(&prepared);
    return false;
}
