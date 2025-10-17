# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -pthread

# Source files
NET_SRC = networking.c
CHAT_SRC = chat.c
SERVER_SRC = server.c
CLIENT_SRC = client.c

# Object files
NET_OBJ = $(NET_SRC:.c=.o)
CHAT_OBJ = $(CHAT_SRC:.c=.o)
SERVER_OBJ = $(SERVER_SRC:.c=.o)
CLIENT_OBJ = $(CLIENT_SRC:.c=.o)

# Executable names
SERVER_EXEC = server
CLIENT_EXEC = client

all: $(SERVER_EXEC) $(CLIENT_EXEC)

# Rule to build the server executable
$(SERVER_EXEC): $(SERVER_OBJ) $(NET_OBJ) $(CHAT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# Rule to build the client executable
$(CLIENT_EXEC): $(CLIENT_OBJ) $(NET_OBJ) $(CHAT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# Generic rule to compile .c files into .o files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o $(SERVER_EXEC) $(CLIENT_EXEC)