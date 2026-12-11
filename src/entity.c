#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entity.h"
#include "map.h"

#define ENTITY_GEN_PERCENT 15 // Процент карты, занятый сущностями

static int max_int(int a, int b) { return a > b ? a : b; }

Entity *init_entities(const GameMap *map, int level_depth, int *out_count) {
    int total_cells = map->rows * map->cols;
    int max_entities = (total_cells * ENTITY_GEN_PERCENT) / 100;
    if (max_entities == 0) max_entities = 1;

    Entity *entities = malloc(max_entities * sizeof(Entity));
    if (!entities) return NULL;

    int count = 0;
    float multiplier = 1.0f + (level_depth - 1) * ENTITY_SCALING_FACTOR;

    for (int i = 0; i < max_entities; ++i) {
        int r, c, is_valid = 0;
        for (int attempts = 0; attempts < 50; ++attempts) {
            r = rand() % map->rows;
            c = rand() % map->cols;
            char cell = map->cells[map_index(map, r, c)];
            if (cell == '.' && !(r == map->player_row && c == map->player_col)) {
                // Проверяем, нет ли уже сущности здесь
                int occupied = 0;
                for (int j = 0; j < count; ++j) {
                    if (entities[j].x == r && entities[j].y == c && entities[j].is_alive) {
                        occupied = 1; break;
                    }
                }
                if (!occupied) { is_valid = 1; break; }
            }
        }
        if (!is_valid) continue;

        Entity *e = &entities[count];
        e->x = r; e->y = c; e->is_alive = 1;
        
        int type_roll = rand() % 100;
        if (type_roll < 40) { // Дерево
            e->type = ENT_TREE; e->symbol = 'T'; e->drop_item_id = ITEM_WOOD;
            e->hp = e->max_hp = (int)(ENTITY_MAX_HP_BASE * multiplier);
            e->attack = 0; e->defense = ENTITY_DEFENSE_BASE;
        } else if (type_roll < 70) { // Камень
            e->type = ENT_ROCK; e->symbol = 'R'; e->drop_item_id = ITEM_STONE;
            e->hp = e->max_hp = (int)(ENTITY_MAX_HP_BASE * 1.5 * multiplier);
            e->attack = 0; e->defense = ENTITY_DEFENSE_BASE * 2;
        } else if (type_roll < 85) { // Аптечка
            e->type = ENT_HEAL; e->symbol = '+'; e->drop_item_id = 0;
            e->hp = e->max_hp = 1; e->attack = 0; e->defense = 0;
        } else if (type_roll < 95) { // Монстр
            e->type = ENT_MONSTER; e->symbol = 'M'; e->drop_item_id = ITEM_IRON;
            e->hp = e->max_hp = (int)(ENTITY_MAX_HP_BASE * 1.2 * multiplier);
            e->attack = (int)(ENTITY_ATTACK_BASE * multiplier);
            e->defense = ENTITY_DEFENSE_BASE;
        } else { // Сундук (Вариант 9)
            e->type = ENT_CHEST; e->symbol = 'C'; e->drop_item_id = ITEM_CLOTH;
            e->hp = e->max_hp = (int)(ENTITY_MAX_HP_BASE * multiplier);
            e->attack = 0; e->defense = 0;
        }
        count++;
    }
    *out_count = count;
    return entities;
}

void free_entities(Entity **entities) {
    if (entities && *entities) {
        printf("[Память] Память массива сущностей по адресу %p освобождена.\n", (void*)*entities);
        free(*entities);
        *entities = NULL;
    }
}

Entity *get_entity_at(Entity *entities, int count, int x, int y) {
    for (int i = 0; i < count; ++i) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) {
            return &entities[i];
        }
    }
    return NULL;
}

static int calculate_damage(int attack, int defense) {
    int dmg = attack - (defense / 2);
    return dmg < 1 ? 1 : dmg;
}

void handle_interaction(Player *player, Entity *entity, char *last_event, char item_names[MAX_ITEMS][MAX_NAME_LEN], int level_depth) {
    if (entity->type == ENT_TREE || entity->type == ENT_ROCK) {
        player->stamina -= 2; // Тратим 2 выносливости на удар
        int dmg = calculate_damage(player->attack, entity->defense);
        entity->hp -= dmg;
        
        player->stats.max_damage_dealt = max_int(player->stats.max_damage_dealt, dmg);
         
        if (entity->hp <= 0) {
            entity->is_alive = 0;
             player->stats.resources_gathered++;
            
            // Поиск свободного слота
            int slot = -1;
            for (int i = 0; i < INVENTORY_SIZE; ++i) {
                if (player->inventory[i] == EMPTY_SLOT) { slot = i; break; }
            }
            if (slot != -1) {
                player->inventory[slot] = entity->drop_item_id;
                snprintf(last_event, 128, "Вы разрушили объект и получили: %s!", item_names[entity->drop_item_id]);
            } else {
                snprintf(last_event, 128, "Рюкзак полон! Ресурс потерян.");
            }
        } else {
            snprintf(last_event, 128, "Вы ударили объект на %d урона. (Осталось HP: %d)", dmg, entity->hp);
        }
    } 
    else if (entity->type == ENT_HEAL) {
        entity->is_alive = 0;
        player->stats.heal_picked++;
		player->hp += 20; player->stamina += 20;
        player->hp += 20; player->stamina += 20;
        if (player->hp > player->max_hp) player->hp = player->max_hp;
        if (player->stamina > player->max_stamina) player->stamina = player->max_stamina;
        snprintf(last_event, 128, "Вы собрали аптечку (+20 HP, +20 Stamina).");
    }
    else if (entity->type == ENT_CHEST) {
        entity->is_alive = 0;
        if (rand() % 100 < MIMIC_CHANCE) {
            // Это Мимик! Заменяем на монстра, масштабированного на +3 этажа
            entity->is_alive = 1; // Он еще жив!
            entity->type = ENT_MONSTER; entity->symbol = 'M';
            float multiplier = 1.0f + (level_depth + MIMIC_DEPTH_BONUS - 1) * ENTITY_SCALING_FACTOR;
            entity->max_hp = (int)(ENTITY_MAX_HP_BASE * 1.5 * multiplier);
            entity->hp = entity->max_hp;
            entity->attack = (int)(ENTITY_ATTACK_BASE * 1.5 * multiplier);
            snprintf(last_event, 128, "О БОЖЕ! Это был МИМИК (Этаж +3)!");
        } else {
            player->gold += GOLD_PER_CHEST;
            snprintf(last_event, 128, "Вы открыли сундук и нашли %d золота!", GOLD_PER_CHEST);
        }
    }
    else if (entity->type == ENT_MONSTER) {
        // Игрок бьет монстра
        int player_dmg = calculate_damage(player->attack, entity->defense);
        entity->hp -= player_dmg;
        player->stats.max_damage_dealt = max_int(player->stats.max_damage_dealt, player_dmg);
        if (entity->hp <= 0) {
            entity->is_alive = 0;
            player->gold += GOLD_PER_MONSTER;
            player->stats.monsters_killed++;
            snprintf(last_event, 128, "Монстр побежден! Вы получили %d золота.", GOLD_PER_MONSTER);
        } else {
            // Монстр бьет игрока
            int monster_dmg = calculate_damage(entity->attack, player->defense);
            player->hp -= monster_dmg;
            player->stats.max_damage_taken = max_int(player->stats.max_damage_taken, monster_dmg);
            snprintf(last_event, 128, "Бой! Вы нанесли %d урона. Монстр ударил вас на %d.", player_dmg, monster_dmg);
        }
    }
}
