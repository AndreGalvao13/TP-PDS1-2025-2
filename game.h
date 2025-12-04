#ifndef _GAME_H_
#define _GAME_H_

#include "constants.h"
#include <allegro5/allegro5.h>

// --- ENUMS ---

typedef enum {
    ATTACK,
    DEFENSE,
    SPECIAL
} CardType;

typedef enum {
    WEAK_ENEMY,
    STRONG_ENEMY
} EnemyType;

typedef enum {
    PLAYER_TURN,
    ENEMY_TURN,
    COMBAT_OVER_WIN,
    GAME_OVER_LOSE
} GameState;

// --- ESTRUTURAS ---

typedef struct Action{
    CardType type;
    int cost;
    int effect_value; // Dano ou Escudo
    char name[50];
} Action;

typedef struct Creature{
    int max_health;
    int current_health;
    int shield;
    
    // IA do inimigo
    Action ai_sequence[MAX_AI_ACTIONS];
    int ai_sequence_size;
    int next_action_index;
    
    // Para renderização (círculo)
    int radius;
} Creature;

typedef struct {
    Creature base;
    EnemyType type;
    int is_alive;
} Enemy;

typedef struct {
    Enemy enemies[MAX_ENEMIES];
    int count;
} EnemyGroup;

typedef struct {
    Action cards[MAX_DECK_SIZE];
    int count;
} CardPile;

typedef struct {
    Action* cards[MAX_HAND_SIZE]; // Ponteiros para as Actions no deck original
    int count;
} Hand;


typedef struct Combat {
    // Estado do jogo
    GameState state;
    int combat_number; // Contagem de 1 a 10

    // Recursos do jogador
    Creature player;
    int player_energy;

    // Pilhas de cartas
    CardPile deck;       // O baralho de 20 cartas original (referência)
    int draw_indices[MAX_DECK_SIZE]; // Array de índices para embaralhamento da Draw Pile
    int draw_pile_count;
    int discard_indices[MAX_DECK_SIZE]; // Array de índices para a Discard Pile
    int discard_pile_count;
    Hand hand;

    // Inimigos
    EnemyGroup enemies;

    // Interface
    int selected_card_index;
    int selected_enemy_index;
    int target_mode; // 0: Nenhum, 1: Selecionando carta, 2: Selecionando alvo
    
} Combat;

// --- FUNÇÕES ---

// Inicialização
void must_init(_Bool test, const char* description);
void InitializeGame(Combat* combat);
void CreateCombat(Combat* combat);

// Lógica de Combate
void StartPlayerTurn(Combat* combat);
void EndPlayerTurn(Combat* combat);
int DrawCards(Combat* combat, int count);
void ShuffleDiscardIntoDraw(Combat* combat);
int PlayCard(Combat* combat, int card_index, int target_enemy_index);
void StartEnemyTurn(Combat* combat);
void ApplyDamage(Creature* target, int damage);

// Controles
void HandleKeyboardInput(Combat* combat, unsigned char* keyboard_keys);

#endif