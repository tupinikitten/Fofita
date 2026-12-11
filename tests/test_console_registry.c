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
    puts("B1: registro e selecao de cores OK");
    return 0;
}
