#include <assert.h>
#include <stdio.h>
#include "../input_bindings.h"

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    const char *path="b2-test-controls.cfg";
    input_bindings_reset();

    assert(input_bindings_keyboard(INPUT_BIND_A)==SDL_SCANCODE_X);
    assert(input_bindings_keyboard(INPUT_BIND_B)==SDL_SCANCODE_Z);
    assert(input_bindings_gamepad(INPUT_BIND_SELECT)==SDL_CONTROLLER_BUTTON_BACK);
    assert(!input_bindings_set_keyboard(INPUT_BIND_A,SDL_SCANCODE_ESCAPE));
    assert(!input_bindings_set_keyboard(INPUT_BIND_A,SDL_SCANCODE_SPACE));
    assert(!input_bindings_set_keyboard(INPUT_BIND_A,SDL_SCANCODE_F5));
    assert(!input_bindings_set_keyboard(INPUT_BIND_A,SDL_SCANCODE_F6));
    assert(!input_bindings_set_keyboard(INPUT_BIND_A,SDL_SCANCODE_F8));
    assert(!input_bindings_set_gamepad(INPUT_BIND_B,SDL_CONTROLLER_BUTTON_GUIDE));
    assert(!input_bindings_set_keyboard((InputBindAction)99,SDL_SCANCODE_A));

    /* Usar uma tecla ocupada troca as duas: nunca perde o botao B. */
    assert(input_bindings_set_keyboard(INPUT_BIND_A,SDL_SCANCODE_Z));
    assert(input_bindings_keyboard(INPUT_BIND_A)==SDL_SCANCODE_Z);
    assert(input_bindings_keyboard(INPUT_BIND_B)==SDL_SCANCODE_X);
    assert(input_bindings_set_gamepad(INPUT_BIND_A,SDL_CONTROLLER_BUTTON_B));
    assert(input_bindings_gamepad(INPUT_BIND_A)==SDL_CONTROLLER_BUTTON_B);
    assert(input_bindings_gamepad(INPUT_BIND_B)==SDL_CONTROLLER_BUTTON_A);
    assert(input_bindings_save_file(path));

    input_bindings_reset();
    assert(input_bindings_keyboard(INPUT_BIND_A)==SDL_SCANCODE_X);
    assert(input_bindings_load_file(path));
    assert(input_bindings_keyboard(INPUT_BIND_A)==SDL_SCANCODE_Z);
    assert(input_bindings_gamepad(INPUT_BIND_B)==SDL_CONTROLLER_BUTTON_A);

    /* Configuracao anterior de oito acoes, inclusive colisao com defaults novos. */
    input_bindings_reset();
    assert(input_bindings_set_keyboard(INPUT_BIND_A,SDL_SCANCODE_S));
    assert(input_bindings_set_gamepad(INPUT_BIND_A,SDL_CONTROLLER_BUTTON_X));
    FILE *legacy=fopen(path,"wb"); assert(legacy);
    for(int i=0;i<INPUT_BIND_X;++i) {
        assert(fprintf(legacy,"key_%d=%d\npad_%d=%d\n",i,
               (int)input_bindings_keyboard((InputBindAction)i),i,
               (int)input_bindings_gamepad((InputBindAction)i))>0);
    }
    assert(fclose(legacy)==0);
    input_bindings_reset();
    assert(input_bindings_load_file(path));
    assert(input_bindings_keyboard(INPUT_BIND_A)==SDL_SCANCODE_S);
    assert(input_bindings_gamepad(INPUT_BIND_A)==SDL_CONTROLLER_BUTTON_X);
    for(int i=0;i<INPUT_BIND_COUNT;++i)
        for(int j=0;j<i;++j) {
            assert(input_bindings_keyboard((InputBindAction)i)!=input_bindings_keyboard((InputBindAction)j));
            assert(input_bindings_gamepad((InputBindAction)i)!=input_bindings_gamepad((InputBindAction)j));
        }
    assert(input_bindings_set_keyboard(INPUT_BIND_A,SDL_SCANCODE_Z));
    assert(input_bindings_save_file(path));
    input_bindings_reset();
    assert(input_bindings_load_file(path));
    assert(input_bindings_keyboard(INPUT_BIND_A)==SDL_SCANCODE_Z);

    /* Arquivo incorreto nao modifica controles que ja funcionam. */
    FILE *f=fopen(path,"wb"); assert(f);
    assert(fputs("key_0=99999\n",f)>=0); assert(fclose(f)==0);
    assert(!input_bindings_load_file(path));
    assert(input_bindings_keyboard(INPUT_BIND_A)==SDL_SCANCODE_Z);
    assert(remove(path)==0);
    input_bindings_reset();
    assert(input_bindings_keyboard(INPUT_BIND_A)==SDL_SCANCODE_X);
    /* IDs reservados ao teste para não tocar nos perfis dos consoles reais. */
    char *dir=SDL_GetPrefPath("TupiniKitten","Fofita");
    assert(dir);
    char perfil_a[1024],perfil_b[1024];
    assert(snprintf(perfil_a,sizeof(perfil_a),"%sfofita_controles_ci_perfil_a.cfg",dir)<(int)sizeof(perfil_a));
    assert(snprintf(perfil_b,sizeof(perfil_b),"%sfofita_controles_ci_perfil_b.cfg",dir)<(int)sizeof(perfil_b));
    input_bindings_select_console("ci_perfil_a");
    input_bindings_reset();
    assert(input_bindings_set_keyboard(INPUT_BIND_A,SDL_SCANCODE_Z));
    assert(input_bindings_save());
    input_bindings_select_console("ci_perfil_b");
    input_bindings_reset();
    assert(input_bindings_set_keyboard(INPUT_BIND_A,SDL_SCANCODE_S));
    assert(input_bindings_save());
    input_bindings_select_console("ci_perfil_a");
    assert(input_bindings_keyboard(INPUT_BIND_A)==SDL_SCANCODE_Z);
    input_bindings_select_console("ci_perfil_b");
    assert(input_bindings_keyboard(INPUT_BIND_A)==SDL_SCANCODE_S);
    assert(remove(perfil_a)==0 && remove(perfil_b)==0);
    SDL_free(dir);
    puts("Remapeamento: default, troca, persistencia e protecao OK");
    return 0;
}
