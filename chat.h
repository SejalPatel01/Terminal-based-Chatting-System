#ifndef CHAT_H
#define CHAT_H
#define BUFFER_SIZE 2048
/*
 * Client-Side Functions
 * These are called by client.c
 */

/**
 * @brief Runs in the client's main thread, reading from the keyboard.
 * @param server_fd: The socket connected to the server.
 * @param user_name: The client's name to prepend to messages.
 */
void start_client_sender(int server_fd, const char* user_name);

/**
 * @brief Runs in a separate client thread to receive messages.
 * @param socket_fd_ptr: A pointer to the server's socket file descriptor.
 */
void start_client_receiver(void* socket_fd_ptr);

#endif // CHAT_H