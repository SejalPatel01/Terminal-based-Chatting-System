#ifndef HOST_H
#define HOST_H

/**
 * @brief Starts the entire process for hosting a new chat room.
 * This function will take over the main thread for the host's
 * client session (sending messages).
 */
void host_room();

#endif // HOST_H