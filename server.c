#include <stdio.h>
#include <stdlib.h>     // For exit()
#include <unistd.h>     // For fork(), close()
#include <sys/wait.h>   // For waitpid()
#include <string.h>     // For string functions
#include "networking.h" // Networking header
#include "chat.h"       // Chat handling functions

#define CHAT_PORT 8080

// --- Dummy Implementations (for testing) ---
int setup_tcp_server(int port) {
    printf("[dummy] setup_tcp_server called on port %d\n", port);
    return 1; // Simulated server socket
}

int accept_new_client(int server_fd) {
    static int count = 0;
    if (count++ == 0) {
        printf("[dummy] Simulating one client connection...\n");
        return 2; // Simulated client socket
    }
    sleep(3); // Simulate waiting
    return -1; // No new client
}

void handle_server_session(int client_fd) {
    printf("[dummy] Handling chat session for client_fd=%d\n", client_fd);
    sleep(2); // Simulate session delay
    printf("[dummy] Chat session ended for client_fd=%d\n", client_fd);
}

// --- Main Server Function ---
int main() {
    char host_name[100];

    printf("Enter a name for this chat host: ");
    fgets(host_name, sizeof(host_name), stdin);
    host_name[strcspn(host_name, "\n")] = '\0'; // Remove newline

    printf("\n%s's Chat Server Starting...\n", host_name);

    int server_fd = setup_tcp_server(CHAT_PORT);
    if (server_fd < 0) {
        fprintf(stderr, "Failed to start server.\n");
        return 1;
    }

    printf("Server is listening on port %d\n", CHAT_PORT);

    while (1) {
        printf("Waiting for a new client to connect...\n");

        int client_fd = accept_new_client(server_fd);
        if (client_fd < 0) {
            continue; // No client, loop again
        }

        pid_t pid = fork();

        if (pid < 0) {
            perror("fork failed");
            close(client_fd);
        } 
        else if (pid == 0) {  // Child process
            close(server_fd); // Child doesn't need listener
            printf("Client connected! (child process)\n");

            handle_server_session(client_fd);

            printf("Client disconnected. Child process exiting.\n");
            close(client_fd);
            exit(0);
        } 
        else { // Parent process
            close(client_fd); // Parent doesn't need this socket
            waitpid(-1, NULL, WNOHANG); // Clean up finished child
        }
    }

    close(server_fd);
    return 0;
}
