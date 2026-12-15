#include "../game_favorites.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

int main(void) {
    const char *file="favoritos-teste.cfg";
    const char *gb="roms/gb/Nome igual.gb";
    const char *gbc="roms/gbc/Nome igual.gbc";
    const char *nes="roms/nes/Jogo.nes";
    remove(file);
    assert(game_favorites_load(file));
    assert(!game_favorites_contains(gb));
    assert(!game_favorites_toggle("roms/a\nroms/b.nes"));
    assert(game_favorites_toggle(gbc));
    assert(game_favorites_toggle(gb));
    assert(game_favorites_toggle(nes));
    assert(game_favorites_load(file));
    assert(game_favorites_contains(gb) && game_favorites_contains(gbc));
    assert(game_favorites_toggle(gbc));
    assert(game_favorites_load(file));
    assert(game_favorites_contains(gb) && !game_favorites_contains(gbc));
    assert(game_favorites_contains(nes));

    /* O destino não pode ser substituído: a mudança não entra em memória. */
    assert(remove(file)==0);
#ifdef _WIN32
    assert(_mkdir(file)==0);
#else
    assert(mkdir(file,0700)==0);
#endif
    assert(!game_favorites_toggle(gb));
    assert(game_favorites_contains(gb));
#ifdef _WIN32
    assert(_rmdir(file)==0);
#else
    assert(rmdir(file)==0);
#endif

    FILE *f=fopen(file,"wb");
    assert(f);
    const char corrompido[]="roms/gb/Nome igual.gb\nsem registro valido";
    assert(fputs(corrompido,f)>=0);
    assert(fclose(f)==0);
    assert(!game_favorites_load(file));
    assert(!game_favorites_toggle(gb));
    f=fopen(file,"rb");
    assert(f);
    char lido[sizeof(corrompido)]={0};
    assert(fread(lido,1,sizeof(corrompido)-1,f)==sizeof(corrompido)-1);
    assert(fclose(f)==0 && strcmp(lido,corrompido)==0);
    game_favorites_close();
    assert(remove(file)==0);
    puts("Favoritos: caminhos distintos, persistência e configuração inválida OK");
    return 0;
}
