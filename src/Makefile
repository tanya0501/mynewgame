CC = gcc
CFLAG = -std=c11 -Wall -Wextra -g
LDFLAGS = -static

TARGET = farm_game

SRCS    = main.c player.c map.c entity.c utils.c save.c corpse.c
HDRS    = player.h map.h entity.h utils.h save.h corpse.h
OBJS    = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
	
rebuild: clean all

.PHONY: all clean rebuild
