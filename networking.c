#include "networking.h"
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>

int setup_tcp_server(int port)
{
    // 1. Create a socket using socket().
    int server_fd;
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        return -1;
    }

    // 2. Define a sockaddr_in struct for the server address.
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    // 3. Bind the socket to the address using bind().
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("Bind failed. The OS is probably holding the port.");
        close(server_fd);
        return -1;
    }
    // 4. Start listening for connections using listen().
    if (listen(server_fd, 10) < 0)
    {
        perror("Listen failed");
        close(server_fd);
        return -1;
    }
    // 5. Return the socket file descriptor.
    return server_fd;
}

int accept_new_client(int server_socket_fd)
{
    // TODO:
    // 1. Call accept() on the server socket.
    int client_socket_fd = accept(server_socket_fd, NULL, NULL);
    // 2. This will block until a client connects.
    if (client_socket_fd < 0)
    {
        perror("Accept failed");
        return -1;
    }
    // 3. Return the new socket file descriptor for the client.
    return client_socket_fd;
}

int connect_to_server(const char *ip_address, int port)
{
    // TODO:
    // 1. Create a socket for the client.
    int client_socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket_fd < 0)
    {
        perror("Client socket creation failed");
        return -1;
    }
    // 2. Define a sockaddr_in struct for the server's address.
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip_address, &server_addr.sin_addr) <= 0)
    {
        perror("Invalid address/ Address not supported");
        close(client_socket_fd);
        return -1;
    }
    // 3. Call connect() to establish a connection.
    if (connect(client_socket_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("Connection to server failed");
        close(client_socket_fd);
        return -1;
    }
    // 4. Return the socket file descriptor.
    return client_socket_fd;
}

// Implement the UDP functions here as well...
void send_broadcast(const char *message)
{
    // 1. Create a UDP socket.
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        perror("UDP socket creation failed");
        return;
    }
    // 2. Set socket options to enable broadcast.
    int broadcastEnable = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, &broadcastEnable, sizeof(broadcastEnable));

    // 3. Define the broadcast address.
    struct sockaddr_in broadcast_addr;
    memset(&broadcast_addr, 0, sizeof(broadcast_addr));
    broadcast_addr.sin_family = AF_INET;
    broadcast_addr.sin_port = htons(8888);                         // Example port
    broadcast_addr.sin_addr.s_addr = inet_addr("255.255.255.255"); // Broadcast address

    // 4. Send the broadcast message.
    ssize_t sent_bytes = sendto(sockfd, message, strlen(message), 0,
                                (struct sockaddr *)&broadcast_addr, sizeof(broadcast_addr));
    if (sent_bytes < 0)
    {
        perror("Broadcast send failed");
    }
    // 5. Close the socket.
    close(sockfd);
}

int receive_broadcast(char *buffer, int buffer_size)
{
    // TODO:
    //  1. Create a UDP socket.
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        perror("UDP socket creation failed");
        return -1;
    }
    // 2. Bind it to the broadcast port.
    struct sockaddr_in recv_addr;
    memset(&recv_addr, 0, sizeof(recv_addr));
    recv_addr.sin_family = AF_INET;
    recv_addr.sin_port = htons(8888); // Example port
    recv_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr *)&recv_addr, sizeof(recv_addr)) < 0)
    {
        perror("Bind failed");
        close(sockfd);
        return -1;
    }
    // 3. Receive a message using recvfrom().
    ssize_t recv_bytes = recvfrom(sockfd, buffer, buffer_size - 1, 0, NULL, NULL);
    if (recv_bytes < 0)
    {
        perror("Broadcast receive failed");
        close(sockfd);
        return -1;
    }
    buffer[recv_bytes] = '\0'; // Null-terminate the received string
    close(sockfd);
    // 4. Return the number of bytes received.
    return recv_bytes;
}

// This is the new function that captures the sender's IP
int receive_broadcast_discovery(char *buffer, int buffer_size, struct sockaddr_in *sender_addr)
{
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        perror("UDP socket creation failed");
        return -1;
    }

    // Set socket options to allow address reuse (good practice)
    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in recv_addr;
    memset(&recv_addr, 0, sizeof(recv_addr));
    recv_addr.sin_family = AF_INET;
    recv_addr.sin_port = htons(8888); // Our discovery port
    recv_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr *)&recv_addr, sizeof(recv_addr)) < 0)
    {
        perror("Bind failed");
        close(sockfd);
        return -1;
    }

    // --- THIS IS THE IMPORTANT CHANGE ---
    struct sockaddr_in from_addr;
    socklen_t from_len = sizeof(from_addr);

    printf("Scanning for rooms...\n");
    ssize_t recv_bytes = recvfrom(sockfd, buffer, buffer_size - 1, 0,
                                  (struct sockaddr *)&from_addr, &from_len);

    if (recv_bytes < 0)
    {
        perror("Broadcast receive failed");
        close(sockfd);
        return -1;
    }

    buffer[recv_bytes] = '\0'; // Null-terminate the received string

    // Copy the sender's address info to the output parameter
    *sender_addr = from_addr;

    close(sockfd);
    return recv_bytes;
}

/**
 * @brief Reads a single line (up to '\n') from a socket.
 * @return Number of bytes read (excluding newline), 0 on disconnect, -1 on error.
 */
int read_line_from_socket(int fd, char *buffer, int max_len)
{
    int i = 0;
    char c = '\0';
    ssize_t n;

    while (i < max_len - 1)
    {
        // Read one byte at a time
        n = read(fd, &c, 1);

        if (n <= 0)
        {
            // Error or socket closed
            return n;
        }

        if (c == '\n')
        {
            // End of line
            break;
        }

        buffer[i] = c;
        i++;
    }

    buffer[i] = '\0'; // Null-terminate the string
    return i;         // Return number of bytes read
}