#include "chat.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h> // For the mutex

// A mutex to protect writing to the screen
static pthread_mutex_t screen_lock = PTHREAD_MUTEX_INITIALIZER;

void handle_server_session(int client_fd) {
    // TODO:
    // 1. Open a log file (e.g., "chat_log.txt") in append mode.
    // 2. Enter a loop:
    //    a. Read a message from the client using read().
    //    b. If read() returns 0, client disconnected, so break the loop.
    //    c. Print the message to the server's console.
    //    d. Write the message to the log file.
    // 3. Close the log file and the client socket.
}

void start_client_sender(int server_fd, const char* user_name) {
    // TODO:
    // 1. Enter a loop:
    //    a. Read a line of text from the user's keyboard (stdin) using fgets().
    //    b. Prepend the user's name to the message (e.g., "You: message").
    //    c. Write the formatted message to the server using write().
}

void start_client_receiver(void* socket_fd_ptr) {
    int server_fd = *(int*)socket_fd_ptr;
    // TODO:
    // 1. Enter a loop:
    //    a. Read a message from the server using read().
    //    b. If read() returns 0, server disconnected, break loop.
    //    c. Lock the screen mutex: pthread_mutex_lock(&screen_lock);
    //    d. Print the message to the screen.
    //    e. Unlock the screen mutex: pthread_mutex_unlock(&screen_lock);
}