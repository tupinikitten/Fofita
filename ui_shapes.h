#ifndef UI_SHAPES_H
#define UI_SHAPES_H
#include <SDL2/SDL.h>

/* Formas suaves para os overlays (menu rapido e dialogos). Texturas
   pequenas sao geradas na CPU e guardadas em cache limitado; sem rede, sem
   arquivos. borda==0 preenche; borda>0 desenha apenas o contorno. */
void ui_shapes_rounded(SDL_Renderer *r,SDL_Rect area,int radius,SDL_Color color,int border);
/* Tecla em formato de "keycap" com rotulo; devolve a largura desenhada. */
int ui_shapes_keycap(SDL_Renderer *r,const char *label,int x,int y,SDL_Color fill,SDL_Color ink);
/* Triangulo preenchido (setas e icone de continuar). */
void ui_shapes_triangle(SDL_Renderer *r,int x1,int y1,int x2,int y2,int x3,int y3,SDL_Color color);
/* Icone PNG branco com transparencia de ui/icons/quick/<nome>.png, tingido por
   "color". Devolve 0 se o arquivo nao existir (o chamador desenha o reserva).
   Apenas nomes fixos do codigo: nunca passe texto vindo do usuario. */
int ui_shapes_icon(SDL_Renderer *r,const char *name,SDL_Rect area,SDL_Color color);
/* Coracao preenchido e suave (favoritos), tingido por "color". */
void ui_shapes_heart(SDL_Renderer *r,SDL_Rect area,SDL_Color color);
/* Tecla com icone no lugar do rotulo; devolve a largura desenhada. */
int ui_shapes_keycap_icon(SDL_Renderer *r,const char *name,int x,int y,SDL_Color fill,SDL_Color ink);
/* Libera as texturas; chamar antes de destruir o renderer. */
void ui_shapes_close(void);

#endif
