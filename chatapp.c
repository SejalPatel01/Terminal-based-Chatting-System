#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host.h" // Include our new host functions
#include "join.h" // Include our new join functions

int main()
{
    // We need to clean up the user's terminal input
    setbuf(stdout, NULL);
    setbuf(stdin, NULL);

    // This loop fixes the bug where you called main() from other functions.
    // Now, when host_room() or join_room() finishes, it returns here
    // and the menu is shown again.
    while (1)
    {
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
                return 0; // Exit on Ctrl+D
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
    } // End of while(1)

    return 0;
}