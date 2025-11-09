#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <arpa/inet.h>  // For inet_ntoa()
#include <netinet/in.h> // For struct sockaddr_in
#include <sys/time.h>   // For struct timeval
#include <time.h>       // For time()
#include "networking.h"
#include "chat.h"

#define CHAT_PORT 8080
#define MAX_CLIENTS 30
#define MAX_NAME_LEN 100
#define BUFFER_SIZE 2048

// Prototypes for our two modes
void host_room();
void join_room();

// --- Host's Global State ---
struct ConnectedClient
{
    int socket_fd;
    char name[MAX_NAME_LEN];
};
struct ConnectedClient client_list[MAX_CLIENTS];
int client_count = 0;
pthread_mutex_t client_list_mutex = PTHREAD_MUTEX_INITIALIZER;
char global_room_name[100];
char global_password[10];
// ----------------------------

// --- Function Prototypes for Host Threads ---
void *server_listener_thread(void *arg);
void *broadcast_room_thread(void *arg);
void *handle_client_thread(void *client_socket_ptr);
void broadcast_message_to_all(const char *message, int sender_fd);
void add_client_to_list(int client_fd, const char *name);
void remove_client_from_list(int client_fd);
int is_name_duplicate(const char *name);
void generate_password(char *pass_buffer);

int main()
{
    // We need to clean up the user's terminal input
    setbuf(stdout, NULL);
    setbuf(stdin, NULL);

    int choice = 0;
    while (choice != 1 && choice != 2)
    {
        printf("=======================\n");
        printf("  Welcome to Chat App\n");
        printf("=======================\n");
        printf("1. Host a Room\n");
        printf("2. Join a Room\n");
        printf("Enter your choice (1 or 2): ");

        char buffer[10];
        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
        {
            return 1; // Exit on Ctrl+D
        }
        choice = atoi(buffer);

        if (choice != 1 && choice != 2)
        {
            printf("Invalid choice. Please enter 1 or 2.\n\n");
        }
    }

    if (choice == 1)
    {
        host_room();
    }
    else
    {
        join_room();
    }

    return 0;
}

// This is your correct host_room function
void host_room()
{
    printf("\n--- Host a Room ---\n");

    // 1. Get Room Name
    printf("Enter a name for your room: ");
    fgets(global_room_name, sizeof(global_room_name), stdin);
    global_room_name[strcspn(global_room_name, "\n")] = '\0';

    // 2. Generate Password
    generate_password(global_password);
    printf("Your 6-digit room password is: %s\n", global_password);
    printf("Broadcasting room on the network...\n");

    // 3. Start the Broadcast Thread
    pthread_t broadcast_tid;
    if (pthread_create(&broadcast_tid, NULL, broadcast_room_thread, NULL) != 0)
    {
        perror("Failed to create broadcast thread");
        return;
    }
    pthread_detach(broadcast_tid); // Run in background

    // 4. Start the Server Listener Thread
    pthread_t server_tid;
    if (pthread_create(&server_tid, NULL, server_listener_thread, NULL) != 0)
    {
        perror("Failed to create server thread");
        return;
    }
    pthread_detach(server_tid); // Run in background

    // 5. Wait a moment for the server thread to start
    sleep(1);

    // 6. Join our own server as a client
    printf("Connecting to your own room as 'Host'...\n");
    int server_fd = connect_to_server("127.0.0.1", CHAT_PORT);
    if (server_fd < 0)
    {
        printf("Error: Could not connect to own server. Aborting.\n");
        return;
    }

    // 7. Authenticate as the Host
    char host_name[] = "Host";
    char auth_buffer[200];

    // 7a. Send password with newline
    snprintf(auth_buffer, sizeof(auth_buffer), "%s\n", global_password);
    write(server_fd, auth_buffer, strlen(auth_buffer));

    // 7b. Send name with newline
    snprintf(auth_buffer, sizeof(auth_buffer), "%s\n", host_name);
    write(server_fd, auth_buffer, strlen(auth_buffer));

    // 7c. Wait for "ACCEPT" (using read_line_from_socket)
    char buffer[100];
    read_line_from_socket(server_fd, buffer, sizeof(buffer) - 1);
    if (strcmp(buffer, "ACCEPT") != 0)
    {
        printf("Error: Host authentication failed. '%s'\n", buffer);
        close(server_fd);
        return;
    }

    printf("Successfully created and joined '%s'!\n", global_room_name);

    // 8. Start the chat send/receive logic
    pthread_t receiver_thread;
    int *server_fd_ptr = malloc(sizeof(int));
    *server_fd_ptr = server_fd;

    if (pthread_create(&receiver_thread, NULL, (void *)start_client_receiver, (void *)server_fd_ptr) != 0)
    {
        perror("Failed to create client receiver thread");
        free(server_fd_ptr);
        close(server_fd);
        return;
    }

    // Use main thread for sending
    start_client_sender(server_fd, host_name);

    // 9. Clean up
    pthread_join(receiver_thread, NULL);
    close(server_fd);
    printf("Host has left the room. Server is shutting down.\n");
    exit(0);
}

// A struct to hold info about rooms we find
struct DiscoveredRoom
{
    char name[100];
    char ip[20];
    char password[10];
};

#define MAX_ROOMS 10

// This is the corrected join_room function
void join_room()
{
    printf("\n--- Join a Room ---\n");
    printf("Scanning for available rooms on the network...\n\n");

    struct DiscoveredRoom rooms[MAX_ROOMS];
    int room_count = 0;
    char buffer[1024];

    // Scan 5 times to find rooms.
    for (int i = 0; i < 3 && room_count < MAX_ROOMS; i++)
    {
        struct sockaddr_in sender_addr;

        // Use our new discovery function
        int bytes = receive_broadcast_discovery(buffer, 1024, &sender_addr);

        if (bytes > 0)
        {
            // Convert sender IP to string
            char *sender_ip = inet_ntoa(sender_addr.sin_addr);

            // Parse the message (Format: "RoomName|Password")
            char *room_name = strtok(buffer, "|");
            char *password = strtok(NULL, "\n");

            if (room_name && password)
            {
                // Check if we already found this room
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
    if (room_count == 0)
    {
        printf("No rooms found. Returning to main menu.\n");
        sleep(2);
        main(); // Go back to the start
        return;
    }

    printf("Available Rooms:\n");
    for (int i = 0; i < room_count; i++)
    {
        printf("%d. %s (%s)\n", i + 1, rooms[i].name, rooms[i].ip);
    }

    // --- Get User Choice ---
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
    user_name[strcspn(user_name, "\n")] = '\0'; // Strip newline

    printf("Enter the 6-digit password for '%s': ", chosen_room.name);
    fgets(pass_input, sizeof(pass_input), stdin);
    pass_input[strcspn(pass_input, "\n")] = '\0'; // Strip newline

    // --- Check Password and Connect ---
    if (strcmp(pass_input, chosen_room.password) != 0)
    {
        printf("Wrong password! Returning to main menu.\n");
        sleep(2);
        main(); // Go back to the start
        return;
    }

    printf("Connecting to %s at %s...\n", chosen_room.name, chosen_room.ip);

    // Use the default chat port 8080
    int server_fd = connect_to_server(chosen_room.ip, 8080);
    if (server_fd < 0)
    {
        printf("Failed to connect. Returning to main menu.\n");
        sleep(2);
        main(); // Go back to the start
        return;
    }

    // --- Authentication Protocol ---
    char auth_buffer[200];
    // 1. Send password with newline
    snprintf(auth_buffer, sizeof(auth_buffer), "%s\n", pass_input);
    if (write(server_fd, auth_buffer, strlen(auth_buffer)) < 0)
    {
        perror("write password failed");
        close(server_fd);
        return;
    }

    // 2. Send our desired name with newline
    snprintf(auth_buffer, sizeof(auth_buffer), "%s\n", user_name);
    if (write(server_fd, auth_buffer, strlen(auth_buffer)) < 0)
    {
        perror("write name failed");
        close(server_fd);
        return;
    }

    // 3. Wait for server's response (using read_line_from_socket)
    memset(buffer, 0, sizeof(buffer));
    int bytes_read = read_line_from_socket(server_fd, buffer, sizeof(buffer));

    // --- THIS IS THE FIX ---
    // Check the server's response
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
        main(); // Go back to the start
        return;
    }
    // --- END OF FIX ---

    // We are in!
    printf("Successfully joined '%s'!\n", chosen_room.name);

    // --- Start Chatting ---
    pthread_t receiver_thread;

    // We must pass the server_fd by *value* on the heap, not by address
    int *server_fd_ptr = malloc(sizeof(int));
    *server_fd_ptr = server_fd;

    if (pthread_create(&receiver_thread, NULL, (void *)start_client_receiver, (void *)server_fd_ptr) != 0)
    {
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

// =================================================================
// == HOST HELPER THREADS AND FUNCTIONS
// =================================================================

/**
 * @brief Generates a 6-digit numeric password.
 */
void generate_password(char *pass_buffer)
{
    srand(time(NULL)); // Seed the random number generator
    for (int i = 0; i < 6; i++)
    {
        pass_buffer[i] = (rand() % 10) + '0';
    }
    pass_buffer[6] = '\0';
}

/**
 * @brief (THREAD) Broadcasts the room info every 3 seconds.
 */
void *broadcast_room_thread(void *arg)
{
    char broadcast_message[200];
    snprintf(broadcast_message, sizeof(broadcast_message), "%s|%s", global_room_name, global_password);

    while (1)
    {
        send_broadcast(broadcast_message);
        sleep(3); // Broadcast every 3 seconds
    }
    return NULL;
}

/**
 * @brief (THREAD) Listens for new clients and spawns threads for them.
 */
void *server_listener_thread(void *arg)
{
    int server_fd = setup_tcp_server(CHAT_PORT);
    if (server_fd < 0)
    {
        fprintf(stderr, "Host: Failed to setup server socket\n"); // <-- FIXED (log to stderr)
        return NULL;
    }

    while (1)
    {
        int client_fd = accept_new_client(server_fd);
        if (client_fd < 0)
        {
            fprintf(stderr, "Host: Failed to accept client\n"); // <-- FIXED (log to stderr)
            continue;
        }

        // Pass the client_fd on the heap
        int *client_fd_ptr = malloc(sizeof(int));
        *client_fd_ptr = client_fd;

        pthread_t client_tid;
        if (pthread_create(&client_tid, NULL, handle_client_thread, (void *)client_fd_ptr) != 0)
        {
            fprintf(stderr, "Host: Failed to create client handler thread\n"); // <-- FIXED (log to stderr)
            free(client_fd_ptr);
            close(client_fd);
        }
        pthread_detach(client_tid);
    }
    close(server_fd);
    return NULL;
}

/**
 * @brief (THREAD) Handles a single client: auth, name check, and message relay.
 */
// This is your correct handle_client_thread function
void *handle_client_thread(void *client_socket_ptr)
{
    int client_fd = *(int *)client_socket_ptr;
    free(client_socket_ptr);

    char buffer[BUFFER_SIZE];
    char user_name[MAX_NAME_LEN];
    char message_with_newline[BUFFER_SIZE + 2]; // Buffer to add newlines

    // --- 1. AUTHENTICATION: Get Password ---
    struct timeval tv;
    tv.tv_sec = 8;
    tv.tv_usec = 0;
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof tv);

    memset(buffer, 0, sizeof(buffer));
    // Use read_line_from_socket
    if (read_line_from_socket(client_fd, buffer, sizeof(buffer)) <= 0)
    {
        fprintf(stderr, "Host: Client failed to send password in time.\n"); // <-- FIXED
        close(client_fd);
        return NULL;
    }

    if (strcmp(buffer, global_password) != 0)
    {
        fprintf(stderr, "Host: Client %d sent wrong password.\n", client_fd); // <-- FIXED
        close(client_fd);
        return NULL;
    }

    // --- 2. AUTHENTICATION: Get Name ---
    memset(user_name, 0, sizeof(user_name));
    // Use read_line_from_socket
    if (read_line_from_socket(client_fd, user_name, sizeof(user_name)) <= 0)
    {
        fprintf(stderr, "Host: Client %d failed to send name in time.\n", client_fd); // <-- FIXED
        close(client_fd);
        return NULL;
    }

    if (is_name_duplicate(user_name))
    {
        fprintf(stderr, "Host: Client %d tried duplicate name: %s\n", client_fd, user_name); // <-- FIXED
        write(client_fd, "REJECT_NAME\n", 12);                                               // Send newline
        close(client_fd);
        return NULL;
    }

    // --- 3. ACCEPT CLIENT ---
    fprintf(stderr, "Host: Client %d accepted with name: %s\n", client_fd, user_name); // <-- FIXED
    write(client_fd, "ACCEPT\n", 7);                                                   // Send newline
    add_client_to_list(client_fd, user_name);

    // Announce the new user to everyone
    snprintf(buffer, sizeof(buffer), "[System] %s has joined the room.", user_name);
    snprintf(message_with_newline, sizeof(message_with_newline), "%s\n", buffer); // Add newline
    broadcast_message_to_all(message_with_newline, -1);

    // Remove the read timeout
    tv.tv_sec = 0;
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof tv);

    // --- 4. MESSAGE RELAY LOOP ---
    while (read_line_from_socket(client_fd, buffer, sizeof(buffer)) > 0)
    {

        // Re-add the newline before broadcasting so receivers get a full line
        snprintf(message_with_newline, sizeof(message_with_newline), "%s\n", buffer);
        broadcast_message_to_all(message_with_newline, client_fd);
    }

    // --- 5. DISCONNECT ---
    fprintf(stderr, "Host: Client %s (fd %d) disconnected.\n", user_name, client_fd); // <-- FIXED
    close(client_fd);
    remove_client_from_list(client_fd);

    // Announce the user leaving
    snprintf(buffer, sizeof(buffer), "[System] %s has left the room.", user_name);
    snprintf(message_with_newline, sizeof(message_with_newline), "%s\n", buffer); // Add newline
    broadcast_message_to_all(message_with_newline, -1);

    return NULL;
}

// =================================================================
// == HOST HELPER (Utility) FUNCTIONS
// =================================================================

/**
 * @brief Adds a new client to the global list (Thread-safe).
 */
void add_client_to_list(int client_fd, const char *name)
{
    pthread_mutex_lock(&client_list_mutex);
    if (client_count < MAX_CLIENTS)
    {
        client_list[client_count].socket_fd = client_fd;
        strncpy(client_list[client_count].name, name, MAX_NAME_LEN - 1);
        client_count++;
    }
    pthread_mutex_unlock(&client_list_mutex);
}

/**
 * @brief Removes a client from the global list (Thread-safe).
 */
void remove_client_from_list(int client_fd)
{
    pthread_mutex_lock(&client_list_mutex);
    for (int i = 0; i < client_count; i++)
    {
        if (client_list[i].socket_fd == client_fd)
        {
            // Found, now shift the rest of the array left
            for (int j = i; j < client_count - 1; j++)
            {
                client_list[j] = client_list[j + 1];
            }
            client_count--;
            break;
        }
    }
    pthread_mutex_unlock(&client_list_mutex);
}

/**
 * @brief Checks if a name is already in use (Thread-safe).
 * @return 1 if duplicate, 0 otherwise.
 */
int is_name_duplicate(const char *name)
{
    int duplicate = 0;
    pthread_mutex_lock(&client_list_mutex);
    for (int i = 0; i < client_count; i++)
    {
        if (strcmp(client_list[i].name, name) == 0)
        {
            duplicate = 1;
            break;
        }
    }
    pthread_mutex_unlock(&client_list_mutex);
    return duplicate;
}

/**
 * @brief Sends a message to all clients except the sender (Thread-safe).
 */
void broadcast_message_to_all(const char *message, int sender_fd)
{
    pthread_mutex_lock(&client_list_mutex);
    for (int i = 0; i < client_count; i++)
    {
        if (client_list[i].socket_fd != sender_fd)
        {
            if (write(client_list[i].socket_fd, message, strlen(message)) < 0)
            {
                // Log to stderr
                fprintf(stderr, "Host: write to client %d failed\n", client_list[i].socket_fd); // <-- FIXED
            }
        }
    }
    pthread_mutex_unlock(&client_list_mutex);
}