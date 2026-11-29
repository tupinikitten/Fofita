#include "video_config.h"
#include "shader_manager.h"
#include <stdlib.h>
#include <errno.h>
#include <string.h>

void video_dmg_padroes(DmgAjustes ajustes[DMG_VARIANTES]) {
    if (!ajustes) return;
    for (int i=0;i<DMG_VARIANTES;++i) ajustes[i]=(DmgAjustes){20,62,34};
}
int video_dmg_validos(DmgAjustes a) {
    return a.ghost>=0 && a.ghost<=100 && a.grade>=0 && a.grade<=100 &&
           a.sombra>=0 && a.sombra<=100;
}
void video_config_padroes(VideoPrefs *p) {
    if (!p) return;
    p->escala = p->filtro = p->proporcao = 0;
    p->shader = SHADER_NENHUM;
    video_dmg_padroes(p->dmg);
}

static int numero(const char *texto, int *saida) {
    char *fim = NULL;
    errno = 0;
    long v = strtol(texto, &fim, 10);
    if (errno == ERANGE || fim == texto) return 0;
    if (*fim == '\r') ++fim;
    if (*fim == '\n') ++fim;
    if (*fim) return 0;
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
        static const char *const chaves[DMG_VARIANTES][3] = {
            {"video_dmg0_ghost=","video_dmg0_grade=","video_dmg0_sombra="},
            {"video_dmg1_ghost=","video_dmg1_grade=","video_dmg1_sombra="},
            {"video_dmg2_ghost=","video_dmg2_grade=","video_dmg2_sombra="}
        };
        for (int i=0;i<DMG_VARIANTES;++i) {
            int *campos[]={&p->dmg[i].ghost,&p->dmg[i].grade,&p->dmg[i].sombra};
            for (int j=0;j<3;++j) {
                size_t len=strlen(chaves[i][j]);
                if (!strncmp(linha,chaves[i][j],len)) {
                    if (numero(linha+len,&v) && v>=0 && v<=100) *campos[j]=v;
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
    for (int i=0;i<DMG_VARIANTES;++i) if (!video_dmg_validos(p->dmg[i])) return -1;
    if (fprintf(f, "video_escala=%d\nvideo_filtro=%d\nvideo_proporcao=%d\n",
                p->escala, p->filtro, p->proporcao) < 0) return -1;
    if (fprintf(f,"video_shader=%d\n",p->shader)<0) return -1;
    for (int i=0;i<DMG_VARIANTES;++i) {
        DmgAjustes a=p->dmg[i];
        if (fprintf(f,"video_dmg%d_ghost=%d\nvideo_dmg%d_grade=%d\nvideo_dmg%d_sombra=%d\n",
                    i,a.ghost,i,a.grade,i,a.sombra)<0) return -1;
    }
    return 0;
}
