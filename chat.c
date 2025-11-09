#include "chat.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h> // For the mutex

// A mutex to protect writing to the screen
static pthread_mutex_t screen_lock = PTHREAD_MUTEX_INITIALIZER;

/**
 * @brief This function is no longer used by our new threaded server.
 * The logic has been replaced by handle_client_thread() in server.c.
 */
void handle_server_session(int client_fd) {
    // This function is now OBSOLETE.
    // (We'll just leave it empty)
    (void)client_fd; // Suppress "unused parameter" warning
}

/**
 * @brief Runs in the client's main thread, reading from the keyboard.
 */
void start_client_sender(int server_fd, const char* user_name) {
    char keyboard_input[1024]; // Buffer for user's keyboard
    char message_buffer[2048]; // Buffer for the formatted message

    printf("Connected! Type your message and press Enter. (Type 'exit' to quit)\n");

    // 1. Loop forever, reading from the user's keyboard
    while (1) {
        // 1a. Read a line of text from stdin (the keyboard)
        if (fgets(keyboard_input, sizeof(keyboard_input), stdin) == NULL) {
            // This happens if stdin is closed (e.g., Ctrl+D)
            printf("Disconnecting...\n");
            break; // Exit loop
        }

        // Check if the user wants to quit
        if (strncmp(keyboard_input, "exit\n", 5) == 0) {
            printf("Disconnecting...\n");
            break; // Exit loop
        }

        // 1b. Prepend the user's name to the message
        // user_name already has the newline stripped (from our previous fix)
        // keyboard_input still has a newline, which is good!
        snprintf(message_buffer, sizeof(message_buffer), "%s: %s", user_name, keyboard_input);

        // 1c. Write the formatted message to the server
        if (write(server_fd, message_buffer, strlen(message_buffer)) < 0) {
            perror("write to server failed");
            break; // Exit loop on error
        }
    }

    // Loop is broken, so close the connection
    //close(server_fd);
    // Note: Closing the socket here will cause the receiver thread's
    // read() to return 0, which will make it exit cleanly.
}

/**
 * @brief Runs in a separate thread, reading messages from the server.
 */
void start_client_receiver(void* socket_fd_ptr) {
    int server_fd = *(int*)socket_fd_ptr;
    char buffer[2048]; // Buffer for incoming messages
    ssize_t bytes_read;

    // 1. Loop forever, reading from the server
    // read() is a blocking call; it will wait here for data.
    while ((bytes_read = read(server_fd, buffer, sizeof(buffer) - 1)) > 0) {
        // 1a. Null-terminate the received data
        buffer[bytes_read] = '\0';

        // 1c. Lock the screen mutex
        // This prevents the server's message from garbling our own typing
        pthread_mutex_lock(&screen_lock);

        // 1d. Print the message to the screen
        printf("\n%s", buffer); // Server message already has a newline
        // We also print our own prompt again to make it look clean
        printf("You: ");
        fflush(stdout); // Force the "You: " to print immediately

        // 1e. Unlock the screen mutex
        pthread_mutex_unlock(&screen_lock);

        // Clear the buffer
        memset(buffer, 0, sizeof(buffer));
    }

    // 1b. If read() returns 0 or -1, the server disconnected
    // We don't need to lock here, the sender thread is likely already done.
    if (bytes_read == 0) {
        printf("\nServer disconnected. Press Enter to exit.\n");
    } else if (bytes_read < 0) {
        // This might happen if the sender thread closes the socket
        printf("\nConnection closed. Press Enter to exit.\n");
    }

    // Ensure the main thread (sender) can exit its loop
    //close(server_fd); // Close our end
}