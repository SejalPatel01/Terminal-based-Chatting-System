#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <arpa/inet.h>  // For inet_ntoa()
#include <netinet/in.h> // For struct sockaddr_in
#include "networking.h"
#include "chat.h"

// Prototypes for our two modes
void host_room();
void join_room();

int main() {
    // We need to clean up the user's terminal input
    setbuf(stdout, NULL); 
    setbuf(stdin, NULL);

    int choice = 0;
    while (choice != 1 && choice != 2) {
        printf("=======================\n");
        printf("  Welcome to Chat App\n");
        printf("=======================\n");
        printf("1. Host a Room\n");
        printf("2. Join a Room\n");
        printf("Enter your choice (1 or 2): ");

        char buffer[10];
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            return 1; // Exit on Ctrl+D
        }
        choice = atoi(buffer);

        if (choice != 1 && choice != 2) {
            printf("Invalid choice. Please enter 1 or 2.\n\n");
        }
    }

    if (choice == 1) {
        host_room();
    } else {
        join_room();
    }

    return 0;
}

// TODO: Implement host_room()
void host_room() {
    printf("Starting Host Mode...\n");
    // (We will write this function later)
}

// A struct to hold info about rooms we find
struct DiscoveredRoom {
    char name[100];
    char ip[20];
    char password[10];
};

#define MAX_ROOMS 10

// This replaces the empty join_room function
void join_room() {
    printf("\n--- Join a Room ---\n");
    printf("Scanning for available rooms on the network...\n\n");

    struct DiscoveredRoom rooms[MAX_ROOMS];
    int room_count = 0;
    char buffer[1024];

    // Scan 5 times to find rooms.
    for (int i = 0; i < 5 && room_count < MAX_ROOMS; i++) {
        struct sockaddr_in sender_addr;
        
        // Use our new discovery function
        int bytes = receive_broadcast_discovery(buffer, 1024, &sender_addr);

        if (bytes > 0) {
            // Convert sender IP to string
            char* sender_ip = inet_ntoa(sender_addr.sin_addr);

            // Parse the message (Format: "RoomName|Password")
            char* room_name = strtok(buffer, "|");
            char* password = strtok(NULL, "\n");

            if (room_name && password) {
                // Check if we already found this room
                int found = 0;
                for (int j = 0; j < room_count; j++) {
                    if (strcmp(rooms[j].ip, sender_ip) == 0 && strcmp(rooms[j].name, room_name) == 0) {
                        found = 1;
                        break;
                    }
                }

                if (!found) {
                    // Add to our list
                    strncpy(rooms[room_count].name, room_name, 99);
                    strncpy(rooms[room_count].ip, sender_ip, 19);
                    strncpy(rooms[room_count].password, password, 9);
                    room_count++;
                }
            }
        }
    } // End of scan loop

    // --- Display Menu ---
    if (room_count == 0) {
        printf("No rooms found. Returning to main menu.\n");
        sleep(2);
        main(); // Go back to the start
        return;
    }

    printf("Available Rooms:\n");
    for (int i = 0; i < room_count; i++) {
        printf("%d. %s (%s)\n", i + 1, rooms[i].name, rooms[i].ip);
    }

    // --- Get User Choice ---
    int choice = 0;
    while (choice < 1 || choice > room_count) {
        printf("Enter room number (1-%d): ", room_count);
        char input[10];
        fgets(input, sizeof(input), stdin);
        choice = atoi(input);
    }
    
    struct DiscoveredRoom chosen_room = rooms[choice - 1];

    char user_name[100];
    char pass_input[10];

    printf("Enter your name: ");
    fgets(user_name, sizeof(user_name), stdin);
    user_name[strcspn(user_name, "\n")] = '\0'; // Strip newline

    printf("Enter the 6-digit password for '%s': ", chosen_room.name);
    fgets(pass_input, sizeof(pass_input), stdin);
    pass_input[strcspn(pass_input, "\n")] = '\0'; // Strip newline

    // --- Check Password and Connect ---
    if (strcmp(pass_input, chosen_room.password) != 0) {
        printf("Wrong password! Returning to main menu.\n");
        sleep(2);
        main(); // Go back to the start
        return;
    }

    printf("Connecting to %s at %s...\n", chosen_room.name, chosen_room.ip);
    
    // Use the default chat port 8080
    int server_fd = connect_to_server(chosen_room.ip, 8080);
    if (server_fd < 0) {
        printf("Failed to connect. Returning to main menu.\n");
        sleep(2);
        main(); // Go back to the start
        return;
    }

    // --- Authentication Protocol ---
    // 1. Send our desired name
    write(server_fd, user_name, strlen(user_name));

    // 2. Wait for server's response ("ACCEPT" or "REJECT_NAME")
    memset(buffer, 0, sizeof(buffer));
    int bytes_read = read(server_fd, buffer, sizeof(buffer) - 1);

    if (bytes_read <= 0 || strcmp(buffer, "ACCEPT") != 0) {
        if (strcmp(buffer, "REJECT_NAME") == 0) {
            printf("That name is already in use. Please try again.\n");
        } else {
            printf("Server rejected connection (unknown reason).\n");
        }
        close(server_fd);
        sleep(2);
        main(); // Go back to the start
        return;
    }
    
    // We are in!
    printf("Successfully joined '%s'!\n", chosen_room.name);

    // --- Start Chatting ---
    pthread_t receiver_thread;
    
    // We must pass the server_fd by *value* on the heap, not by address
    int* server_fd_ptr = malloc(sizeof(int));
    *server_fd_ptr = server_fd;

    if (pthread_create(&receiver_thread, NULL, (void*)start_client_receiver, (void*)server_fd_ptr) != 0) {
        perror("Failed to create receiver thread");
        close(server_fd);
        free(server_fd_ptr);
        return;
    }

    // Use the main thread to send messages
    start_client_sender(server_fd, user_name);

    // Wait for the receiver thread to finish
    pthread_join(receiver_thread, NULL);

    close(server_fd);
    printf("Disconnected. Returning to main menu.\n");
    sleep(2);
    main(); // Go back to the start
}