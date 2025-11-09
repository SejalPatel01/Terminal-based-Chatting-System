#ifndef JOIN_H
#define JOIN_H

/**
 * @brief Starts the entire process for joining an existing chat room.
 * This function will scan for rooms, handle connection, and
 * take over the main thread for the client's session.
 */
void join_room();

#endif // JOIN_H