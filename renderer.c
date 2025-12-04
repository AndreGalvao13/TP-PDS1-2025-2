#include "renderer.h"
#include "game.h" // Inclui a lógica do jogo

#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "constants.h"
#include "utils.h"

// Protótipo local
void DrawScaledText(ALLEGRO_FONT* font, ALLEGRO_COLOR color, float x, float y,float xscale, float yscale, int alignment,const char* text);

void DrawScaledText(ALLEGRO_FONT* font, ALLEGRO_COLOR color, float x, float y,float xscale, float yscale, int alignment,const char* text) {
    ALLEGRO_TRANSFORM transform;
    al_identity_transform(&transform);  // Start with an identity transform
    al_scale_transform(
        &transform, xscale,
        yscale);  // Apply scaling (e.g., sx=2.0, sy=2.0 for double size)
    al_use_transform(&transform);  // Use the transform for subsequent drawing

    al_draw_text(font, color, x, y, alignment, text);
    al_identity_transform(&transform);
    al_use_transform(&transform);  // Use the transform for subsequent drawing
}

void DrawCenteredScaledText(ALLEGRO_FONT* font, ALLEGRO_COLOR color, float x,float y, float xscale, float yscale, char* text) {
    DrawScaledText(font, color, x, y, xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
}

void FillRenderer(Renderer* renderer) {
    al_set_new_display_option(ALLEGRO_SAMPLE_BUFFERS, 1, ALLEGRO_SUGGEST);
    al_set_new_display_option(ALLEGRO_SAMPLES, 8, ALLEGRO_SUGGEST);
    al_set_new_bitmap_flags(ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR);

    renderer->display = al_create_display(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    must_init(renderer->display, "display");

    renderer->display_buffer =
        al_create_bitmap(DISPLAY_BUFFER_WIDTH, DISPLAY_BUFFER_HEIGHT);
    must_init(renderer->display_buffer, "display buffer");

    renderer->font = al_create_builtin_font();
    must_init(renderer->font, "font");
    
    // --- CARREGAMENTO DOS SPRITES ---
    // Carrega a imagem do jogador
    renderer->image_player = al_load_bitmap(PLAYER_SPRITE_PATH);
    must_init(renderer->image_player, PLAYER_SPRITE_PATH);
    
    // Carrega a imagem do inimigo fraco
    renderer->image_inimigo_fraco = al_load_bitmap(WEAK_ENEMY_SPRITE_PATH);
    must_init(renderer->image_inimigo_fraco, WEAK_ENEMY_SPRITE_PATH);
    
    // Carrega a imagem do inimigo forte
    renderer->image_inimigo_forte = al_load_bitmap(STRONG_ENEMY_SPRITE_PATH);
    must_init(renderer->image_inimigo_forte, STRONG_ENEMY_SPRITE_PATH);

    renderer->image_background = al_load_bitmap(BACKGROUND_IMAGE);
    must_init(renderer->image_background, BACKGROUND_IMAGE);

    renderer->image_discard = al_load_bitmap(DISCARD_IMAGE);
    must_init(renderer->image_discard, DISCARD_IMAGE);

     renderer->image_compra = al_load_bitmap(BUY_IMAGE);
    must_init(renderer->image_compra, BUY_IMAGE);
    
    // --------------------------------
}

void RenderBackground(Renderer* renderer, struct Combat* combat) {
    // 1. Desenha a imagem de fundo, cobrindo o buffer de display
    if (renderer->image_background != NULL) {
        al_draw_scaled_bitmap(
            renderer->image_background, 
            0, 0, // Posição de origem (canto superior esquerdo da imagem)
            al_get_bitmap_width(renderer->image_background), 
            al_get_bitmap_height(renderer->image_background), 
            0, 0, // Posição de destino no buffer
            DISPLAY_BUFFER_WIDTH, // Largura de destino (ajusta para preencher o buffer)
            DISPLAY_BUFFER_HEIGHT, // Altura de destino (ajusta para preencher o buffer)
            0
        );
    } else {
        // Fallback: Se a imagem não carregar, limpa para preto
        al_clear_to_color(al_map_rgb(0, 0, 0));
    }
    
    // 2. Exibir a contagem de combate (mantida a parte original)
    char combat_text[50];
    sprintf(combat_text, "Fase %d/%d", combat->combat_number, MAX_COMBATS);
    DrawScaledText(renderer->font, al_map_rgb(0, 0, 0), 
                   235,
                   29,
                   3.0, 3.0, ALLEGRO_ALIGN_CENTRE, combat_text);
}

void RenderDeck(Renderer* renderer, Combat* combat, ALLEGRO_BITMAP* deck_image, float scale_factor, int x_left, int y_top, int count, const char* label) {
    // 1. Calcula as novas dimensões usando o 'scale_factor' fornecido
    const float scaled_width = DECK_WIDTH * scale_factor;
    const float scaled_height = DECK_HEIGHT * scale_factor;
    
    // 2. Desenha o Bitmap Aumentado
    al_draw_scaled_bitmap(deck_image, 
                          0, 0, 
                          al_get_bitmap_width(deck_image), 
                          al_get_bitmap_height(deck_image), 
                          x_left, 
                          y_top,  
                          scaled_width, scaled_height, // <--- Usa a dimensão escalonada
                          0);
    
    // ---
    
    // 3. Renderiza a contagem de cartas (Texto)
    char count_text[32]; 
    sprintf(count_text, "%s: %d", label, count);

    // Posição X: Centro da largura escalonada
    const float text_x = x_left + (scaled_width / 2.0); 

    // Posição Y: Acima da imagem (mantido o padding de 20.0)
    const float text_y = y_top - 20.0; 
    
    DrawScaledText(renderer->font, 
                   al_map_rgb(0, 0, 0), 
                   text_x, 
                   text_y, 
                   1.0, 1.0, 
                   ALLEGRO_ALIGN_CENTER, 
                   count_text);
}

void RenderHealthBar(ALLEGRO_FONT* font, int current_hp, int max_hp, int shield,float x_begin, float x_end, float y_down_left) {
    float mid_y = y_down_left - (HEALTH_BAR_HEIGHT * 0.5);
    float length = x_end - x_begin;
    float bar_width = length;
    
    // Desenha a barra de fundo (preta)
    al_draw_filled_rounded_rectangle(
        x_begin - HEALTH_BAR_BACKGROUND_EXTRA,
        y_down_left - HEALTH_BAR_HEIGHT - HEALTH_BAR_BACKGROUND_EXTRA,
        x_end + HEALTH_BAR_BACKGROUND_EXTRA,
        y_down_left + HEALTH_BAR_BACKGROUND_EXTRA,
        HEALTH_BAR_RX, HEALTH_BAR_RY, al_map_rgb(0, 0, 0));
        
    // Desenha a barra de vida (vermelha)
    float hp_ratio = (float)current_hp / max_hp;
    if (hp_ratio > 1.0) hp_ratio = 1.0;
    if (hp_ratio < 0.0) hp_ratio = 0.0;
    
    al_draw_filled_rounded_rectangle(
        x_begin,
        y_down_left - HEALTH_BAR_HEIGHT,
        x_begin + (bar_width * hp_ratio),
        y_down_left,
        HEALTH_BAR_RX, HEALTH_BAR_RY, al_map_rgb(255, 0, 0));

    // Texto da vida (HP Atual/HP Máximo)
    char text[100] = "";
    sprintf(text, "%d/%d", current_hp, max_hp);
    float x_scale = 2.0, y_scale = 2.0;
    DrawScaledText(font, al_map_rgb(255, 255, 255), (x_begin + x_end) / 2.0 / x_scale,
                   mid_y / y_scale, x_scale, y_scale, ALLEGRO_ALIGN_CENTRE, text);
                   
    // Escudo (Se houver)
    if (shield > 0) {
        ALLEGRO_COLOR shield_color = al_map_rgb(0, 255, 255);
        al_draw_filled_circle(x_end + 30, y_down_left - HEALTH_BAR_HEIGHT/2.0, 15, shield_color);
        sprintf(text, "%d", shield);
        DrawScaledText(font, al_map_rgb(0, 0, 0), (x_end + 30.0) / 2.0, 
                       (y_down_left - HEALTH_BAR_HEIGHT/2.0) / 2.0, 
                       2.0, 2.0, ALLEGRO_ALIGN_CENTRE, text);
    }
}

void RenderCreature(const Renderer* renderer, ALLEGRO_BITMAP* sprite, Creature* creature, float begin_x, float mid_y, int width, int is_selected) {
    
    if (creature->current_health == 0) return;
    
    float x_center = begin_x + width / 2.0;
    float y_center = mid_y;
    float sprite_size = (float)width; // Usamos 'width' diretamente para o tamanho do sprite
    
    // 1. DESENHO DA BORDA DE SELEÇÃO (VERMELHA)
    if (is_selected) {
        // Desenha uma borda vermelha em volta da área do sprite
        al_draw_rectangle(x_center - sprite_size / 2.0 - 5, y_center - sprite_size / 2.0 - 5, 
                          x_center + sprite_size / 2.0 + 5, y_center + sprite_size / 2.0 + 5, 
                          al_map_rgb(255, 0, 0), 5); 
    }

    // 2. DESENHO DO SPRITE DA CRIATURA
    if (sprite != NULL) {
        al_draw_scaled_bitmap(sprite, 
                              0, 0, al_get_bitmap_width(sprite), al_get_bitmap_height(sprite),
                              x_center - sprite_size / 2.0, y_center - sprite_size / 2.0, // Posição de destino (Canto superior esquerdo)
                              sprite_size, sprite_size, // Largura e altura de destino
                              0);
    }
    
    // 3. DESENHO DA BARRA DE VIDA (HUD)
    float x_end_bar = x_center + sprite_size / 2.0;
    float x_begin_bar = x_center - sprite_size / 2.0;
    float health_bar_y = mid_y + (sprite_size / 2.0) + 20; // Posição da barra abaixo da criatura
    
    RenderHealthBar(renderer->font, creature->current_health, creature->max_health, 
                    creature->shield, x_begin_bar, x_end_bar, health_bar_y);
    
    // Nota: A lógica de desenhar inimigos fortes/fracos (tipo de inimigo) deve ser chamada separadamente,
    // pois ela precisa de informações específicas de Enemy que esta função genérica Creature não tem.
}

void RenderEnemyIntent(const Renderer* renderer, Action* intent, float x, float y) {
    ALLEGRO_COLOR color;
    char text[50];
    
    if (intent->type == ATTACK) {
        color = al_map_rgb(255, 0, 0); // Vermelho para ataque
        sprintf(text, "Ataque %d", intent->effect_value);
    } else if (intent->type == DEFENSE) {
        color = al_map_rgb(0, 0, 255); // Azul para defesa
        sprintf(text, "Escudo %d", intent->effect_value);
    } else { // Special
        color = al_map_rgb(255, 255, 0); // Amarelo para especial (não esperado em IA mínima)
        sprintf(text, "Acao Especial");
    }
    
    // Desenha o quadrado de intenção
    al_draw_filled_rectangle(x - 50, y - 50, x + 50, y - 10, color);
    
    // Desenha o texto da intenção
    DrawScaledText(renderer->font, al_map_rgb(255, 255, 255), 
                   x / 2.0, (y - 30.0) / 2.0, 2.0, 2.0, 
                   ALLEGRO_ALIGN_CENTRE, text);
}

void RenderCard(const Renderer* renderer, Action* card, int x_left, int y_top, int is_selected) {
    ALLEGRO_BITMAP* prev_bmp_target = al_get_target_bitmap();
    ALLEGRO_BITMAP* card_bitmap = al_create_bitmap(CARD_WIDTH, CARD_HEIGHT);
    al_set_target_bitmap(card_bitmap);

    ALLEGRO_COLOR border_color = is_selected ? al_map_rgb(255, 255, 0) : al_map_rgb(255, 0, 0);
    ALLEGRO_COLOR type_color = al_map_rgb(0, 0, 0); 
    if (card->type == ATTACK) type_color = al_map_rgb(255, 100, 100);
    else if (card->type == DEFENSE) type_color = al_map_rgb(100, 100, 255);
    else if (card->type == SPECIAL) type_color = al_map_rgb(255, 255, 100);

    // Fundo e Borda
    al_draw_filled_rounded_rectangle(0, 0, CARD_WIDTH, CARD_HEIGHT, 5, 5, al_map_rgb(255, 255, 255));
    al_draw_rounded_rectangle(0, 0, CARD_WIDTH, CARD_HEIGHT, 5, 5, border_color, 4);

    float xscale = 2, yscale = 2;
    ALLEGRO_COLOR text_color = al_map_rgb(0, 0, 0);

    // Custo de Energia (Círculo)
    al_draw_filled_circle(25, 25, 20, al_map_rgb(0, 0, 0));
    char cost_text[3];
    sprintf(cost_text, "%d", card->cost);
    DrawScaledText(renderer->font, al_map_rgb(255, 255, 255), 25.0 / xscale, 25.0 / yscale, 
                   xscale, yscale, ALLEGRO_ALIGN_CENTRE, cost_text);
    
    // Nome/Tipo da Carta
    char type_text[20];
    if (card->type == ATTACK) strcpy(type_text, "ATAQUE");
    else if (card->type == DEFENSE) strcpy(type_text, "DEFESA");
    else strcpy(type_text, "ESPECIAL");
    
    DrawScaledText(renderer->font, al_map_rgb(0, 0, 0), (CARD_WIDTH * 0.5) / xscale,
                   (CARD_HEIGHT * 0.1) / yscale, xscale, yscale, ALLEGRO_ALIGN_CENTRE, type_text);

    // Efeito da Carta
    DrawScaledText(renderer->font, text_color, (CARD_WIDTH * 0.5) / xscale,
                   (CARD_HEIGHT * 0.4) / yscale, xscale, yscale, ALLEGRO_ALIGN_CENTRE, card->name);
                   

    // Desenha no buffer
    al_set_target_bitmap(renderer->display_buffer);
    al_draw_scaled_bitmap(card_bitmap, 0, 0, CARD_WIDTH, CARD_HEIGHT, x_left,
                          y_top, CARD_WIDTH, CARD_HEIGHT, 0);

    al_set_target_bitmap(prev_bmp_target); // Restaura o target
    al_destroy_bitmap(card_bitmap);
}

void RenderPlayerHand(Renderer* renderer, Combat* combat) {
    int num_cards = combat->hand.count;
    if (num_cards == 0) return;

    // Calcula a posição inicial para centralizar a mão
    float total_width = num_cards * CARD_WIDTH + (num_cards - 1) * CARD_SPACING;
    float start_x = DISPLAY_BUFFER_WIDTH / 2.0 - total_width / 2.0;

    for (int i = 0; i < num_cards; i++) {
        float x_left = start_x + i * (CARD_WIDTH + CARD_SPACING);
        float y_top = HAND_BEGIN_Y;
        
        int is_selected = (i == combat->selected_card_index) && (combat->target_mode != 2);
        
        // Desloca a carta selecionada para sinalização
        if (is_selected || (i == combat->selected_card_index && combat->target_mode == 2)) {
            y_top -= 40; 
        }

        RenderCard(renderer, combat->hand.cards[i], x_left, y_top, 
                   is_selected || (i == combat->selected_card_index && combat->target_mode == 2));
    }
}

void RenderEnemies(Renderer* renderer, Combat* combat) {
    float start_x = ENEMY_BEGIN_X;
    float enemy_spacing = 200; // Espaçamento fixo
    
    for (int i = 0; i < combat->enemies.count; i++) {
        Enemy* enemy = &combat->enemies.enemies[i];
        if (!enemy->is_alive) continue;
        
        // Posições base
        float current_x = start_x + i * enemy_spacing;
        float mid_y = ENEMY_BEGIN_Y + ENEMY_RADIUS; 
        
        int is_selected = (i == combat->selected_enemy_index) && (combat->target_mode == 2);
        
        // --- 1. SELEÇÃO DO SPRITE DO INIMIGO ---
        ALLEGRO_BITMAP* sprite;
        if (enemy->type == STRONG_ENEMY) {
            sprite = renderer->image_inimigo_forte;
        } else {
            sprite = renderer->image_inimigo_fraco;
        }

        // --- 2. DESENHA A CRIATURA (SPRITE, BORDA E BARRA DE VIDA) ---
        RenderCreature(renderer, 
                       sprite, 
                       &enemy->base, 
                       current_x, 
                       mid_y, 
                       ENEMY_RADIUS * 2, // Usando 2 * raio como largura
                       is_selected);
        
        // --- 3. Renderizar o Tipo do Inimigo (FRACO/FORTE) ---
        float center_x_sprite = current_x + ENEMY_RADIUS;
        
        char type_text[20];
        ALLEGRO_COLOR type_color = al_map_rgb(255, 255, 255); 

        if (enemy->type == STRONG_ENEMY) {
            strcpy(type_text, "FORTE");
            type_color = al_map_rgb(255, 150, 0); 
        } else {
            strcpy(type_text, "FRACO");
            type_color = al_map_rgb(0, 0, 255); 
        }
        
        DrawScaledText(renderer->font, type_color, 
                       center_x_sprite / 2.0, 
                       (mid_y - ENEMY_RADIUS - 100.0) / 2.0, 
                       2.0, 2.0, ALLEGRO_ALIGN_CENTRE, type_text);

        // --- 4. Renderizar a próxima ação (Intenção) ---
        Action* intent = &enemy->base.ai_sequence[enemy->base.next_action_index];
        RenderEnemyIntent(renderer, intent, center_x_sprite, mid_y - ENEMY_RADIUS - 30);
    }
}

void RenderPlayer(Renderer* renderer, Combat* combat) {
    Creature* player = &combat->player;
    
    // CORRIGIDO: Usando renderer->image_player e passando a largura como 2 * PLAYER_RADIUS
    RenderCreature(renderer, 
                   renderer->image_player, // VARIÁVEL CORRETA para o sprite do jogador
                   player, 
                   PLAYER_BEGIN_X, 
                   PLAYER_BEGIN_Y + PLAYER_RADIUS, 
                   PLAYER_RADIUS * 2, // Largura (diâmetro, assumindo o raio)
                   0); // Não selecionado
}

void RenderEnergy(Renderer* renderer, Combat* combat) {
    ALLEGRO_COLOR color = al_map_rgb(255, 255, 255);
    char text[15];
    sprintf(text, "energia : %d/3", combat->player_energy); // Energia máxima fixa em 3
    DrawScaledText(renderer->font, al_map_rgb(0, 0, 0), ENERGY_X / 2.0, ENERGY_Y / 2.0, 
                   3.0, 3.0, ALLEGRO_ALIGN_CENTRE, text);
}

void Render(Renderer* renderer, Combat* combat) {
    // Desenha no buffer offscreen
    al_set_target_bitmap(renderer->display_buffer);

    // Renderiza o background
    RenderBackground(renderer, combat);

    // Se o combate acabou, desenha a mensagem por cima do background
    if (combat->state == GAME_OVER_LOSE) {
        DrawScaledText(renderer->font, al_map_rgb(0, 0, 0),  // cor visível
                       DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2, // centralizado
                       3.0, 3.0,
                       ALLEGRO_ALIGN_CENTRE,
                       "VOCE PERDEU! (Pressione Q para sair)");
    } else if (combat->state == COMBAT_OVER_WIN) {
        DrawScaledText(renderer->font, al_map_rgb(0, 0, 0),  // verde
                       DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2,
                       3.0, 3.0,
                       ALLEGRO_ALIGN_CENTRE,
                       "VOCE VENCEU A TORRE! (Pressione Q para sair)");
    } else {
        // Se o combate ainda está acontecendo, renderiza o jogo normalmente
        combat->draw_pile_count = 20 - combat->discard_pile_count - combat->hand.count;

        RenderDeck(renderer, combat, 
                   renderer->image_compra, 
                   DRAW_DECK_SCALE, 
                   DRAW_DECK_X, DRAW_DECK_Y, 
                   combat->draw_pile_count, "Compra");

        RenderDeck(renderer, combat, 
                   renderer->image_discard, 
                   DISCARD_DECK_SCALE, 
                   DISCARD_DECK_X, DISCARD_DECK_Y, 
                   combat->discard_pile_count, "Descarte");

        RenderPlayer(renderer, combat); 
        RenderEnergy(renderer, combat);
        RenderEnemies(renderer, combat);
        RenderPlayerHand(renderer, combat);
    }

    // Copia do buffer para o display
    al_set_target_backbuffer(renderer->display);
    al_draw_scaled_bitmap(renderer->display_buffer, 0, 0, DISPLAY_BUFFER_WIDTH,
                          DISPLAY_BUFFER_HEIGHT, 0, 0, DISPLAY_WIDTH,
                          DISPLAY_HEIGHT, 0);

    // Atualiza a tela
    al_flip_display();
}


void ClearRenderer(Renderer* renderer) {
    al_destroy_display(renderer->display);
    al_destroy_bitmap(renderer->display_buffer);
    al_destroy_font(renderer->font);
    al_destroy_bitmap(renderer->image_player);
    al_destroy_bitmap(renderer->image_inimigo_fraco);
    al_destroy_bitmap(renderer->image_inimigo_forte);
    al_destroy_bitmap(renderer->image_background);
    al_destroy_bitmap(renderer->image_discard);
    al_destroy_bitmap(renderer->image_compra);
}