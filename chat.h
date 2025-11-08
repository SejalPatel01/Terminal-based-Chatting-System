#ifndef CHAT_H
#define CHAT_H

// Called by the server's child process to handle one client
void handle_server_session(int client_fd);

// Called by the client's main thread to send messages
void start_client_sender(int server_fd, const char* user_name);

// Called by the client's new thread to receive messages
void start_client_receiver(void* socket_fd_ptr);

#endif