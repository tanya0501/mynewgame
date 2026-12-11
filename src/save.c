#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "save.h"
#include "utils.h"

/* Формат текстовый, строго в порядке записи.
   Указатели НЕ пишем — только данные. */

int save_game(const Player *player, int day, int hour, const char *filename) {
    if (!player) return 0;
    FILE *f = fopen(filename, "w");
    if (!f) {
        printf("[Ошибка] Не удалось открыть '%s' для записи!\n", filename);
        return 0;
    }

    fprintf(f, "DAY %d\n", day);
    fprintf(f, "HOUR %d\n", hour);
    fprintf(f, "NAME %s\n", player->name);
    fprintf(f, "ATTACK %d\n", player->attack);
    fprintf(f, "DEFENSE %d\n", player->defense);
    fprintf(f, "HP %d %d\n", player->hp, player->max_hp);
    fprintf(f, "STAMINA %d %d\n", player->stamina, player->max_stamina);
    fprintf(f, "HUNGER %d\n", player->hunger);
    fprintf(f, "GOLD %d\n", player->gold);

    fprintf(f, "INVENTORY");
    for (int i = 0; i < INVENTORY_SIZE; ++i)
        fprintf(f, " %d", player->inventory[i]);
    fprintf(f, "\n");

    fprintf(f, "STATS %lld %d %d %d %d %d %d %.2f %.2f\n",
            player->stats.total_steps,
            player->stats.resources_gathered,
            player->stats.heal_picked,
            player->stats.monsters_killed,
            player->stats.max_floor_reached,
            player->stats.max_damage_dealt,
            player->stats.max_damage_taken,
            player->stats.min_floor_time_sec,
            player->stats.total_play_time_sec);

    fclose(f);
    printf("[Сохранение] Персонаж '%s' сохранён в '%s'.\n", player->name, filename);
    return 1;
}

int load_game(Player **player, int *day, int *hour, const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        printf("[Ошибка] Файл сохранения '%s' не найден!\n", filename);
        return 0;
    }

    Player *p = malloc(sizeof(Player));
    if (!p) {
        printf("[Ошибка] Нет памяти под загрузку!\n");
        fclose(f);
        return 0;
    }
    memset(p, 0, sizeof(Player));
    for (int i = 0; i < INVENTORY_SIZE; ++i) p->inventory[i] = EMPTY_SLOT;

    char line[BUFFER_SIZE];
    int ok = 1;

    while (fgets(line, sizeof(line), f)) {
        remove_newline(line);
        if (strlen(line) == 0) continue;

        if (sscanf(line, "DAY %d", day) == 1) continue;
        if (sscanf(line, "HOUR %d", hour) == 1) continue;
        if (sscanf(line, "NAME %63[^\n]", p->name) == 1) continue;
        if (sscanf(line, "ATTACK %d", &p->attack) == 1) continue;
        if (sscanf(line, "DEFENSE %d", &p->defense) == 1) continue;
        if (sscanf(line, "HP %d %d", &p->hp, &p->max_hp) == 2) continue;
        if (sscanf(line, "STAMINA %d %d", &p->stamina, &p->max_stamina) == 2) continue;
        if (sscanf(line, "HUNGER %d", &p->hunger) == 1) continue;
        if (sscanf(line, "GOLD %d", &p->gold) == 1) continue;

        if (strncmp(line, "INVENTORY", 9) == 0) {
            char *tok = strtok(line + 9, " ");
            int idx = 0;
            while (tok && idx < INVENTORY_SIZE) {
                p->inventory[idx++] = atoi(tok);
                tok = strtok(NULL, " ");
            }
            continue;
        }

        if (strncmp(line, "STATS", 5) == 0) {
            if (sscanf(line + 5, "%lld %d %d %d %d %d %d %lf %lf",
                       &p->stats.total_steps,
                       &p->stats.resources_gathered,
                       &p->stats.heal_picked,
                       &p->stats.monsters_killed,
                       &p->stats.max_floor_reached,
                       &p->stats.max_damage_dealt,
                       &p->stats.max_damage_taken,
                       &p->stats.min_floor_time_sec,
                       &p->stats.total_play_time_sec) != 9) {
                ok = 0;
            }
            continue;
        }
    }
    fclose(f);

    if (!ok) {
        printf("[Ошибка] Файл сохранения повреждён!\n");
        free(p);
        return 0;
    }

    /* Освобождаем предыдущего персонажа (если был) */
    if (*player) {
        printf("[Память] Память структуры по адресу %p освобождена.\n", (void *)*player);
        free(*player);
    }
    *player = p;
    printf("[Загрузка] Персонаж '%s' загружен из '%s'.\n", p->name, filename);
    return 1;
}
