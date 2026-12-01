#ifndef UI_QUICK_MENU_H
#define UI_QUICK_MENU_H

#include <stdbool.h>
#include <SDL2/SDL.h>

/* Overlay provisório B3.3: não altera a geometria do Dashboard. */
typedef enum {
    UI_QUICK_NONE = 0,
    UI_QUICK_RESUME,
    UI_QUICK_DASHBOARD
} UiQuickMenuAction;

void ui_quick_menu_open(void);
void ui_quick_menu_close(void);
bool ui_quick_menu_is_open(void);
/* Retorna uma ação para o frontend executar na thread SDL principal. */
UiQuickMenuAction ui_quick_menu_key(SDL_Keycode key);
void ui_quick_menu_draw(SDL_Renderer *renderer);

#endif
