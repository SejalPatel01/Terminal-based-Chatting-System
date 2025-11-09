#ifndef NETWORKING_H
#define NETWORKING_H

// TCP Functions for the Chat
// ---------------------------

#include <netinet/in.h>

/**
 * @brief Sets up a TCP server socket for listening.
 * @param port The port number to listen on.
 * @return The file descriptor for the listening socket, or -1 on error.
 */
int setup_tcp_server(int port);

/**
 * @brief Accepts a new client connection.
 * @param server_socket_fd The listening socket.
 * @return The file descriptor for the connected client, or -1 on error.
 */
int accept_new_client(int server_socket_fd);

/**
 * @brief Connects a client to a TCP server.
 * @param ip_address The IP address of the server.
 * @param port The port number of the server.
 * @return The file descriptor for the server connection, or -1 on error.
 */
int connect_to_server(const char* ip_address, int port);


// UDP Functions for Discovery
// ---------------------------

/**
 * @brief Sends a UDP broadcast message.
 * @param message The message to broadcast (e.g., "HostName:192.168.1.5").
 */
void send_broadcast(const char* message);

/**
 * @brief Listens for a single UDP broadcast.
 * @param buffer A buffer to store the received message.
 * @param buffer_size The size of the buffer.
 * @return Number of bytes received, or -1 on error.
 */
int receive_broadcast(char* buffer, int buffer_size);

int receive_broadcast_discovery(char* buffer, int buffer_size, struct sockaddr_in* sender_addr); 

/**
 * @brief Reads a single line (up to '\n') from a socket.
 * @return Number of bytes read (excluding newline), 0 on disconnect, -1 on error.
 */
int read_line_from_socket(int fd, char* buffer, int max_len);

#endif