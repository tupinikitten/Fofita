#include "video_config.h"
#include "shader_manager.h"
#include <stdlib.h>
#include <errno.h>
#include <string.h>

void video_dmg_padroes(DmgAjustes ajustes[DMG_VARIANTES]) {
    if (!ajustes) return;
    for (int i=0;i<DMG_VARIANTES;++i) ajustes[i]=(DmgAjustes){20,62,34};
}
GbcAjustes video_gbc_padrao(int variante) {
    static const GbcAjustes padroes[GBC_VARIANTES]={
        {50,75,50,50},  /* Fiel */
        {55,50,30,30},  /* Nitido */
        {80,40,45,60}   /* Luz forte */
    };
    return padroes[variante>=0 && variante<GBC_VARIANTES?variante:0];
}
void video_gbc_padroes(GbcAjustes ajustes[GBC_VARIANTES]) {
    if (!ajustes) return;
    for (int i=0;i<GBC_VARIANTES;++i) ajustes[i]=video_gbc_padrao(i);
}
void video_config_padroes(VideoPrefs *p) {
    if (!p) return;
    p->escala = p->filtro = p->proporcao = 0;
    p->shader = SHADER_NENHUM;
    video_dmg_padroes(p->dmg);
    p->gbc_variante = 0;
    video_gbc_padroes(p->gbc);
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
    } else if (!strncmp(linha, "video_gbc_variante=", 19)) {
        if (numero(linha + 19, &v) && v >= 0 && v < GBC_VARIANTES) p->gbc_variante = v;
    } else if (!strncmp(linha, "video_gbc", 9) && linha[9] >= '0' && linha[9] < '0' + GBC_VARIANTES &&
               linha[10] == '_') {
        static const char *const campos_nome[4] = {"luz=","cor=","grade=","transl="};
        int i = linha[9] - '0';
        int *campos[4] = {&p->gbc[i].luz,&p->gbc[i].cor,&p->gbc[i].grade,&p->gbc[i].transl};
        for (int j=0;j<4;++j) {
            size_t len = strlen(campos_nome[j]);
            if (!strncmp(linha + 11, campos_nome[j], len)) {
                if (numero(linha + 11 + len, &v) && v >= 0 && v <= 100) *campos[j] = v;
                return 1;
            }
        }
        return 0;
    } else {
        static const char *const chaves[DMG_VARIANTES][3] = {
            {"video_dmg0_ghost=","video_dmg0_grade=","video_dmg0_sombra="},
            {"video_dmg1_ghost=","video_dmg1_grade=","video_dmg1_sombra="},
            {"video_dmg2_ghost=","video_dmg2_grade=","video_dmg2_sombra="},
            {"video_dmg3_ghost=","video_dmg3_grade=","video_dmg3_sombra="}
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
    for (int i=0;i<GBC_VARIANTES;++i) if (!video_gbc_validos(p->gbc[i])) return -1;
    if (p->gbc_variante < 0 || p->gbc_variante >= GBC_VARIANTES) return -1;
    if (fprintf(f, "video_escala=%d\nvideo_filtro=%d\nvideo_proporcao=%d\n",
                p->escala, p->filtro, p->proporcao) < 0) return -1;
    if (fprintf(f,"video_shader=%d\n",p->shader)<0) return -1;
    for (int i=0;i<DMG_VARIANTES;++i) {
        DmgAjustes a=p->dmg[i];
        if (fprintf(f,"video_dmg%d_ghost=%d\nvideo_dmg%d_grade=%d\nvideo_dmg%d_sombra=%d\n",
                    i,a.ghost,i,a.grade,i,a.sombra)<0) return -1;
    }
    if (fprintf(f,"video_gbc_variante=%d\n",p->gbc_variante)<0) return -1;
    for (int i=0;i<GBC_VARIANTES;++i) {
        GbcAjustes a=p->gbc[i];
        if (fprintf(f,"video_gbc%d_luz=%d\nvideo_gbc%d_cor=%d\nvideo_gbc%d_grade=%d\nvideo_gbc%d_transl=%d\n",
                    i,a.luz,i,a.cor,i,a.grade,i,a.transl)<0) return -1;
    }
    return 0;
}
