#include "join.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "networking.h"
#include "chat.h"

// Struct just for this file
struct DiscoveredRoom
{
    char name[100];
    char ip[20];
    char password[10];
};

#define MAX_ROOMS 10
#define CHAT_PORT 8080

// Private helper to fix the "recursive main" bug
//static int show_main_menu();

void join_room()
{
    printf("\n--- Join a Room ---\n");
    printf("Scanning for available rooms on the network...\n\n");

    struct DiscoveredRoom rooms[MAX_ROOMS];
    int room_count = 0;
    char buffer[1024];

    // Scan 3 times
    for (int i = 0; i < 3 && room_count < MAX_ROOMS; i++)
    {
        struct sockaddr_in sender_addr;
        int bytes = receive_broadcast_discovery(buffer, 1024, &sender_addr);

        if (bytes > 0)
        {
            char *sender_ip = inet_ntoa(sender_addr.sin_addr);
            char *room_name = strtok(buffer, "|");
            char *password = strtok(NULL, "\n");

            if (room_name && password)
            {
                int found = 0;
                for (int j = 0; j < room_count; j++)
                {
                    if (strcmp(rooms[j].ip, sender_ip) == 0 && strcmp(rooms[j].name, room_name) == 0)
                    {
                        found = 1;
                        break;
                    }
                }
                if (!found)
                {
                    strncpy(rooms[room_count].name, room_name, 99);
                    strncpy(rooms[room_count].ip, sender_ip, 19);
                    strncpy(rooms[room_count].password, password, 9);
                    room_count++;
                }
            }
        }
    } // End scan

    if (room_count == 0)
    {
        printf("No rooms found. Returning to main menu.\n");
        sleep(2);
        return; // Return to main menu
    }

    printf("Available Rooms:\n");
    for (int i = 0; i < room_count; i++)
    {
        printf("%d. %s (%s)\n", i + 1, rooms[i].name, rooms[i].ip);
    }

    int choice = 0;
    while (choice < 1 || choice > room_count)
    {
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
    user_name[strcspn(user_name, "\n")] = '\0';

    printf("Enter the 6-digit password for '%s': ", chosen_room.name);
    fgets(pass_input, sizeof(pass_input), stdin);
    pass_input[strcspn(pass_input, "\n")] = '\0';

    if (strcmp(pass_input, chosen_room.password) != 0)
    {
        printf("Wrong password! Returning to main menu.\n");
        sleep(2);
        return; // Return to main menu
    }

    printf("Connecting to %s at %s...\n", chosen_room.name, chosen_room.ip);

    int server_fd = connect_to_server(chosen_room.ip, CHAT_PORT);
    if (server_fd < 0)
    {
        printf("Failed to connect. Returning to main menu.\n");
        sleep(2);
        return; // Return to main menu
    }

    // Auth Protocol
    char auth_buffer[200];
    snprintf(auth_buffer, sizeof(auth_buffer), "%s\n", pass_input);
    if (write(server_fd, auth_buffer, strlen(auth_buffer)) < 0)
    {
        perror("write password failed");
        close(server_fd);
        return;
    }
    snprintf(auth_buffer, sizeof(auth_buffer), "%s\n", user_name);
    if (write(server_fd, auth_buffer, strlen(auth_buffer)) < 0)
    {
        perror("write name failed");
        close(server_fd);
        return;
    }

    // Wait for server response
    memset(buffer, 0, sizeof(buffer));
    int bytes_read = read_line_from_socket(server_fd, buffer, sizeof(buffer));

    if (bytes_read <= 0 || strcmp(buffer, "ACCEPT") != 0)
    {
        if (strcmp(buffer, "REJECT_NAME") == 0)
        {
            printf("That name is already in use. Please try again.\n");
        }
        else
        {
            printf("Server rejected connection (unknown reason).\n");
        }
        close(server_fd);
        sleep(2);
        return; // Return to main menu
    }

    printf("Successfully joined '%s'!\n", chosen_room.name);

    // Start Chatting
    pthread_t receiver_thread;
    int *server_fd_ptr = malloc(sizeof(int));
    *server_fd_ptr = server_fd;

    if (pthread_create(&receiver_thread, NULL, (void *)start_client_receiver, (void *)server_fd_ptr) != 0)
    {
        perror("Failed to create receiver thread");
        close(server_fd);
        free(server_fd_ptr);
        return;
    }

    start_client_sender(server_fd, user_name);

    pthread_join(receiver_thread, NULL);
    close(server_fd);

    printf("Disconnected. Returning to main menu.\n");
    sleep(2);
    // Return to main menu
}
