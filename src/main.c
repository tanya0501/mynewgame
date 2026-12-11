#ifdef _WIN32
#include <windows.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "utils.h"
#include "player.h"
#include "corpse.h"
#include "map.h"
#include "entity.h"
#include "save.h"

#define NIGHT_HOUR 2
#define MORNING_HOUR 8
#define HOURS_IN_DAY 24
#define HUNGER_LOSS_PER_HOUR 5
#define SAVE_FILE_DEFAULT "save.txt"

static void show_time(int day, int hour) {
    printf("Текущее время: День %d, %02d:00\n", day, hour);
}

static void print_menu(const Player *player) {
    printf("\n==================================================\n");
    printf(" Ферма игрока: %s\n", player == NULL ? "[Персонаж не создан]" : player->name);
    printf("==================================================\n");
    printf(" [0] Выход\n");
    printf(" [1] Создать / пересоздать персонажа\n");
    printf(" [2] Карточка персонажа\n");
    printf(" [3] Посмотреть инвентарь\n");
    printf(" [4] Положить предмет в слот\n");
    printf(" [5] Выбросить предмет\n");
    printf(" [6] Ревизия ресурсов\n");
    printf(" [7] Поиск предмета в рюкзаке по названию\n");
    printf(" [8] Записать состояние в дневник фермера (%s)\n", DIARY_FILE);
    printf(" [9] Проверить рецепты крафта (%s -> %s)\n", INPUT_FILE, OUTPUT_FILE);
    printf(" [10] Исследовать лес\n");
    printf(" [11] Время и отдых\n");
    printf(" [12] Сохранить персонажа (S)\n");
    printf(" [13] Загрузить персонажа (L)\n");
    printf(" [14] Показать статистику (P)\n");
    printf("--------------------------------------------------\n");
}

static void time_and_rest_menu(int *day, int *hour, Player *player) {
    int choice;
    do {
        printf("\n--- РЕЖИМ ВРЕМЕНИ И ОТДЫХА ---\n");
        printf(" 1 — Посмотреть на часы\n");
        printf(" 2 — Пропустить время (Поработать)\n");
        printf(" 3 — Отдых (Лечь спать)\n");
        printf(" 0 — Назад в главное меню\n");
        choice = get_valid_int(0, 3, "Выберите действие (0-3): ");

        if (choice == 1) {
            show_time(*day, *hour);
        } else if (choice == 2) {
            int until_night = (*hour < NIGHT_HOUR) ? NIGHT_HOUR - *hour : 24 - *hour + NIGHT_HOUR;
            printf("Вы можете пропустить до %d часов (до ночи 02:00).\n", until_night);
            int hours = get_valid_int(1, until_night, "Сколько часов пропустить? ");
            int total_hours = *hour + hours;
            *day += total_hours / HOURS_IN_DAY;
            *hour = total_hours % HOURS_IN_DAY;

            if (player != NULL) {
                player->hunger -= hours * HUNGER_LOSS_PER_HOUR;
                if (player->hunger < 0) player->hunger = 0;
            }
            printf("Время промотано. ");
            show_time(*day, *hour);
        } else if (choice == 3) {
            (*day)++;
            *hour = MORNING_HOUR;
            if (player != NULL) {
                player->hp = player->max_hp;
                player->stamina = player->max_stamina;
                player->hunger = MAX_HUNGER;
            }
            printf("Вы хорошо выспались! Наступило утро нового дня.\n");
            show_time(*day, *hour);
        }
    } while (choice != 0);
}

static void log_trip_to_diary(int day, int floor, int gold_earned, int monsters_killed) {
    FILE *f = fopen(DIARY_FILE, "a");
    if (!f) return;
    fprintf(f, "--- ОТЧЕТ О ПОХОДЕ ---\n");
    fprintf(f, "День: %d | Этаж: %d\n", day, floor);
    fprintf(f, "Золота добыто: %d | Монстров побеждено: %d\n", gold_earned, monsters_killed);
    fprintf(f, "----------------------\n\n");
    fclose(f);
}

/* Хелпер экстренной эвакуации (5.1) */
static void emergency_evacuation(Player *player, GameMap *map,
                                 int *day, int distance,
                                 int *monsters_killed, int start_gold,
                                 char *last_event) {
    if (!player) return;

    int lost_gold = player->gold / 2;
    player->gold -= lost_gold;

    int lost_item = take_last_item(player);

    if (lost_gold > 0 || lost_item != EMPTY_SLOT) {
        corpse_save(distance, map->player_row, map->player_col,
                    lost_gold, lost_item);
        snprintf(last_event, 256,
                 "Вы потеряли %d золота и предмет (ID %d) на этаже %d (%d,%d)!",
                 lost_gold, lost_item, distance,
                 map->player_row, map->player_col);
    }

    if (player->hp <= 0) player->hp = 1;

    printf("\n[ЭВАКУАЦИЯ] Вы без сил! Половина золота и последний предмет потеряны.\n");

    log_trip_to_diary(*day, distance, player->gold - start_gold, *monsters_killed);
}

/* Восстановление маркера X после create_map (5.4) */
static void restore_corpse_marker(GameMap *map, int distance,
                                  char *last_event, size_t last_event_size) {
    CorpseData corpse = {0};
    if (corpse_load(&corpse) && corpse.valid && corpse.floor == distance) {
        place_corpse_marker(map, corpse.row, corpse.col);
        snprintf(last_event, last_event_size,
                 "На этаже %d лежит ваш потерянный рюкзак (X)!", distance);
    }
}

static void run_map_game(Player *player, int *day, int *hour,
                         char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!check_player_exists(player)) return;
    if (player->hp <= 0) {
        printf("[Поход невозможен] Вы без сознания! Поспите.\n");
        return;
    }
    if (player->stamina <= 0 || (*hour >= NIGHT_HOUR && *hour < MORNING_HOUR)) {
        printf("[Поход невозможен] Вы слишком устали или на улице ночь (02:00 - 08:00)!\n");
        return;
    }

    GameMap map = {0};
    char command;
    int distance = 1;
    int steps = 0;

    int start_gold = player->gold;
    int monsters_killed = 0;
    char last_event[256] = "Вы вошли в лес.";

    if (!create_map(&map, distance)) return;

    /* 5.4 — место 1: восстановить X на стартовом этаже */
    restore_corpse_marker(&map, distance, last_event, sizeof(last_event));

    int entity_count = 0;
    Entity *entities = init_entities(&map, distance, &entity_count);

    for (;;) {
        print_map(&map, player, *day, *hour, entities, entity_count, last_event);
        printf("Ваш ход: ");

        if (scanf(" %c", &command) != 1) {
            clear_input_buffer();
            printf("[Ошибка] Не удалось прочитать команду.\n");
            continue;
        }

        if (command == 'e' || command == 'E') {
            eat_food(player, item_names);
            continue;
        }

        if (command == 'q' || command == 'Q') {
            char cell_now = map.cells[map_index(&map, map.player_row, map.player_col)];
            if (cell_now == '^') {
                printf("Вы безопасно вернулись домой! Заработанное золото сохранено.\n");
                log_trip_to_diary(*day, distance, player->gold - start_gold, monsters_killed);
                break;
            }
            printf("Вернуться домой можно только с клетки лагеря ^.\n");
            continue;
        }

        int new_row = map.player_row;
        int new_col = map.player_col;
        int crossed_edge = 0;

        if (command == 'w' || command == 'W') new_row--;
        else if (command == 's' || command == 'S') new_row++;
        else if (command == 'a' || command == 'A') new_col--;
        else if (command == 'd' || command == 'D') new_col++;
        else { printf("[Ошибка] Неизвестная команда.\n"); continue; }

        if (new_row < 0) { new_row = map.rows - 1; crossed_edge = 1; }
        else if (new_row >= map.rows) { new_row = 0; crossed_edge = 1; }
        if (new_col < 0) { new_col = map.cols - 1; crossed_edge = 1; }
        else if (new_col >= map.cols) { new_col = 0; crossed_edge = 1; }

        Entity *target_entity = get_entity_at(entities, entity_count, new_row, new_col);

        if (target_entity) {
            handle_interaction(player, target_entity, last_event, item_names, distance);
            if (target_entity->type == ENT_MONSTER && target_entity->hp <= 0)
                monsters_killed++;

            /* 5.3 — смерть в бою */
            if (player->hp <= 0) {
                emergency_evacuation(player, &map, day, distance,
                                     &monsters_killed, start_gold, last_event);
                break;
            }
        } else {
            /* Обычное движение */
            char dest_cell = map.cells[map_index(&map, new_row, new_col)];
            if (is_blocked(dest_cell)) {
                snprintf(last_event, sizeof(last_event), "Пройти нельзя: препятствие.");
                continue;
            }

            map.player_row = new_row;
            map.player_col = new_col;
            player->stamina -= STEP_STAMINA_COST;
            steps++;
            player->stats.total_steps++;

            if (steps % 5 == 0) {
                player->hunger -= HUNGER_LOSS_PER_FIVE_STEPS;
                if (player->hunger < 0) player->hunger = 0;
                snprintf(last_event, sizeof(last_event), "Вы устали и проголодались.");
            }

            if (crossed_edge) {
                map.edge_transitions++;
                if (map.edge_transitions >= 3 && !portal_exists(&map)) {
                    place_portal(&map);
                    snprintf(last_event, sizeof(last_event), "В лесу открылся портал (P)!");
                }
            }
        }

        /* Один раз объявляем current_cell после возможного движения */
        char current_cell = map.cells[map_index(&map, map.player_row, map.player_col)];

        if (current_cell == 'P') {
            player->stamina -= NEW_MAP_STAMINA_COST;
            int total_hours = *hour + NEW_MAP_HOUR_COST;
            *day += total_hours / HOURS_IN_DAY;
            *hour = total_hours % HOURS_IN_DAY;
            distance++;

            if (distance > player->stats.max_floor_reached)
                player->stats.max_floor_reached = distance;

            int reward = GOLD_REWARD_MULTIPLIER * distance;
            player->gold += reward;

            snprintf(last_event, sizeof(last_event),
                     "Переход на этаж %d! Награда: +%d золота.", distance, reward);

            free_map(&map);
            free_entities(&entities);

            if (player->stamina <= 0 || (*hour >= NIGHT_HOUR && *hour < MORNING_HOUR)) {
                printf("[ОБМОРОК/НОЧЬ] У вас не осталось сил или наступила ночь!\n");
                emergency_evacuation(player, &map, day, distance,
                                     &monsters_killed, start_gold, last_event);
                break;
            }

            if (!create_map(&map, distance)) break;

            /* 5.4 — место 2: восстановить X на новом этаже */
            restore_corpse_marker(&map, distance, last_event, sizeof(last_event));

            entities = init_entities(&map, distance, &entity_count);
        }

        /* 5.5 — возврат лута при шаге на X */
        if (current_cell == CORPSE_SYMBOL) {
            CorpseData corpse = {0};
            if (corpse_load(&corpse) && corpse.valid && corpse.floor == distance) {
                player->gold += corpse.gold;

                if (corpse.item_id != EMPTY_SLOT) {
                    int slot = -1;
                    for (int i = 0; i < INVENTORY_SIZE; ++i) {
                        if (player->inventory[i] == EMPTY_SLOT) { slot = i; break; }
                    }
                    if (slot != -1) {
                        player->inventory[slot] = corpse.item_id;
                        snprintf(last_event, sizeof(last_event),
                                 "Вы нашли рюкзак: +%d золота и предмет ID %d!",
                                 corpse.gold, corpse.item_id);
                    } else {
                        snprintf(last_event, sizeof(last_event),
                                 "Вы нашли рюкзак: +%d золота (предмет ID %d не влез).",
                                 corpse.gold, corpse.item_id);
                    }
                } else {
                    snprintf(last_event, sizeof(last_event),
                             "Вы нашли рюкзак: +%d золота!", corpse.gold);
                }

                map.cells[map_index(&map, map.player_row, map.player_col)] = '.';
                corpse_remove();
            } else {
                map.cells[map_index(&map, map.player_row, map.player_col)] = '.';
                snprintf(last_event, sizeof(last_event), "Здесь ничего не было.");
            }
        }

        if (player->hunger < HUNGER_DANGER_LIMIT && player->hunger > 0) {
            player->hp -= LOW_HUNGER_HP_LOSS;
            snprintf(last_event, sizeof(last_event),
                     "Голод! Потеряно %d HP.", LOW_HUNGER_HP_LOSS);
        }

        /* 5.3 — обморок/голод/ночь в конце итерации */
        if (player->hp <= 0 || player->stamina <= 0 ||
            (*hour >= NIGHT_HOUR && *hour < MORNING_HOUR)) {
            emergency_evacuation(player, &map, day, distance,
                                 &monsters_killed, start_gold, last_event);
            break;
        }
    }

    free_map(&map);
    free_entities(&entities);
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    int current_day = 1;
    int current_hour = MORNING_HOUR;
    Player *player = NULL;
    char item_names[MAX_ITEMS][MAX_NAME_LEN];

    load_item_catalog(item_names);

    if (argc > 1) {
        printf("Загружаем профиль из файла: %s\n", argv[1]);
        if (!load_game(&player, &current_day, &current_hour, argv[1])) {
            printf("[Старт] Файл '%s' не загружен — начинаем без персонажа.\n", argv[1]);
        }
    }

    time_t session_start = time(NULL);

    while (1) {
        print_menu(player);
        int choice = get_valid_int(0, 14, "Выберите пункт (0-14): ");

        switch (choice) {
            case 0:
                if (player) {
                    player->stats.total_play_time_sec += difftime(time(NULL), session_start);
                }
                free_player(&player);
                printf("\nСохранение завершено. До свидания!\n");
                return 0;

            case 1:
                if (player != NULL) {
                    int confirm = get_valid_int(0, 1,
                        "Персонаж уже существует! Пересоздать? (1 — Да, 0 — Нет): ");
                    if (confirm == 0) break;
                    free_player(&player);
                }
                player = create_player();
                break;

            case 2:
                if (check_player_exists(player))
                    show_player_card(player, current_day, current_hour, item_names);
                break;

            case 3:
                if (check_player_exists(player)) show_inventory(player, item_names);
                break;

            case 4:
                if (check_player_exists(player)) put_item(player, item_names);
                break;

            case 5:
                if (check_player_exists(player)) drop_item(player, item_names);
                break;

            case 6:
                if (check_player_exists(player)) audit_resources(player);
                break;

            case 7:
                if (check_player_exists(player)) search_item_by_name(player, item_names);
                break;

            case 8:
                if (check_player_exists(player))
                    save_diary(player, current_day, current_hour, item_names);
                break;

            case 9:
                if (check_player_exists(player)) check_crafting_recipes(player, item_names);
                break;

            case 10:
                if (check_player_exists(player))
                    run_map_game(player, &current_day, &current_hour, item_names);
                break;

            case 11:
                time_and_rest_menu(&current_day, &current_hour, player);
                break;

            case 12:
                if (check_player_exists(player))
                    save_game(player, current_day, current_hour, SAVE_FILE_DEFAULT);
                break;

            case 13:
                load_game(&player, &current_day, &current_hour, SAVE_FILE_DEFAULT);
                break;

            case 14:
                show_stats(player);
                break;

            default:
                break;
        }
    }

    return 0;
}
