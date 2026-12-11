#ifndef SAVE_H
#define SAVE_H

#include "player.h"

/* day/hour сохраняются/загружаются вместе с персонажем */
int save_game(const Player *player, int day, int hour, const char *filename);
/* Возвращает 1 при успехе. day/hour заполняются из файла. */
int load_game(Player **player, int *day, int *hour, const char *filename);

#endif /* SAVE_H */
