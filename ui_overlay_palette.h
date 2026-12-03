#ifndef UI_OVERLAY_PALETTE_H
#define UI_OVERLAY_PALETTE_H
#include <SDL2/SDL.h>
#include "ui_menu.h"

typedef struct {
    SDL_Color backdrop;
    SDL_Color panel;
    SDL_Color border;
    SDL_Color text;
    SDL_Color muted;
    SDL_Color accent;
    SDL_Color tile;
    SDL_Color selected;
    SDL_Color caution;
} UiOverlayPalette;

/* Os presets Light e Dark do Fofita descrevem a tinta dos icones
   (claros em fundo escuro / escuros em fundo claro), nao um modo de SO.
   Colorful usa o mesmo painel claro e destaque rosa dos modais atuais. */
static inline UiOverlayPalette ui_overlay_palette(void) {
    switch(ui_menu_preset_ativo()) {
    case UI_PRESET_LIGHT:
        return (UiOverlayPalette){
            {8,12,24,190}, {22,35,72,250}, {194,209,245,220},
            {245,247,255,255}, {176,190,225,255}, {207,220,255,255},
            {33,51,86,255}, {49,71,109,255}, {109,55,65,255}
        };
    case UI_PRESET_COLORFUL:
        return (UiOverlayPalette){
            {8,12,24,102}, {250,244,252,252}, {255,255,255,240},
            {27,43,72,255}, {62,78,120,255}, {200,70,130,255},
            {237,226,245,255}, {248,215,235,255}, {246,217,215,255}
        };
    case UI_PRESET_DARK:
    default:
        return (UiOverlayPalette){
            {8,12,24,92}, {236,246,255,252}, {255,255,255,240},
            {27,43,72,255}, {62,78,120,255}, {38,68,116,255},
            {218,234,247,255}, {193,220,243,255}, {247,219,216,255}
        };
    }
}
#endif
