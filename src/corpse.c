#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "corpse.h"

int corpse_exists(void) {
    FILE *f = fopen(CORPSE_FILE, "r");
    if (!f) return 0;
    fclose(f);
    return 1;
}

int corpse_save(int floor, int row, int col, int gold, int item_id) {
    FILE *f = fopen(CORPSE_FILE, "w");
    if (!f) {
        printf("[Ошибка] Не удалось записать '%s'!\n", CORPSE_FILE);
        return 0;
    }
    /* Простой текстовый формат: 5 чисел через пробел */
    fprintf(f, "%d %d %d %d %d\n", floor, row, col, gold, item_id);
    fclose(f);
    printf("[Потерянный лут] Ваш рюкзак (%d золота, предмет ID %d) остался на этаже %d (%d,%d).\n",
           gold, item_id, floor, row, col);
    return 1;
}

int corpse_load(CorpseData *out) {
    if (!out) return 0;
    out->valid = 0;
    FILE *f = fopen(CORPSE_FILE, "r");
    if (!f) return 0;

    if (fscanf(f, "%d %d %d %d %d",
               &out->floor, &out->row, &out->col,
               &out->gold, &out->item_id) != 5) {
        fclose(f);
        printf("[Ошибка] Файл '%s' повреждён — удаляем.\n", CORPSE_FILE);
        remove(CORPSE_FILE);
        return 0;
    }
    fclose(f);
    out->valid = 1;
    return 1;
}

void corpse_remove(void) {
    if (remove(CORPSE_FILE) == 0) {
        printf("[Возврат лута] Файл '%s' удалён.\n", CORPSE_FILE);
    }
}
