#ifndef RENDERER_H
#define RENDERER_H

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

// ==========================================================
// 1. ESTRUTURA RENDERER (Definição para uso em outros arquivos)
// ==========================================================
typedef struct Renderer {
    ALLEGRO_DISPLAY* display;
    ALLEGRO_BITMAP* display_buffer;
    ALLEGRO_FONT* font;
    ALLEGRO_BITMAP* image_player;
    ALLEGRO_BITMAP* image_inimigo_fraco;
    ALLEGRO_BITMAP* image_inimigo_forte;
    ALLEGRO_BITMAP* image_background;
    ALLEGRO_BITMAP* image_discard;
    ALLEGRO_BITMAP* image_compra;
} Renderer;


// ==========================================================
// 2. DECLARAÇÕES ANTECIPADAS (PARA QUEBRAR A DEPENDENCIA CIRCULAR)
// O compilador saberá que estes tipos existem, mesmo sem a definição completa.
// ==========================================================
typedef struct Creature Creature;
typedef struct Combat Combat;
typedef struct Action Action;


// ==========================================================
// 3. PROTÓTIPOS DE FUNÇÕES
// ==========================================================

void FillRenderer(Renderer* renderer);
void ClearRenderer(Renderer* renderer);
void Render(Renderer* renderer, Combat* combat);

void RenderCreature(const Renderer* renderer, ALLEGRO_BITMAP* sprite, Creature* creature, 
                    float begin_x, float mid_y, int width, int is_selected);
                    
void RenderPlayer(Renderer* renderer, Combat* combat);
void RenderEnemies(Renderer* renderer, Combat* combat);
void RenderPlayerHand(Renderer* renderer, Combat* combat);
void RenderEnergy(Renderer* renderer, Combat* combat);
void RenderBackground(Renderer* renderer, Combat* combat);
void RenderDeck(Renderer* renderer, Combat* combat, ALLEGRO_BITMAP* deck_image, float scale_factor, int x_left, int y_top, int count, const char* label);

#endif // RENDERER_H