#include "console_registry.h"
#include "app_paths.h"
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>

#define EXT_LIST(name, ...) static const char *const name[] = { __VA_ARGS__ }

EXT_LIST(ext_atari2600, ".a26", ".bin", ".rom");
EXT_LIST(ext_nes, ".nes", ".unf", ".unif");
EXT_LIST(ext_snes, ".sfc", ".smc");
EXT_LIST(ext_gb, ".gb", ".dmg");
EXT_LIST(ext_gbc, ".gbc");
EXT_LIST(ext_gba, ".gba");
EXT_LIST(ext_n64, ".z64", ".n64", ".v64");
EXT_LIST(ext_ds, ".nds");
EXT_LIST(ext_sms, ".sms");
EXT_LIST(ext_gamegear, ".gg");
EXT_LIST(ext_genesis, ".md", ".gen", ".bin");
EXT_LIST(ext_ps1, ".cue", ".chd", ".pbp", ".iso");
EXT_LIST(ext_psp, ".iso", ".cso", ".pbp");
EXT_LIST(ext_dreamcast, ".cdi", ".gdi", ".chd");

/*
 * Moldes e areas de etiqueta medidos nos PNGs fornecidos (assets/<id>/body).
 * molde_w/molde_h DEVEM ser o tamanho real do PNG; off_x/off_y/label_w/label_h
 * sao medidos nesse mesmo PNG. As camadas cartridge_back.png e
 * cartridge_chipset.png, quando existem, tem obrigatoriamente esse tamanho.
 * Mega Drive e Genesis compartilham o mesmo molde (assets/genesis/body).
 * Atari 2600, Game Gear e Genesis so tem a frente: nao aceitam materiais que
 * dependem do verso/placa (translucido, glitter e brilha no escuro).
 * SMS, PS1, PSP e Dreamcast seguem sem molde, para nao exibir cartucho errado.
 * pasta_roms usa subpastas por sistema; a leitura tambem aceita ROMs antigas
 * diretamente em roms/.
 * GB e GBC utilizam a mesma DLL Gambatte, mas ROMs e navegacao continuam
 * separados. Ambos requerem um core instalado para iniciar um jogo.
 *
 * "Sega" agrupa Master System, Game Gear, Mega Drive/Genesis e Dreamcast
 * para a futura navegacao. Cada sistema preserva ROMs e core proprios:
 * a familia NAO e um unico emulador. A UI ainda navega sistemas individuais.
 */
static const ConsoleConfig consoles[] = {
    {"atari2600", "Atari 2600", ext_atari2600, sizeof(ext_atari2600)/sizeof(ext_atari2600[0]), "roms/atari2600", "labels/atari2600", "assets/atari2600/body/cartridge_base.png", 393,484, 30,34,333,420, CAPA_AUTO, 6, "cores/stella_libretro.dll", "ui/consoles/atari_icon.png", NULL, NULL, NULL, NULL, NULL, 5, 1, 0},
    /* Coordenadas medidas no proprio molde (730x835). A etiqueta do NES ocupa
       x=301..622, y=30..547; cantos inferiores do rebaixo com raio ~9 px. */
    {"nes", "Nintendo Entertainment System", ext_nes, sizeof(ext_nes)/sizeof(ext_nes[0]), "roms/nes", "labels/nes", "assets/nes/body/cartridge_base.png", 730,835, 301,30,321,517, CAPA_AUTO, 9, "cores/fceumm_libretro.dll", "ui/consoles/nes_icon.png", NULL, "cores/nestopia_libretro.dll", NULL, "FCEUmm", "Nestopia UE", 0, 0, 0},
    {"snes", "Super Nintendo", ext_snes, sizeof(ext_snes)/sizeof(ext_snes[0]), "roms/snes", "labels/snes", "assets/snes/body/cartridge_base.png", 699,456, 132,8,438,258, CAPA_AUTO, 15, "cores/snes9x_libretro.dll", "ui/consoles/snes_icon.png", NULL, "cores/snes9x2005_libretro.dll", "cores/bsnes_libretro.dll", "Snes9x", "Snes9x 2005", 0, 0, 0},
    {"gb", "Game Boy", ext_gb, sizeof(ext_gb)/sizeof(ext_gb[0]), "roms/gb", "labels/gb", "assets/gb/body/cartridge_base.png", 730,835, 119,254,492,433, CAPA_AUTO, 18, "cores/gambatte_libretro.dll", "ui/consoles/gb_icon.png", NULL, "cores/sameboy_libretro.dll", NULL, "Gambatte", "SameBoy", 18, 0, 0},
    {"gbc", "Game Boy Color", ext_gbc, sizeof(ext_gbc)/sizeof(ext_gbc[0]), "roms/gbc", "labels/gbc", "assets/gbc/body/cartridge_base.png", 730,835, 131,282,468,428, CAPA_AUTO, 19, "cores/gambatte_libretro.dll", "ui/consoles/gbc_icon.png", NULL, "cores/sameboy_libretro.dll", NULL, "Gambatte", "SameBoy", 19, 0, 0},
    {"gba", "Game Boy Advance", ext_gba, sizeof(ext_gba)/sizeof(ext_gba[0]), "roms/gba", "labels/gba", "assets/gba/body/cartridge_base.png", 598,326, 82,75,433,204, CAPA_AUTO, 11, "cores/mgba_libretro.dll", "ui/consoles/gba_icon.png", NULL, "cores/gpsp_libretro.dll", NULL, "mGBA", "gpSP", 11, 0, 0},
    {"n64", "Nintendo 64", ext_n64, sizeof(ext_n64)/sizeof(ext_n64[0]), "roms/n64", "labels/n64", "assets/n64/body/cartridge_base.png", 494,321, 120,28,254,268, CAPA_AUTO, 12, "cores/mupen64plus_next_libretro.dll", "ui/consoles/n64_icon.png", NULL, NULL, "cores/n64emu_libretro.dll", NULL, NULL, 29, 0, 0},
    {"nds", "Nintendo DS", ext_ds, sizeof(ext_ds)/sizeof(ext_ds[0]), "roms/nds", "labels/nds", "assets/nds/body/cartridge_base.png", 588,625, 55,35,479,513, CAPA_AUTO, 30, "cores/melondsds_libretro.dll", "ui/consoles/ds_icon.png", NULL, NULL, NULL, NULL, NULL, 15, 0, 70},
    {"sms", "Master System", ext_sms, sizeof(ext_sms)/sizeof(ext_sms[0]), "roms/sms", "assets/sms", NULL, 400,400, 0,0,0,0, CAPA_CONTAIN, 0, "cores/genesis_plus_gx_libretro.dll", "ui/consoles/sms_icon.png", "Sega", NULL, NULL, NULL, NULL, 0, 0, 0},
    {"gamegear", "Game Gear", ext_gamegear, sizeof(ext_gamegear)/sizeof(ext_gamegear[0]), "roms/gamegear", "labels/gamegear", "assets/gamegear/body/cartridge_base.png", 562,574, 52,110,457,336, CAPA_AUTO, 12, "cores/genesis_plus_gx_libretro.dll", "ui/consoles/gamegear_icon.png", "Sega", NULL, NULL, NULL, NULL, 47, 1, 0},
    {"genesis", "Mega Drive / Genesis", ext_genesis, sizeof(ext_genesis)/sizeof(ext_genesis[0]), "roms/genesis", "labels/genesis", "assets/genesis/body/cartridge_base.png", 745,483, 111,0,523,425, CAPA_AUTO, 14, "cores/genesis_plus_gx_libretro.dll", "ui/consoles/genesis_icon.png", "Sega", "cores/picodrive_libretro.dll", NULL, "Genesis Plus GX", "PicoDrive", 0, 1, 0},
    {"ps1", "PlayStation", ext_ps1, sizeof(ext_ps1)/sizeof(ext_ps1[0]), "roms/ps1", "assets/ps1", NULL, 400,400, 0,0,0,0, CAPA_CONTAIN, 0, "cores/pcsx_rearmed_libretro.dll", "ui/consoles/ps1_icon.png", NULL, NULL, NULL, NULL, NULL, 0, 0, 0},
    {"psp", "PlayStation Portable", ext_psp, sizeof(ext_psp)/sizeof(ext_psp[0]), "roms/psp", "assets/psp", NULL, 400,400, 0,0,0,0, CAPA_CONTAIN, 0, "cores/ppsspp_libretro.dll", "ui/consoles/psp_icon.png", NULL, NULL, NULL, NULL, NULL, 0, 0, 0},
    {"dreamcast", "Dreamcast", ext_dreamcast, sizeof(ext_dreamcast)/sizeof(ext_dreamcast[0]), "roms/dreamcast", "assets/dreamcast", NULL, 400,400, 0,0,0,0, CAPA_CONTAIN, 0, "cores/flycast_libretro.dll", "ui/consoles/dreamcast_icon.png", "Sega", NULL, NULL, NULL, NULL, 0, 0, 0},
};

static int equals_ignore_case(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        char ca = *a++, cb = *b++;
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return 0;
    }
    return *a == '\0' && *b == '\0';
}

const ConsoleConfig *console_registry_get_all(size_t *quantidade) {
    if (quantidade) *quantidade = sizeof(consoles) / sizeof(consoles[0]);
    return consoles;
}

static int core_disponivel(const char *caminho) {
#ifdef _WIN32
    wchar_t *full=app_core_absolute_path(caminho);
    if(!full) return 0;
    DWORD attrs=GetFileAttributesW(full);
    HANDLE file=INVALID_HANDLE_VALUE;
    if(attrs!=INVALID_FILE_ATTRIBUTES && !(attrs&FILE_ATTRIBUTE_DIRECTORY))
        file=CreateFileW(full,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    free(full);
    if(file==INVALID_HANDLE_VALUE) return 0;
    CloseHandle(file);
    return 1;
#else
    struct stat st;
    if (!caminho || stat(caminho, &st) != 0 || (st.st_mode & S_IFMT) != S_IFREG) return 0;
    FILE *arquivo = fopen(caminho, "rb");
    if (!arquivo) return 0;
    fclose(arquivo);
    return 1;
#endif
}

const char *console_registry_core_instalado(const ConsoleConfig *console) {
    if (!console) return NULL;
    const char *const caminhos[] = {
        console->caminho_core,
        console->core_alternativo,
        console->core_legado
    };
    for (size_t i = 0; i < sizeof(caminhos) / sizeof(caminhos[0]); ++i)
        if (core_disponivel(caminhos[i])) return caminhos[i];
    return NULL;
}

const char *console_registry_core_opcao(const ConsoleConfig *console, bool alternativo) {
    if (!console) return NULL;
    const char *caminho = alternativo ? console->core_alternativo : console->caminho_core;
    return core_disponivel(caminho) ? caminho : NULL;
}

const char *console_registry_core_preferido(const ConsoleConfig *console, bool alternativo) {
    if (alternativo) {
        const char *caminho = console_registry_core_opcao(console, true);
        if (caminho) return caminho;
    }
    return console_registry_core_instalado(console);
}

int console_registry_esta_ativo(const ConsoleConfig *console) {
    return console_registry_core_instalado(console) != NULL;
}

const ConsoleConfig *console_registry_find_by_extension(const char *extensao) {
    size_t count = sizeof(consoles) / sizeof(consoles[0]);
    for (size_t i = 0; i < count; ++i)
        for (size_t j = 0; j < consoles[i].quantidade_extensoes; ++j)
            if (equals_ignore_case(extensao, consoles[i].extensoes[j])) return &consoles[i];
    return NULL;
}