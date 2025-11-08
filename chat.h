// #ifndef CHAT_H
// #define CHAT_H

// // Called by the server's child process to handle one client
// void handle_server_session(int client_fd);

// // Called by the client's main thread to send messages
// void start_client_sender(int server_fd, const char* user_name);

// // Called by the client's new thread to receive messages
// void start_client_receiver(void* socket_fd_ptr);

// #endif


/*
 * chat.h
 * Role 4 (Member C) - The "Contract"
 * Yeh file Server aur Client applications ko batati hai ki
 * connection banne ke BAAD kaunse functions call karne hain.
 */

#ifndef CHAT_H
#define CHAT_H

#include <pthread.h> // Mutex ke liye

// === Server-Side Function ===

/*
 * Server ke child process dwara call kiya jaata hai.
 * Ek single client ka poora session (baatcheet) handle karta hai.
 * @param client_fd: Woh socket jo client se connected hai.
 */
void handle_server_session(int client_fd);

// === Client-Side Functions ===

/*
 * Client ke main thread dwara call kiya jaata hai.
 * Keyboard se message padhta hai aur server ko bhejta hai.
 * @param server_fd: Woh socket jo server se connected hai.
 * @param user_name: Client ka naam, jo har message ke saath jayega.
 */
void start_client_sender(int server_fd, const char* user_name);

/*
 * Client ke naye (receiver) thread dwara call kiya jaata hai.
 * Server se messages receive karta hai aur screen par print karta hai.
 * @param socket_fd_ptr: Ek pointer jiske andar server_fd ka address hai.
 */
void* start_client_receiver(void* socket_fd_ptr); // <-- Yahan void* hona zaroori hai

/*
 * Mutex (taala) jo client-side par printing ko synchronize karega.
 * 'extern' ka matlab hai ki yeh variable kahin aur (chat.c mein) defined hai,
 */
extern pthread_mutex_t printf_mutex;

#endif // CHAT_H
