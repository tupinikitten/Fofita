#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define TEST_MKDIR(p) _mkdir(p)
#define TEST_RMDIR(p) _rmdir(p)
#else
#include <unistd.h>
#define TEST_MKDIR(p) mkdir(p,0700)
#define TEST_RMDIR(p) rmdir(p)
#endif
#include "../core_paths.h"

int main(void) {
    const char *root="b1-test-dirs";
    char system[256],saves[256],states[256];
    assert(TEST_MKDIR(root)==0);
    assert(core_paths_init(root));
    assert(core_paths_system_dir()!=NULL);
    assert(core_paths_save_dir()!=NULL);
    assert(core_paths_state_dir()!=NULL);
    snprintf(system,sizeof(system),"%s",core_paths_system_dir());
    snprintf(saves,sizeof(saves),"%s",core_paths_save_dir());
    snprintf(states,sizeof(states),"%s",core_paths_state_dir());
    assert(strcmp(system,"b1-test-dirs/system")==0);
    assert(strcmp(saves,"b1-test-dirs/saves")==0);
    assert(strcmp(states,"b1-test-dirs/states")==0);
    assert(core_paths_init(root)); /* repetir nao apaga os diretorios */
    unsigned layout=99;
    assert(!core_paths_ds_layout_load(&layout) && layout==99);
    assert(!core_paths_ds_layout_save(8));
    assert(core_paths_ds_layout_save(2));
    assert(core_paths_ds_layout_load(&layout) && layout==2);
    assert(core_paths_ds_layout_save(7));
    assert(core_paths_ds_layout_load(&layout) && layout==7);
    const char *cfg="b1-test-dirs/console_configs/melondsds.cfg";
    const char *tmp="b1-test-dirs/console_configs/melondsds.cfg.tmp";
    FILE *f=fopen(tmp,"wb");
    assert(f && fclose(f)==0);
    assert(!core_paths_ds_layout_save(1));
    assert(core_paths_ds_layout_load(&layout) && layout==7);
    assert(remove(tmp)==0);
    f=fopen(cfg,"wb");
    assert(f);
    assert(fputs("v1\nlayout=9\n",f)>=0 && fclose(f)==0);
    assert(!core_paths_ds_layout_load(&layout) && layout==7);
    f=fopen(cfg,"wb");
    assert(f);
    assert(fputs("v1\nlayout=2\nextra",f)>=0 && fclose(f)==0);
    assert(!core_paths_ds_layout_load(&layout));
    assert(remove(cfg)==0);
    const char *nes_pref="b1-test-dirs/console_configs/core-nes.cfg";
    const char *nes_tmp="b1-test-dirs/console_configs/core-nes.cfg.tmp";
    assert(!core_paths_core_preference(root,"nes"));
    assert(!core_paths_core_preference_save(root,"../nes",true));
    assert(core_paths_core_preference_save(root,"nes",true));
    assert(core_paths_core_preference(root,"nes"));
    assert(!core_paths_core_preference(root,"snes"));
    f=fopen(nes_tmp,"wb");
    assert(f && fclose(f)==0);
    assert(!core_paths_core_preference_save(root,"nes",false));
    assert(core_paths_core_preference(root,"nes"));
    assert(remove(nes_tmp)==0);
    assert(core_paths_core_preference_save(root,"nes",false));
    assert(!core_paths_core_preference(root,"nes"));
    assert(core_paths_core_preference_save(root,"nes",true));
    core_paths_clear(); /* A proxima abertura consulta a preferencia sem core ativo. */
    assert(core_paths_core_preference(root,"nes"));
    f=fopen(nes_pref,"wb");
    assert(f && fputs("v1\ncore=1\nextra",f)>=0 && fclose(f)==0);
    assert(!core_paths_core_preference(root,"nes"));
    assert(remove(nes_pref)==0);
    assert(TEST_RMDIR("b1-test-dirs/console_configs")==0);
    core_paths_clear();
    assert(!core_paths_ds_layout_save(0));
    assert(!core_paths_ds_layout_load(&layout));
    assert(!core_paths_system_dir() && !core_paths_save_dir() &&
           !core_paths_state_dir());
    assert(!core_paths_init(NULL));
    assert(!core_paths_init(""));

    assert(TEST_RMDIR(system)==0);
    assert(TEST_RMDIR(saves)==0);
    assert(TEST_RMDIR(states)==0);
    assert(TEST_RMDIR(root)==0);
    puts("B1: diretorios persistentes OK");
    return 0;
}
