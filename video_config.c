#include "video_config.h"
#include "shader_manager.h"
#include <stdlib.h>
#include <string.h>

void video_config_padroes(VideoPrefs *p) {
    p->escala = p->filtro = p->proporcao = 0;
    p->shader = SHADER_NENHUM;
    for(int i=0;i<DMG_VARIANTES;++i) p->dmg[i]=(DmgAjustes)DMG_PADRAO;
}

static int numero(const char *texto, int *saida) {
    char *fim = NULL;
    long v = strtol(texto, &fim, 10);
    if (fim == texto || (*fim && *fim != '\r' && *fim != '\n')) return 0;
    if (v < -1000 || v > 1000) return 0;
    *saida = (int)v;
    return 1;
}

int video_config_ler_linha(VideoPrefs *p, const char *linha) {
    int v;
    if (!p || !linha) return 0;
    if (!strncmp(linha, "video_escala=", 13)) {
        if (numero(linha + 13, &v) && v >= 0 && v <= 2) p->escala = v;
    } else if (!strncmp(linha, "video_filtro=", 13)) {
        if (numero(linha + 13, &v) && v >= 0 && v < VIDEO_FILTRO_TOTAL) p->filtro = v;
    } else if (!strncmp(linha, "video_proporcao=", 16)) {
        /* Pixels quadrados (1), 4:3 legado (2) e adaptativo suspenso (3) migram para Original. */
        if (numero(linha + 16, &v)) p->proporcao = (v == VIDEO_PROP_CONVENCIONAL) ? v : VIDEO_PROP_ORIGINAL;
    } else if (!strncmp(linha, "video_shader=", 13)) {
        /* Valor desconhecido ou invalido desativa o shader. */
        if (numero(linha + 13, &v))
            p->shader = (v >= 0 && v < SHADER_TOTAL) ? v : SHADER_NENHUM;
        else p->shader = SHADER_NENHUM;
    } else {
        /* Chaves fixas por variante; rejeitar indices e valores externos. */
        for(int i=0;i<DMG_VARIANTES;++i) {
            const char *nomes[]={"ghost","grade","sombra"};
            int *campos[]={&p->dmg[i].ghost,&p->dmg[i].grade,&p->dmg[i].sombra};
            for(int j=0;j<3;++j) {
                char chave[48];
                snprintf(chave,sizeof(chave),"video_dmg%d_%s=",i,nomes[j]);
                size_t len=strlen(chave);
                if(!strncmp(linha,chave,len)) {
                    if(numero(linha+len,&v)&&v>=0&&v<=100) *campos[j]=v;
                    return 1;
                }
            }
        }
        return 0;
    }
    return 1;
}

int video_config_gravar(FILE *f, const VideoPrefs *p) {
    if (!f || !p) return -1;
    if (fprintf(f, "video_escala=%d\nvideo_filtro=%d\nvideo_proporcao=%d\n",
                p->escala, p->filtro, p->proporcao) < 0) return -1;
    if(fprintf(f,"video_shader=%d\n",p->shader)<0) return -1;
    for(int i=0;i<DMG_VARIANTES;++i) {
        DmgAjustes a=p->dmg[i];
        if(a.ghost<0||a.ghost>100||a.grade<0||a.grade>100||a.sombra<0||a.sombra>100) return -1;
        if(fprintf(f,"video_dmg%d_ghost=%d\nvideo_dmg%d_grade=%d\nvideo_dmg%d_sombra=%d\n",
                   i,a.ghost,i,a.grade,i,a.sombra)<0) return -1;
    }
    return 0;
}
