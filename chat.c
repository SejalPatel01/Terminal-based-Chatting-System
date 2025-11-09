/*
 * chat.c
 * Role 4 (Member C) - The "Implementation"
 * Yahan chat.h mein define kiye gaye functions ka C code hai.
 *
 * --- ERROR FIX ---
 * Humne zaroori header files <sys/socket.h> aur <pthread.h>
 * ko add kiya hai taaki 'shutdown', 'SHUT_WR', aur 'pthread_mutex_t'
 * define ho sakein.
 */

#include "chat.h"       // Aapka contract
#include <stdio.h>      // printf, fgets, sprintf, perror
#include <string.h>     // strlen, strcpy
#include <unistd.h>     // read, write, close, shutdown
#include <stdlib.h>     // exit, free
#include <pthread.h>    // <-- YEH ZAROORI HAI: pthread_mutex_t ke liye

// --- YEH HAI ERROR KA FIX ---
#include <sys/socket.h> // <-- YEH ZAROORI HAI: shutdown() aur SHUT_WR ke liye
// ----------------------------

// Hum maan rahe hain ki BUFFER_SIZE 1024 hai.
// (Aap ise networking.h mein bhi define kar sakte hain)
#ifndef BUFFER_SIZE
#define BUFFER_SIZE 1024
#endif

// Mutex (taala) ko yahan define aur initialize karna
pthread_mutex_t printf_mutex = PTHREAD_MUTEX_INITIALIZER;


// ======================================================================
// === 1. SERVER-SIDE FUNCTION (Role 4) ===
// ======================================================================

void handle_server_session(int client_fd) {
    
    char buffer[BUFFER_SIZE];
    int read_size;

    // Jab tak client connected hai, tab tak loop
    while ((read_size = read(client_fd, buffer, BUFFER_SIZE - 1)) > 0) {
        
        // Message ko C-String banana
        buffer[read_size] = '\0';

        // Server ke console par log karna
        printf("[Server Log] Client %d sent: %s", client_fd, buffer);
        fflush(stdout);

        // Message ko "Echo" karna (wapas client ko bhejna)
        if (write(client_fd, buffer, strlen(buffer)) < 0) {
            perror("Server write failed");
            break;
        }
    }

    if (read_size == 0) {
        printf("[Server Log] Client %d disconnected gracefully.\n", client_fd);
    } else if (read_size < 0) {
        perror("[Server Log] Read failed");
    }

    // Is function ka kaam khatam. (server.c is socket ko close karega)
}


// ======================================================================
// === 2. CLIENT-SIDE SENDER FUNCTION (Role 4) ===
// ======================================================================

void start_client_sender(int server_fd, const char* user_name) {
    
    char line_buffer[BUFFER_SIZE];
    char message_buffer[BUFFER_SIZE + 120];

    // User ko instruction dena
    printf("Connected! Type your message and press Enter. (Ctrl+D to quit)\n");
    
    // Jab tak user keyboard se input de raha hai (fgets)
    while (fgets(line_buffer, BUFFER_SIZE, stdin) != NULL) {
        
        // Message ko format karna: "[Username]: Message"
        sprintf(message_buffer, "[%s]: %s", user_name, line_buffer);

        // Formatted message ko server par bhejna
        if (write(server_fd, message_buffer, strlen(message_buffer)) < 0) {
            perror("Client write failed");
            break; 
        }
    }

    // Loop tootne par (User ne Ctrl+D dabaya)
    printf("\nDisconnecting sender (you pressed Ctrl+D)...\n");
    
    // --- YAHAN THA ERROR ---
    // Ab 'shutdown' aur 'SHUT_WR' <sys/socket.h> se mil jayenge
    shutdown(server_fd, SHUT_WR); // Server ko batana ki hum aur data nahi bhejenge
}


// ======================================================================
// === 3. CLIENT-SIDE RECEIVER FUNCTION (Role 4) ===
// ======================================================================

/*
 * Iska return type 'void*' hai, jo 'chat.h' (contract) se match karta hai.
 */
void* start_client_receiver(void* socket_fd_ptr) {
    
    // Step 1: Socket number ko pointer se nikaalna
    int server_fd = *(int*)socket_fd_ptr;
    
    // Memory ko free karna (kyunki 'client.c' ne ise 'malloc' kiya tha)
    //free(socket_fd_ptr); 

    char buffer[BUFFER_SIZE];
    int read_size;

    // Jab tak server se data aa raha hai
    while ((read_size = read(server_fd, buffer, BUFFER_SIZE - 1)) > 0) {
        
        buffer[read_size] = '\0'; // Message ko string banana

        // --- CRITICAL SECTION: Printing ko protect karna ---
        
        pthread_mutex_lock(&printf_mutex); // Taala (Mutex) lock karna
        printf("\n%s", buffer);            // Screen par print karna
        fflush(stdout);                    // Turant display karna
        pthread_mutex_unlock(&printf_mutex); // Taala (Mutex) unlock karna
        
        // --- END OF CRITICAL SECTION ---
    }

    // Loop tootne ke baad (Server disconnect ho gaya)
    if (read_size == 0) {
        pthread_mutex_lock(&printf_mutex);
        printf("\n[System] Server disconnected. Press Enter to exit.\n");
        fflush(stdout);
        pthread_mutex_unlock(&printf_mutex);
        exit(0); // Poore program ko band kar do
    }

    if (read_size < 0) {
        perror("Client read failed");
    }

    return NULL; // Thread function ko hamesha NULL return karna chahiye
}