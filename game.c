#include "game.h"
#include "utils.h"
#include "constants.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <allegro5/allegro.h>

// Protótipos para funções internas
Action CreateRandomCard(CardType type, int cost);
void BuildInitialDeck(CardPile* deck);
void BuildRandomEnemy(Enemy* enemy, EnemyType type);

// --- LÓGICA DE CARTAS E BARALHO ---

// Cria uma carta com custo e efeito baseados nas regras
Action CreateRandomCard(CardType type, int cost) {
    Action card;
    card.type = type;
    card.cost = cost;
    card.effect_value = 0;
    
    if (type == SPECIAL) {
        card.cost = 0;
        card.effect_value = 0; // O efeito é fixo (Descartar e Comprar)
        strcpy(card.name, "Recarga");
        return card;
    }

    // Regras de efeito: C0: 1-5; C1: 5-10; C2: 10-15; C3: 15-30
    // Estas faixas garantem a conformidade das cartas e das ações da IA dos inimigos.
    if (cost == 0) card.effect_value = (rand() % 5) + 1;       // 1-5
    else if (cost == 1) card.effect_value = (rand() % 6) + 5;  // 5-10
    else if (cost == 2) card.effect_value = (rand() % 6) + 10; // 10-15
    else if (cost == 3) card.effect_value = (rand() % 16) + 15;// 15-30
    
    if (type == ATTACK) {
        sprintf(card.name, "Ataque %d", card.effect_value);
    } else { // DEFENSE
        sprintf(card.name, "Defesa %d", card.effect_value);
    }
    return card;
}

// Constrói o baralho inicial de 20 cartas respeitando as quantidades mínimas e máximas.
void BuildInitialDeck(CardPile* deck) {
    int count = 0;
    
    // --- 1. Cartas de Ataque (10 no total) ---
    // Mínimo: 1xC0, 3xC1, 1xC2, 1xC3 (Total: 6)
    deck->cards[count++] = CreateRandomCard(ATTACK, 0); 
    deck->cards[count++] = CreateRandomCard(ATTACK, 1);
    deck->cards[count++] = CreateRandomCard(ATTACK, 1);
    deck->cards[count++] = CreateRandomCard(ATTACK, 1);
    deck->cards[count++] = CreateRandomCard(ATTACK, 2);
    deck->cards[count++] = CreateRandomCard(ATTACK, 3);
    
    // Restantes (4) para totalizar 10 (distribuição segura)
    deck->cards[count++] = CreateRandomCard(ATTACK, 1);
    deck->cards[count++] = CreateRandomCard(ATTACK, 1);
    deck->cards[count++] = CreateRandomCard(ATTACK, 2);
    deck->cards[count++] = CreateRandomCard(ATTACK, 3);
    
    // --- 2. Cartas de Defesa (8 no total) ---
    // Mínimo: 1xC0, 3xC1, 1xC2, EXATAMENTE 1xC3 (Total: 6)
    deck->cards[count++] = CreateRandomCard(DEFENSE, 0);
    deck->cards[count++] = CreateRandomCard(DEFENSE, 1);
    deck->cards[count++] = CreateRandomCard(DEFENSE, 1);
    deck->cards[count++] = CreateRandomCard(DEFENSE, 1);
    deck->cards[count++] = CreateRandomCard(DEFENSE, 2);
    // CUSTO 3 OBRIGATÓRIO E ÚNICO
    deck->cards[count++] = CreateRandomCard(DEFENSE, 3); 
    
    // Restantes (2) para totalizar 8 - Usamos C1/C2 para evitar violar a regra "EXATAMENTE 1xC3"
    deck->cards[count++] = CreateRandomCard(DEFENSE, 1); 
    deck->cards[count++] = CreateRandomCard(DEFENSE, 2); 

    // --- 3. Cartas Especiais (2 no total) ---
    deck->cards[count++] = CreateRandomCard(SPECIAL, 0);
    deck->cards[count++] = CreateRandomCard(SPECIAL, 0);
    
    deck->count = count; // Deve ser 20
}

// Move todos os índices da pilha de descarte para o topo da pilha de compra e embaralha.
void ShuffleDiscardIntoDraw(Combat* combat) {
    for (int i = 0; i < combat->discard_pile_count; i++) {
        combat->draw_indices[combat->draw_pile_count + i] = combat->discard_indices[i];
    }
    combat->draw_pile_count += combat->discard_pile_count;
    combat->discard_pile_count = 0; 

    ShuffleArray(combat->draw_indices, combat->draw_pile_count);
}

// Compra 'count' cartas do topo da pilha de compra para a mão.
int DrawCards(Combat* combat, int count) {
    int cards_drawn = 0;
    for (int i = 0; i < count; i++) {
        if (combat->hand.count >= MAX_HAND_SIZE) break;

        // Se a pilha de compra está vazia, embaralha o descarte
        if (combat->draw_pile_count == 0) {
            if (combat->discard_pile_count == 0) {
                break; // Sem cartas para comprar ou embaralhar
            }
            ShuffleDiscardIntoDraw(combat);
        }

        // Compra a carta do topo
        int card_index = combat->draw_indices[--combat->draw_pile_count];
        combat->hand.cards[combat->hand.count++] = &combat->deck.cards[card_index];
        cards_drawn++;
    }
    return cards_drawn;
}

// Move todas as cartas da mão para a pilha de descarte.
void DiscardHand(Combat* combat) {
    for (int i = 0; i < combat->hand.count; i++) {
        int card_index = combat->hand.cards[i] - combat->deck.cards;
        combat->discard_indices[combat->discard_pile_count++] = card_index;
    }
    combat->hand.count = 0;
}

// --- LÓGICA DE VIDA E DANO ---

// Aplica dano, resolvendo primeiro o escudo.
void ApplyDamage(Creature* target, int damage) {
    if (damage <= 0) return;

    if (target->shield > 0) {
        int damage_after_shield = damage - target->shield;
        target->shield -= damage;
        
        if (target->shield < 0) {
            target->shield = 0;
        }

        if (damage_after_shield > 0) {
            target->current_health -= damage_after_shield;
        }
    } else {
        target->current_health -= damage;
    }

    if (target->current_health < 0) {
        target->current_health = 0;
    }
}

// Joga uma carta, paga energia e aplica o efeito.
int PlayCard(Combat* combat, int card_index, int target_enemy_index) {
    Action* card = combat->hand.cards[card_index];
    
    if (combat->player_energy < card->cost) {
        return 0; // Energia insuficiente
    }

    // 1. Paga o custo
    combat->player_energy -= card->cost;

    // 2. Aplica o efeito
    if (card->type == ATTACK) {
        if (target_enemy_index < 0 || target_enemy_index >= combat->enemies.count) return 0;
        Enemy* target = &combat->enemies.enemies[target_enemy_index];
        if (!target->is_alive) return 0;
        
        ApplyDamage(&target->base, card->effect_value);
        if (target->base.current_health == 0) {
            target->is_alive = 0;
        }
    } else if (card->type == DEFENSE) {
        combat->player.shield += card->effect_value;
    } else if (card->type == SPECIAL) {
        DiscardHand(combat); // Descarta a mão atual
        DrawCards(combat, 5); // Compra 5 cartas
    }
    
    // 3. Move a carta para o descarte (se não for especial)
    if (card->type != SPECIAL) {
        int original_card_index = card - combat->deck.cards;
        combat->discard_indices[combat->discard_pile_count++] = original_card_index;
        
        // Remove da mão (mantendo a ordem relativa)
        for (int i = card_index; i < combat->hand.count - 1; i++) {
            combat->hand.cards[i] = combat->hand.cards[i+1];
        }
        combat->hand.count--;
    }
    
    combat->target_mode = 0; // Sai do modo de seleção de alvo
    combat->selected_card_index = 0; // Reseta seleção de carta
    
    return 1;
}

// --- LÓGICA DE INIMIGOS ---

// Constrói um inimigo aleatório (Fraco ou Forte) com IA cíclica.
void BuildRandomEnemy(Enemy* enemy, EnemyType type) {
    enemy->type = type;
    enemy->is_alive = 1;
    enemy->base.shield = 0;
    enemy->base.ai_sequence_size = 0;
    enemy->base.next_action_index = 0;
    enemy->base.radius = ENEMY_RADIUS;

    if (type == WEAK_ENEMY) {
        // Fraco: Vida 10-30; Ações: 1 ou 2. Custos: 0 ou 1.
        enemy->base.max_health = (rand() % 21) + 10;
        enemy->base.ai_sequence_size = (rand() % 2) + 1;
    } else { // STRONG_ENEMY
        // Forte: Vida 40-100; Ações: 2 ou 3. Custos: 1 a 3, MAX 1 Custo 1.
        enemy->base.max_health = (rand() % 61) + 40;
        enemy->base.ai_sequence_size = (rand() % 2) + 2;
    }
    enemy->base.current_health = enemy->base.max_health;
    
    int cost1_count = 0;
    
    // Cria as ações de IA
    for (int i = 0; i < enemy->base.ai_sequence_size; i++) {
        CardType action_type = (rand() % 2) == 0 ? ATTACK : DEFENSE;
        int cost = 0;
        
        if (type == WEAK_ENEMY) {
            cost = rand() % 2; // Custo 0 ou 1
        } else { // STRONG_ENEMY
            // Forte: Custo 1 a 3. Maximo 1 de nivel 1.
            if (cost1_count == 0) {
                // Pode ser 1, 2 ou 3
                cost = (rand() % 3) + 1; 
                if (cost == 1) {
                    cost1_count = 1; 
                }
            } else {
                // Deve ser Custo 2 ou 3
                cost = (rand() % 2) + 2; 
            }
        }
        
        enemy->base.ai_sequence[i] = CreateRandomCard(action_type, cost);
    }
}

// Executa o turno dos inimigos (Escudo 0, Ação cíclica, Avança IA).
void StartEnemyTurn(Combat* combat) {
    combat->player.shield = 0; // Escudo do jogador desaparece
    
    for (int i = 0; i < combat->enemies.count; i++) {
        Enemy* enemy = &combat->enemies.enemies[i];
        if (!enemy->is_alive) continue;

        Action* action = &enemy->base.ai_sequence[enemy->base.next_action_index];
        
        // Escudo do inimigo desaparece
        enemy->base.shield = 0; 

        if (action->type == ATTACK) {
            ApplyDamage(&combat->player, action->effect_value);
        } else if (action->type == DEFENSE) {
            enemy->base.shield += action->effect_value;
        }

        // Avança para a próxima ação de IA
        enemy->base.next_action_index = (enemy->base.next_action_index + 1) % enemy->base.ai_sequence_size;
    }
    
    // Verifica derrota do jogador
    if (combat->player.current_health <= 0) {
        combat->state = GAME_OVER_LOSE;
        return;
    }

    // Inicia o próximo turno do jogador
    if (combat->state == ENEMY_TURN) {
        StartPlayerTurn(combat);
    }
}

// --- CONTROLE DE COMBATE E INICIALIZAÇÃO ---

// Verifica se todos os inimigos estão mortos e avança para o próximo combate ou vitória.
void CheckCombatEnd(Combat* combat) {
    int enemies_alive = 0;
    for (int i = 0; i < combat->enemies.count; i++) {
        if (combat->enemies.enemies[i].is_alive) {
            enemies_alive++;
        }
    }
    
    if (enemies_alive == 0) {
        combat->combat_number++;
        if (combat->combat_number > MAX_COMBATS) {
            combat->state = COMBAT_OVER_WIN; // Venceu a torre (após 10 combates)
        } else {
            // Inicia o próximo combate
            CreateCombat(combat);
        }
    }
}

// Prepara o estado para o turno do jogador.
void StartPlayerTurn(Combat* combat) {
    combat->state = PLAYER_TURN;
    combat->player_energy = 3; // Energia é sempre 3 no início do turno
    combat->player.shield = 0;
    DiscardHand(combat); // Descarta cartas do turno anterior
    DrawCards(combat, 5); // Compra 5 cartas
    combat->selected_card_index = 0;
    combat->target_mode = 0;
}

// Encerra o turno do jogador e inicia o turno dos inimigos.
void EndPlayerTurn(Combat* combat) {
    combat->state = ENEMY_TURN;
    DiscardHand(combat); // Descarta cartas restantes na mão
    StartEnemyTurn(combat);
}

// Constrói um novo combate (inimigos e pilhas).
void CreateCombat(Combat* combat) {
    // 1. Setup do Jogador
    combat->player.max_health = 100;
    // Se for o primeiro combate, define a vida inicial. Caso contrário, mantém a vida atual.
    if (combat->combat_number == 1) {
        combat->player.current_health = 100; 
    }
    combat->player.shield = 0;
    combat->player.radius = PLAYER_RADIUS;

    // 2. Setup do Baralho (Reinicializa e embaralha a Draw Pile)
    combat->draw_pile_count = combat->deck.count;
    combat->discard_pile_count = 0;
    combat->hand.count = 0;
    for (int i = 0; i < combat->deck.count; i++) {
        combat->draw_indices[i] = i;
    }
    ShuffleArray(combat->draw_indices, combat->draw_pile_count);

    // 3. Setup dos Inimigos (2 inimigos, MAX 1 forte com 5% de chance)
    combat->enemies.count = 2;
    int strong_chance = rand() % 100;
    int strong_exists = 0;
    
    // Inimigo 1:
    if (strong_chance < 5) {
        BuildRandomEnemy(&combat->enemies.enemies[0], STRONG_ENEMY);
        strong_exists = 1;
    } else {
        BuildRandomEnemy(&combat->enemies.enemies[0], WEAK_ENEMY);
    }

    // Inimigo 2:
    if (strong_exists) {
        BuildRandomEnemy(&combat->enemies.enemies[1], WEAK_ENEMY); // Apenas fraco se o 1 for forte
    } else {
        int second_strong_chance = rand() % 100;
        if (second_strong_chance < 5) {
            BuildRandomEnemy(&combat->enemies.enemies[1], STRONG_ENEMY);
        } else {
            BuildRandomEnemy(&combat->enemies.enemies[1], WEAK_ENEMY);
        }
    }
    
    // 4. Inicia o Turno do Jogador
    StartPlayerTurn(combat);
}

// Inicializa o jogo: define o estado, constrói o baralho e inicia o primeiro combate.
void InitializeGame(Combat* combat) {
    srand(time(NULL)); // Inicializa o gerador de números aleatórios
    
    combat->state = PLAYER_TURN;
    combat->combat_number = 1;
    combat->selected_card_index = 0;
    combat->selected_enemy_index = 0;
    combat->target_mode = 0;

    BuildInitialDeck(&combat->deck);

    CreateCombat(combat);
}

// --- CONTROLE DE TECLADO ---

// Manipula a entrada do teclado para a navegação e ações do jogador.
void HandleKeyboardInput(Combat* combat, unsigned char* keyboard_keys) {
    if (combat->state != PLAYER_TURN) return;

    // Ações de Navegação (Setas)
    if (keyboard_keys[ALLEGRO_KEY_RIGHT] & GAME_KEY_SEEN) {
        if (combat->target_mode == 0) { // Navegação entre cartas
            combat->selected_card_index = (combat->selected_card_index + 1) % combat->hand.count;
        } else if (combat->target_mode == 2) { // Navegação entre inimigos
             int count = combat->enemies.count;
             if (count > 0) {
                int start_index = combat->selected_enemy_index;
                do {
                    combat->selected_enemy_index = (combat->selected_enemy_index + 1) % count;
                    if (combat->selected_enemy_index == start_index) break; 
                } while (!combat->enemies.enemies[combat->selected_enemy_index].is_alive);
             }
        }
    }
    
    if (keyboard_keys[ALLEGRO_KEY_LEFT] & GAME_KEY_SEEN) {
        if (combat->target_mode == 0) { // Navegação entre cartas
            combat->selected_card_index = (combat->selected_card_index - 1 + combat->hand.count) % combat->hand.count;
        } else if (combat->target_mode == 2) { // Navegação entre inimigos
            int count = combat->enemies.count;
             if (count > 0) {
                int start_index = combat->selected_enemy_index;
                do {
                    combat->selected_enemy_index = (combat->selected_enemy_index - 1 + count) % count;
                    if (combat->selected_enemy_index == start_index) break;
                } while (!combat->enemies.enemies[combat->selected_enemy_index].is_alive);
             }
        }
    }
    
    // Ação de Seleção/Confirmação (ENTER)
    if (keyboard_keys[ALLEGRO_KEY_ENTER] & GAME_KEY_SEEN) {
        if (combat->hand.count == 0) return;
        
        Action* card = combat->hand.cards[combat->selected_card_index];
        
        if (combat->player_energy < card->cost) return;
        
        if (card->type == ATTACK) {
            if (combat->target_mode == 0) {
                // Entra no modo de seleção de alvo
                combat->target_mode = 2; 
                combat->selected_enemy_index = 0;
                // Encontra o primeiro inimigo vivo
                 while (combat->selected_enemy_index < combat->enemies.count && !combat->enemies.enemies[combat->selected_enemy_index].is_alive) {
                    combat->selected_enemy_index++;
                }
                // Se não houver alvos vivos
                if (combat->selected_enemy_index >= combat->enemies.count) {
                    combat->target_mode = 0;
                }
            } else if (combat->target_mode == 2) {
                // Confirma o ataque
                PlayCard(combat, combat->selected_card_index, combat->selected_enemy_index);
                CheckCombatEnd(combat);
            }
        } else {
            // Carta de Defesa ou Especial: joga imediatamente
            PlayCard(combat, combat->selected_card_index, -1);
            CheckCombatEnd(combat);
        }
    }
    
    // Ação de Encerrar Turno (ESC)
    if (keyboard_keys[ALLEGRO_KEY_ESCAPE] & GAME_KEY_SEEN) {
        EndPlayerTurn(combat);
    }
    
    // Trapaça: Reduzir a vida de todos os inimigos a 0 (ESPAÇO)
    if (keyboard_keys[ALLEGRO_KEY_SPACE] & GAME_KEY_SEEN) {
        for (int i = 0; i < combat->enemies.count; i++) {
            combat->enemies.enemies[i].base.current_health = 0;
            combat->enemies.enemies[i].is_alive = 0;
        }
        CheckCombatEnd(combat);
    }
    
    // Trapaça: Reduzir a vida do jogador a 1 (X)
    if (keyboard_keys[ALLEGRO_KEY_X] & GAME_KEY_SEEN) {
        combat->player.current_health = 1;
    }
}