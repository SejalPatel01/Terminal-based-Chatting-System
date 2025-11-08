# -----------------------------------------------------------------------------
# Simple, beginner-friendly Makefile for the Terminal-based-Chatting-System
#
# Usage examples:
#   make            # builds both server and client (default target)
#   make server     # builds only the server executable
#   make client     # builds only the client executable
#   make clean      # remove object files and binaries
#   make help       # show this help message
#
# Notes for beginners:
# - Variables are used to avoid repeating values (e.g., compiler flags)
# - .PHONY declares non-file targets so Make won't be confused if a file
#   with the same name exists in the directory.
# - Pattern rules (e.g. %.o: %.c) tell Make how to build object files
#   from C source files without writing one rule per file.
# -----------------------------------------------------------------------------

# Compiler settings
CC := gcc
# Common flags: show all warnings and enable pthreads
CFLAGS := -Wall -Wextra -pthread

# Source files (one per module). Update these if you add/remove files.
NET_SRC := networking.c
CHAT_SRC := chat.c
SERVER_SRC := server.c
CLIENT_SRC := client.c

# Object files (automatically derived from the source file lists)
NET_OBJ := $(NET_SRC:.c=.o)
CHAT_OBJ := $(CHAT_SRC:.c=.o)
SERVER_OBJ := $(SERVER_SRC:.c=.o)
CLIENT_OBJ := $(CLIENT_SRC:.c=.o)

# Names of the produced executables
SERVER_EXEC := server
CLIENT_EXEC := client

# Default goal: build both server and client
all: $(SERVER_EXEC) $(CLIENT_EXEC)

# -----------------------------------------------------------------------------
# Build rules
# Link server: combine server.o + shared objects
$(SERVER_EXEC): $(SERVER_OBJ) $(NET_OBJ) $(CHAT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# Link client: combine client.o + shared objects
$(CLIENT_EXEC): $(CLIENT_OBJ) $(NET_OBJ) $(CHAT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# Generic compilation rule: .c -> .o
# $< is the first prerequisite (the .c file), $@ is the target (the .o file)
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# -----------------------------------------------------------------------------
# Helpful convenience targets

.PHONY: all clean help build-server build-client

# Show a short help message with available targets

help:
	@printf "Available targets:\n"
	@printf "  %-10s %s\n" "all"     "Build both $(SERVER_EXEC) and $(CLIENT_EXEC)"
	@printf "  %-10s %s\n" "server"  "Build only the server executable"
	@printf "  %-10s %s\n" "build-server"  "Build only the server executable"
	@printf "  %-10s %s\n" "build-client"  "Build only the client executable"
	@printf "  %-10s %s\n" "clean"   "Remove build artifacts"
	@printf "  %-10s %s\n" "help"    "Show this message"

# Convenience targets to build only server or only client (avoid name clash)
build-server: $(SERVER_EXEC)

build-client: $(CLIENT_EXEC)

# Remove generated files. Use -f to ignore missing files.
clean:
	rm -f $(NET_OBJ) $(CHAT_OBJ) $(SERVER_OBJ) $(CLIENT_OBJ) $(SERVER_EXEC) $(CLIENT_EXEC)

# End of Makefile