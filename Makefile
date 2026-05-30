CC     = gcc
CFLAGS = -Wall -Wextra -Iinclude -pthread
SRC    = src/main.c src/ssh_honey.c src/ftp_honey.c src/logger.c
TARGET = honeypot

all:
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)
