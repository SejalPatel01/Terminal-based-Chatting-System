#include "host.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <time.h>
#include "networking.h"
#include "chat.h"

// --- Definitions ---
#define CHAT_PORT 8080
#define MAX_CLIENTS 30
#define MAX_NAME_LEN 100
#define BUFFER_SIZE 2048

// --- Host's Global State (Private to this file) ---
static struct ConnectedClient
{
    int socket_fd;
    char name[MAX_NAME_LEN];
} client_list[MAX_CLIENTS];

static int client_count = 0;
static pthread_mutex_t client_list_mutex = PTHREAD_MUTEX_INITIALIZER;
static char global_room_name[100];
static char global_password[10];
// --------------------------------------------------

// --- Private Function Prototypes ---
static void *server_listener_thread(void *arg);
static void *broadcast_room_thread(void *arg);
static void *handle_client_thread(void *client_socket_ptr);
static void broadcast_message_to_all(const char *message, int sender_fd);
static void add_client_to_list(int client_fd, const char *name);
static void remove_client_from_list(int client_fd);
static int is_name_duplicate(const char *name);
static void generate_password(char *pass_buffer);
// ------------------------------------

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
    pthread_detach(broadcast_tid);

    // 4. Start the Server Listener Thread
    pthread_t server_tid;
    if (pthread_create(&server_tid, NULL, server_listener_thread, NULL) != 0)
    {
        perror("Failed to create server thread");
        return;
    }
    pthread_detach(server_tid);

    // 5. Wait for server thread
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

    snprintf(auth_buffer, sizeof(auth_buffer), "%s\n", global_password);
    write(server_fd, auth_buffer, strlen(auth_buffer));
    snprintf(auth_buffer, sizeof(auth_buffer), "%s\n", host_name);
    write(server_fd, auth_buffer, strlen(auth_buffer));

    char buffer[100];
    read_line_from_socket(server_fd, buffer, sizeof(buffer) - 1);
    if (strcmp(buffer, "ACCEPT") != 0)
    {
        printf("Error: Host authentication failed. '%s'\n", buffer);
        close(server_fd);
        return;
    }

    printf("Successfully created and joined '%s'!\n", global_room_name);

    // 8. Start chat send/receive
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

    start_client_sender(server_fd, host_name);

    // 9. Clean up
    pthread_join(receiver_thread, NULL);
    close(server_fd);
    printf("Host has left the room. Server is shutting down.\n");
    exit(0); // Exit the whole app when the host leaves
}

// === All Host Helper Functions (now private to this file) ===

static void generate_password(char *pass_buffer)
{
    srand(time(NULL));
    for (int i = 0; i < 6; i++)
    {
        pass_buffer[i] = (rand() % 10) + '0';
    }
    pass_buffer[6] = '\0';
}

static void *broadcast_room_thread(void *arg)
{
    (void)arg;
    char broadcast_message[200];
    snprintf(broadcast_message, sizeof(broadcast_message), "%s|%s", global_room_name, global_password);
    while (1)
    {
        send_broadcast(broadcast_message);
        sleep(3);
    }
    return NULL;
}

static void *server_listener_thread(void *arg)
{
    (void)arg;
    int server_fd = setup_tcp_server(CHAT_PORT);
    if (server_fd < 0)
    {
        fprintf(stderr, "Host: Failed to setup server socket\n");
        return NULL;
    }
    while (1)
    {
        int client_fd = accept_new_client(server_fd);
        if (client_fd < 0)
        {
            fprintf(stderr, "Host: Failed to accept client\n");
            continue;
        }
        int *client_fd_ptr = malloc(sizeof(int));
        *client_fd_ptr = client_fd;
        pthread_t client_tid;
        if (pthread_create(&client_tid, NULL, handle_client_thread, (void *)client_fd_ptr) != 0)
        {
            fprintf(stderr, "Host: Failed to create client handler thread\n");
            free(client_fd_ptr);
            close(client_fd);
        }
        pthread_detach(client_tid);
    }
    close(server_fd);
    return NULL;
}

static void *handle_client_thread(void *client_socket_ptr)
{
    int client_fd = *(int *)client_socket_ptr;
    free(client_socket_ptr);

    char buffer[BUFFER_SIZE];
    char user_name[MAX_NAME_LEN];
    char message_with_newline[BUFFER_SIZE + 2];

    struct timeval tv;
    tv.tv_sec = 8;
    tv.tv_usec = 0;
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof tv);

    memset(buffer, 0, sizeof(buffer));
    if (read_line_from_socket(client_fd, buffer, sizeof(buffer)) <= 0)
    {
        fprintf(stderr, "Host: Client failed to send password in time.\n");
        close(client_fd);
        return NULL;
    }
    if (strcmp(buffer, global_password) != 0)
    {
        fprintf(stderr, "Host: Client %d sent wrong password.\n", client_fd);
        close(client_fd);
        return NULL;
    }

    memset(user_name, 0, sizeof(user_name));
    if (read_line_from_socket(client_fd, user_name, sizeof(user_name)) <= 0)
    {
        fprintf(stderr, "Host: Client %d failed to send name in time.\n", client_fd);
        close(client_fd);
        return NULL;
    }
    if (is_name_duplicate(user_name))
    {
        fprintf(stderr, "Host: Client %d tried duplicate name: %s\n", client_fd, user_name);
        write(client_fd, "REJECT_NAME\n", 12);
        close(client_fd);
        return NULL;
    }

    fprintf(stderr, "Host: Client %d accepted with name: %s\n", client_fd, user_name);
    write(client_fd, "ACCEPT\n", 7);
    add_client_to_list(client_fd, user_name);

    snprintf(buffer, sizeof(buffer), "[System] %s has joined the room.", user_name);
    snprintf(message_with_newline, sizeof(message_with_newline), "%s\n", buffer);
    broadcast_message_to_all(message_with_newline, -1);

    tv.tv_sec = 0;
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof tv);

    while (read_line_from_socket(client_fd, buffer, sizeof(buffer)) > 0)
    {
        snprintf(message_with_newline, sizeof(message_with_newline), "%s\n", buffer);
        broadcast_message_to_all(message_with_newline, client_fd);
    }

    fprintf(stderr, "Host: Client %s (fd %d) disconnected.\n", user_name, client_fd);
    close(client_fd);
    remove_client_from_list(client_fd);

    snprintf(buffer, sizeof(buffer), "[System] %s has left the room.", user_name);
    snprintf(message_with_newline, sizeof(message_with_newline), "%s\n", buffer);
    broadcast_message_to_all(message_with_newline, -1);

    return NULL;
}

static void add_client_to_list(int client_fd, const char *name)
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

static void remove_client_from_list(int client_fd)
{
    pthread_mutex_lock(&client_list_mutex);
    for (int i = 0; i < client_count; i++)
    {
        if (client_list[i].socket_fd == client_fd)
        {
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

static int is_name_duplicate(const char *name)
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

static void broadcast_message_to_all(const char *message, int sender_fd)
{
    pthread_mutex_lock(&client_list_mutex);
    for (int i = 0; i < client_count; i++)
    {
        if (client_list[i].socket_fd != sender_fd)
        {
            if (write(client_list[i].socket_fd, message, strlen(message)) < 0)
            {
                fprintf(stderr, "Host: write to client %d failed\n", client_list[i].socket_fd);
            }
        }
    }
    pthread_mutex_unlock(&client_list_mutex);
}