# Compiler settings
CC := gcc
# Common flags: show all warnings and enable pthreads
CFLAGS := -Wall -Wextra -pthread

# Source files for our single program
# We add host.c and join.c
SRCS := chatapp.c host.c join.c networking.c chat.c

# Object files (automatically derived from source)
OBJS := $(SRCS:.c=.o)

# Name of the final program
EXEC := app

# Default goal: build the chatapp
all: $(EXEC)

# Link the program
$(EXEC): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Generic rule to compile .c files into .o files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up build files
clean:
	rm -f $(OBJS) $(EXEC)

# Tell Make that 'all' and 'clean' are not files
.PHONY: all clean