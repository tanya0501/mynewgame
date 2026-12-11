#ifndef CORPSE_H
#define CORPSE_H

#include "player.h"

#define CORPSE_FILE "corpse.dat"

typedef struct {
    int valid;        // 1 — есть запись, 0 — нет
    int floor;        // этаж, где погибли
    int row, col;     // координаты смерти
    int gold;         // потерянное золото
    int item_id;      // потерянный предмет (последний из рюкзака)
} CorpseData;

/* Проверяет, существует ли corpse.dat. Возвращает 1, если есть. */
int corpse_exists(void);

/* Записывает тело в corpse.dat. */
int corpse_save(int floor, int row, int col, int gold, int item_id);

/* Читает corpse.dat в структуру. Возвращает 1 при успехе. */
int corpse_load(CorpseData *out);

/* Удаляет corpse.dat. */
void corpse_remove(void);

#endif /* CORPSE_H */
