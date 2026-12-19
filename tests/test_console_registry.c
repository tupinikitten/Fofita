#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../console_registry.h"
#include "../app_paths.h"

static const ConsoleConfig *find_id(const char *id) {
    size_t count=0;
    const ConsoleConfig *all=console_registry_get_all(&count);
    for(size_t i=0; i<count; ++i)
        if(strcmp(all[i].id,id)==0) return &all[i];
    return NULL;
}

static int png_size(const char *caminho, int *w, int *h) {
    static const unsigned char assinatura[8] = {0x89,'P','N','G','\r','\n',0x1a,'\n'};
    unsigned char cab[24];
    FILE *f = fopen(caminho, "rb");
    if(!f) return 0;
    if(fread(cab, 1, sizeof(cab), f) != sizeof(cab)) { fclose(f); return 0; }
    fclose(f);
    if(memcmp(cab, assinatura, sizeof(assinatura))) return 0;
    if(cab[12] != 'I' || cab[13] != 'H' || cab[14] != 'D' || cab[15] != 'R') return 0;
    *w = (cab[16] << 24) | (cab[17] << 16) | (cab[18] << 8) | cab[19];
    *h = (cab[20] << 24) | (cab[21] << 16) | (cab[22] << 8) | cab[23];
    return *w > 0 && *h > 0;
}

static void caminho_camada(const char *molde, const char *nome, char *saida,
                           size_t tamanho) {
    const char *barra = strrchr(molde, '/');
    assert(barra);
    int n = snprintf(saida, tamanho, "%.*s%s", (int)(barra - molde + 1), molde, nome);
    assert(n > 0 && (size_t)n < tamanho);
}

static void verificar_camada(const ConsoleConfig *c, const char *nome,
                             int esperada) {
    char caminho[256];
    int w = 0, h = 0;
    caminho_camada(c->caminho_molde, nome, caminho, sizeof(caminho));
    int existe = png_size(caminho, &w, &h);
    assert(existe == esperada);
    if(esperada) assert(w == c->molde_w && h == c->molde_h);
}
int main(void) {
    size_t count=0;
    const ConsoleConfig *all=console_registry_get_all(&count);
    assert(all);
    assert(count==14);
    assert(!find_id("arcade"));
    assert(!find_id("neogeo"));

    const ConsoleConfig *gb=find_id("gb");
    const ConsoleConfig *gbc=find_id("gbc");
    const ConsoleConfig *nes=find_id("nes");
    assert(gb && gbc && nes);
    assert(gb!=gbc);
    assert(gb->caminho_core && gbc->caminho_core && nes->caminho_core);
    assert(strcmp(gb->caminho_core,"cores/gambatte_libretro.dll")==0);
    assert(strcmp(gbc->caminho_core,gb->caminho_core)==0);
    assert(strcmp(nes->caminho_core,"cores/fceumm_libretro.dll")==0);
    assert(strcmp(gb->pasta_roms,"roms/gb")==0);
    assert(strcmp(gbc->pasta_roms,"roms/gbc")==0);
    assert(console_registry_find_by_extension(".gb")==gb);
    assert(console_registry_find_by_extension(".dmg")==gb);
    assert(console_registry_find_by_extension(".gbc")==gbc);
    assert(console_registry_find_by_extension(".GBC")==gbc);
    assert(console_registry_find_by_extension(".GB")==gb);
    assert(console_registry_find_by_extension(".nes")==nes);
    assert(!console_registry_find_by_extension(".zip"));

    const ConsoleConfig *gba=find_id("gba");
    assert(gba && gba->caminho_core);
    assert(strcmp(gba->caminho_core,"cores/mgba_libretro.dll")==0);
    assert(strcmp(gba->pasta_roms,"roms/gba")==0);
    assert(console_registry_find_by_extension(".gba")==gba);
    assert(console_registry_find_by_extension(".GBA")==gba);
    assert(!console_registry_find_by_extension(".gba.exe"));
    const ConsoleConfig *snes=find_id("snes");
    assert(snes && snes->caminho_core);
    assert(strcmp(snes->caminho_core,"cores/snes9x_libretro.dll")==0);
    assert(strcmp(snes->pasta_roms,"roms/snes")==0);
    assert(console_registry_find_by_extension(".sfc")==snes);
    assert(console_registry_find_by_extension(".SMC")==snes);
    assert(!console_registry_find_by_extension(".sfc.exe"));
    const ConsoleConfig *n64=find_id("n64");
    assert(n64 && n64->caminho_core);
    assert(strcmp(n64->caminho_core,"cores/mupen64plus_next_libretro.dll")==0);
    assert(strcmp(n64->pasta_roms,"roms/n64")==0);
    assert(console_registry_find_by_extension(".z64")==n64);
    assert(console_registry_find_by_extension(".N64")==n64);
    assert(console_registry_find_by_extension(".v64")==n64);
    assert(!console_registry_find_by_extension(".z64.exe"));
    const ConsoleConfig *nds=find_id("nds");
    assert(nds && nds->caminho_core);
    assert(strcmp(nds->caminho_core,"cores/melondsds_libretro.dll")==0);
    assert(strcmp(nds->pasta_roms,"roms/nds")==0);
    assert(console_registry_find_by_extension(".nds")==nds);
    assert(console_registry_find_by_extension(".NDS")==nds);
    assert(!console_registry_find_by_extension(".nds.exe"));
    assert(!console_registry_find_by_extension(".dsi"));

    const char *sega_ids[]={"sms","gamegear","genesis","dreamcast"};
    for(size_t i=0; i<sizeof(sega_ids)/sizeof(sega_ids[0]); ++i) {
        const ConsoleConfig *system=find_id(sega_ids[i]);
        assert(system && system->familia && strcmp(system->familia,"Sega")==0);
    }
    assert(strcmp(snes->core_legado,"cores/bsnes_libretro.dll")==0);
    assert(strcmp(n64->core_legado,"cores/n64emu_libretro.dll")==0);
    assert(strcmp(nes->core_alternativo,"cores/nestopia_libretro.dll")==0);
    assert(strcmp(gb->core_alternativo,"cores/sameboy_libretro.dll")==0);
    assert(strcmp(gbc->core_alternativo,gb->core_alternativo)==0);
    assert(strcmp(gba->core_alternativo,"cores/gpsp_libretro.dll")==0);
    assert(strcmp(snes->core_alternativo,"cores/snes9x2005_libretro.dll")==0);
    assert(strcmp(find_id("genesis")->core_alternativo,"cores/picodrive_libretro.dll")==0);
    assert(strcmp(find_id("sms")->caminho_core,find_id("gamegear")->caminho_core)==0);
    assert(strcmp(find_id("sms")->caminho_core,find_id("genesis")->caminho_core)==0);
    for(size_t i=0; i<count; ++i)
        assert(all[i].caminho_core);

    /* Moldes, areas de etiqueta e regimen de materiais medidos nos PNGs. */
    struct {
        const char *id, *molde;
        int w, h, ox, oy, lw, lh, rb, rt, solidos, camadas;
    } esperado[] = {
        {"atari2600", "assets/atari2600/body/cartridge_base.png", 393,484, 30,34,333,420, 6,5, 1, 0},
        {"nes",       "assets/nes/body/cartridge_base.png",       730,835, 301,30,321,517, 9,0, 0, 1},
        {"snes",      "assets/snes/body/cartridge_base.png",      699,456, 132,8,438,258, 15,0, 0, 1},
        {"gb",        "assets/gb/body/cartridge_base.png",        730,835, 119,254,492,433, 18,18, 0, 1},
        {"gbc",       "assets/gbc/body/cartridge_base.png",       730,835, 131,282,468,428, 19,19, 0, 1},
        {"gba",       "assets/gba/body/cartridge_base.png",       598,326, 82,75,433,204, 11,11, 0, 1},
        {"n64",       "assets/n64/body/cartridge_base.png",       494,321, 120,28,254,268, 12,29, 0, 1},
        {"nds",       "assets/nds/body/cartridge_base.png",       588,625, 55,35,479,513, 30,15, 0, 1},
        {"gamegear",  "assets/gamegear/body/cartridge_base.png",  562,574, 52,110,457,336, 12,47, 1, 0},
        {"genesis",   "assets/genesis/body/cartridge_base.png",   745,483, 111,0,523,425, 14,0, 1, 0}
    };
    for(size_t i=0; i<sizeof(esperado)/sizeof(esperado[0]); ++i) {
        const ConsoleConfig *c = find_id(esperado[i].id);
        assert(c && c->caminho_molde);
        assert(strcmp(c->caminho_molde, esperado[i].molde)==0);
        assert(c->molde_w==esperado[i].w && c->molde_h==esperado[i].h);
        assert(c->off_x==esperado[i].ox && c->off_y==esperado[i].oy);
        assert(c->label_w==esperado[i].lw && c->label_h==esperado[i].lh);
        assert(c->raio_cantos_inferiores==esperado[i].rb);
        assert(c->raio_cantos_superiores==esperado[i].rt);
        assert(c->somente_materiais_solidos==esperado[i].solidos);
        /* Capas de todo console com molde ficam em labels/<id>. */
        char pasta[64];
        snprintf(pasta, sizeof(pasta), "labels/%s", c->id);
        assert(c->pasta_capas && strcmp(c->pasta_capas, pasta)==0);
        /* Somente o DS e reduzido na tela (70%). */
        assert(console_escala_cartucho(c) == (strcmp(c->id,"nds")==0 ? 0.7f : 1.0f));
        assert(c->off_x>=0 && c->off_y>=0 && c->label_w>0 && c->label_h>0);
        assert(c->off_x+c->label_w<=c->molde_w);
        assert(c->off_y+c->label_h<=c->molde_h);
        int w = 0, h = 0;
        assert(png_size(c->caminho_molde, &w, &h));
        assert(w == c->molde_w && h == c->molde_h);
        verificar_camada(c, "cartridge_back.png", esperado[i].camadas);
        verificar_camada(c, "cartridge_chipset.png", esperado[i].camadas);
    }
    /* Mega Drive e Genesis usam o mesmo molde; sem molde, sem etiqueta. */
    assert(!find_id("sms")->caminho_molde);
    assert(!find_id("ps1")->caminho_molde);
    assert(!find_id("psp")->caminho_molde);
    assert(!find_id("dreamcast")->caminho_molde);

    /* Sentinelas descartaveis; a descoberta nao executa DLLs.
       Apenas no ambiente de teste, sem sobrescrever arquivos existentes. */
    assert(app_enter_install_directory());
#ifdef _WIN32
    assert(!app_core_absolute_path("cores/../bad.dll"));
    assert(!app_core_absolute_path("cores/sub/bad.dll"));
    assert(!app_core_absolute_path("bad.dll"));
    assert(!app_core_absolute_path("cores/bad.exe"));
    wchar_t *full=app_core_absolute_path("cores/test_registry_main.dll");
    assert(full);
    free(full);
#endif
    const char principal[]="cores/test_registry_main.dll";
    const char alternativo[]="cores/test_registry_alt.dll";
    const char legado[]="cores/test_registry_legacy.dll";
    const char *fixtures[]={principal,alternativo,legado};
    for(size_t i=0;i<3;++i) {
        FILE *f=fopen(fixtures[i],"rb");
        assert(!f);
        f=fopen(fixtures[i],"wb");
        assert(f && fputs("test only",f)>=0 && fclose(f)==0);
    }
    ConsoleConfig prova={0};
    assert(!console_registry_esta_ativo(&prova));
    prova.caminho_core=".";
    assert(!console_registry_esta_ativo(&prova));
    prova.caminho_core=NULL;
    prova.core_legado=legado;
    assert(console_registry_core_instalado(&prova)==prova.core_legado);
    prova.core_alternativo=alternativo;
    assert(console_registry_core_instalado(&prova)==prova.core_alternativo);
    prova.caminho_core=principal;
    assert(console_registry_core_instalado(&prova)==prova.caminho_core);
    assert(console_registry_core_preferido(&prova,false)==principal);
    assert(console_registry_core_preferido(&prova,true)==alternativo);
    prova.core_alternativo=NULL;
    assert(console_registry_core_preferido(&prova,true)==principal);
    prova.caminho_core=NULL;
    assert(console_registry_core_preferido(&prova,true)==legado);
    for(size_t i=0;i<3;++i) assert(remove(fixtures[i])==0);
    /* Todo console tem arte de cabecalho (ui/consoles/<id>_icon.png). */
    static const char *const ids_icone[]={"atari2600","nes","snes","gb","gbc","gba","n64",
        "nds","sms","gamegear","genesis","ps1","psp","dreamcast"};
    for(size_t i=0;i<sizeof(ids_icone)/sizeof(ids_icone[0]);++i) {
        const ConsoleConfig *c=find_id(ids_icone[i]);
        assert(c && c->caminho_icone);
        FILE *f=fopen(c->caminho_icone,"rb");
        assert(f);
        if(f) fclose(f);
    }
    puts("B1: registro e selecao de cores OK");
    return 0;
}
