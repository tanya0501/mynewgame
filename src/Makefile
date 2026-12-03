CC = gcc
CFLAGS = -Wall -Wextra -std=c99
OBJS = main.o player.o map.o utils.o entity.o
TARGET = farm_game

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

main.o: main.c player.h map.h utils.h entity.h
	$(CC) $(CFLAGS) -c main.c

player.o: player.c player.h utils.h
	$(CC) $(CFLAGS) -c player.c

map.o: map.c map.h player.h entity.h
	$(CC) $(CFLAGS) -c map.c

entity.o: entity.c entity.h player.h map.h
	$(CC) $(CFLAGS) -c entity.c

utils.o: utils.c utils.h
	$(CC) $(CFLAGS) -c utils.c

clean:
	rm -f $(OBJS) $(TARGET)
