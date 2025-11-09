#include <stdio.h>
#include <pthread.h>    // For threads
#include "networking.h" // Your networking library
#include "chat.h"       // The chat logic library

#define SERVER_IP "127.0.0.1" // Placeholder IP, will get from discovery
#define SERVER_PORT 8080

int main() {
    char user_name[100];
    printf("Enter your name: ");
    fgets(user_name, sizeof(user_name), stdin);
    // remove newline character
    user_name[strcspn(user_name, "\n")] = '\0';
    // TODO: Use receive_broadcast() from networking.c to find servers
    // and let the user choose one. For now, we'll use a hardcoded IP.

    printf("Connecting to server at %s...\n", SERVER_IP);
    int server_fd = connect_to_server(SERVER_IP, SERVER_PORT);
    if (server_fd < 0) {
        fprintf(stderr, "Failed to connect to server.\n");
        return 1;
    }

    printf("Connected successfully!\n");

    // Start a thread to *receive* messages from the server
    pthread_t receiver_thread;
    
    // TODO: Pass the server_fd to the receiver function
    if (pthread_create(&receiver_thread, NULL, (void*)start_client_receiver, &server_fd) != 0) {
        perror("Failed to create receiver thread");
        return 1;
    }

    // Use the main thread to *send* messages to the server
    start_client_sender(server_fd, user_name);

    // Wait for the receiver thread to finish (it won't, until connection closes)
    pthread_join(receiver_thread, NULL);

    close(server_fd);
    return 0;
}