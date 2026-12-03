#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"
typedef struct GameMap GameMap; 
#define ENTITY_MAX_HP_BASE      30
#define ENTITY_ATTACK_BASE      5
#define ENTITY_DEFENSE_BASE     2
#define ENTITY_SCALING_FACTOR   0.2f

#define MIMIC_DEPTH_BONUS       3
#define CHEST_LOOT_CHANCE       70
#define MIMIC_CHANCE            30

#define GOLD_PER_MONSTER        15
#define GOLD_PER_CHEST          50

typedef enum {
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_CHEST
} EntityType;

typedef struct {
    EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack, defense;
    int drop_item_id;
    int is_alive;
} Entity;

// Создает массив сущностей для этажа
Entity *init_entities(const GameMap *map, int level_depth, int *out_count);
void free_entities(Entity **entities);

// Поиск сущности по координатам
Entity *get_entity_at(Entity *entities, int count, int x, int y);

// Взаимодействие (добыча, бой, сбор аптечки, сундук)
void handle_interaction(Player *player, Entity *entity, char *last_event, char item_names[MAX_ITEMS][MAX_NAME_LEN], int level_depth);

#endif /* ENTITY_H */
