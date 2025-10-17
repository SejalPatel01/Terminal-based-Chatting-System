#include <stdio.h>
#include <unistd.h>     // For fork()
#include <sys/wait.h>   // For waitpid()
#include "networking.h" // Your networking library
#include "chat.h"       // The chat logic library

#define CHAT_PORT 8080

int main() {
    char host_name[100];
    printf("Enter a name for this chat host: ");
    fgets(host_name, sizeof(host_name), stdin);
    // remove newline character

    printf("Starting server...\n");
    int server_fd = setup_tcp_server(CHAT_PORT);
    if (server_fd < 0) {
        fprintf(stderr, "Failed to start server.\n");
        return 1;
    }
    
    // TODO: Start broadcasting the server's presence in a separate thread/process
    // (For now, we can skip this and focus on the main accept loop)

    printf("Server is listening on port %d\n", CHAT_PORT);

    while (1) {
        printf("Waiting for a new client to connect...\n");
        int client_fd = accept_new_client(server_fd);
        if (client_fd < 0) {
            fprintf(stderr, "Failed to accept client.\n");
            continue; // Go back to waiting
        }

        pid_t pid = fork();

        if (pid < 0) {
            perror("fork failed");
            close(client_fd);
        } else if (pid == 0) { // This is the Child Process
            close(server_fd); // Child doesn't need the listener
            printf("Client connected! Child process created.\n");
            
            // TODO: Call the chat handling function from chat.c
            handle_server_session(client_fd);

            printf("Client disconnected. Child process exiting.\n");
            close(client_fd);
            return 0; // Exit child process
        } else { // This is the Parent Process
            close(client_fd); // Parent doesn't need this connection
        }
    }

    close(server_fd);
    return 0;
}