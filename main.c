#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include "headers/disk.h"  
#include "headers/block.h"

/*
Function for processing user input for commands
*/
void get_user_input(Disk *disk) {
    char input[100];

    while (1) {
        printf("> "); 

        fgets(input, sizeof(input), stdin); 

        // EXIT command
        if (strcmp(input, "EXIT\n") == 0) {
            break;

            // CREATE command 
        } else if (strncmp (input, "CREATE ", 7) == 0) {
            char *type = strtok(input + 7, " \t\n");
            char *name = strtok(NULL, " \t\n"); 
            char *leftover = strtok(NULL, " \t\n");

            // Validate type, name, and no leftover characters
            if (type == NULL || name == NULL || leftover != NULL || strlen(name) > 8) {
                printf("Invalid CREATE command or name.\n");
            } else if (strcmp(type, "U") == 0) {
                // Create file entry
                create_file_entry(disk, name);
            } else if (strcmp(type, "D") == 0) {    
                // Create directory entry
                create_directory_entry(disk, name);
            } else {
                printf("Invalid entry type.");
            }

            // OPEN command
        } else if (strncmp(input, "OPEN ", 5) == 0) {
            char *mode = strtok(input + 5, " \t\n");
            char *name = strtok(NULL, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            // Validate type, name, and no leftover characters
            if (mode == NULL || name == NULL || leftover != NULL || strlen(mode) != 1 || strlen(name) > 8) {
                printf("Invalid OPEN command.\n");
            } else if (strcmp(mode, "I") == 0 || strcmp(mode, "O") == 0 || strcmp(mode, "U") == 0) {
                // Open file with validate open mode
                open_file(disk, name, mode[0]);
            } else {
                printf("Invalid OPEN mode.\n");
            }

            // DELETE command
        } else if (strncmp(input, "DELETE ", 7) == 0) {
            char *name = strtok(input + 7, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            // Validate name and no leftover characters
            if (name == NULL || leftover != NULL || strlen(name) > 8) {
                printf("Invalid DELETE command or name.\n");
            } else {
                // Delete named entry
                delete_entry(disk, name);
            }

            // CLOSE command
        } else if (strncmp(input, "CLOSE", 5) == 0) { 
            char *command = strtok(input, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            // Validate no leftover characters
            if (command == NULL || strcmp(command, "CLOSE") != 0 || leftover != NULL) {
                printf("Invalid CLOSE command.\n");
            } else {
                // Close currently open file
                close_file(disk);
            }

            // READ command
        } else if (strncmp(input, "READ ", 5) == 0) {
            char *number_token = strtok(input + 5, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            // Validate number reading and no leftover characterss
            if (number_token == NULL || leftover != NULL) {
                printf("Invalid READ command.\n");
            } else {
                char *end_pointer = NULL;
                errno = 0;

                long requested_bytes = strtol(number_token, &end_pointer, 10);
                
                // Read number token and validate that it is within range
                if (errno == ERANGE || end_pointer == number_token || *end_pointer != '\0' || requested_bytes <= 0 ||  requested_bytes > INT_MAX) {
                    printf("READ amount must be greater than 0.\n");
                } else {
                    // Read requested bytes from currently open file
                    read_file(disk, (int)requested_bytes);
                }
            }

            // WRITE command
        } else if (strncmp(input, "WRITE ", 6) == 0) {
            char *number_start = input + 6;
            char *end_pointer = NULL;

            errno = 0;

            long requested_bytes = strtol(number_start, &end_pointer, 10);

            // Read number token and validate that it is within range
            if (errno == ERANGE || end_pointer == number_start || requested_bytes <= 0 || requested_bytes > INT_MAX || *end_pointer != ' ') {
                printf("Invalid WRITE byte count.\n");
            } else {
                char *data = end_pointer + 1;
                size_t data_length = strlen(data);

                if (data_length > 0 && data[data_length - 1] == '\n') {
                    data[data_length - 1] = '\0';
                    data_length--;
                }

                if (data_length < (size_t)requested_bytes) {
                    printf("WRITE provided fewer data bytes than requested.\n");
                } else {
                    // Write given contents to currently open file
                    write_file(disk, data, (int)requested_bytes);
                }
            }

            // SEEK command
        } else if (strncmp(input, "SEEK ", 5) == 0) {
            char *number_token = strtok(input + 5, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            // Validate number reading and no leftover characters
            if (number_token == NULL || leftover != NULL) {
                printf("Invalid SEEK command.\n");
            } else {
                char *end_pointer = NULL;
                errno = 0;

                long requested_position = strtol(number_token, &end_pointer, 10);

                // Read number token and validate that it is within range
                if (errno == ERANGE || end_pointer == number_token || *end_pointer != '\0' || requested_position < 0 || requested_position > SHRT_MAX) {
                    printf("Invalid SEEK position.\n");
                } else {
                    // Change file position to requested position 
                    seek_file(disk, (int) requested_position);
                }
            }

            // DIR command
        } else if (strncmp(input, "DIR", 3) == 0) {
            char *command = strtok(input, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            // Validate no leftover characters
            if (command == NULL || strcmp(command, "DIR") != 0 || leftover != NULL) {
                printf("Invalid DIR command.\n");
            } else {
                // Print directory contents and size for file entries
                print_directory(disk);
            }

            // CD command
        } else if (strncmp(input, "CD ", 3) == 0) {
            char *name = strtok(input + 3, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            // Validate no leftover characters
            if (name == NULL || leftover != NULL || strlen(name) > 8) {
                printf("Invalid CD command or directory name.\n");
            } else {
                // Change current directory to named directory 
                change_directory(disk, name);
            }

            // ROOT command
        } else if (strncmp(input, "ROOT", 4) == 0) {
            char *command = strtok(input, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            // Validate no leftover characters
            if (command == NULL || strcmp(command, "ROOT") != 0 || leftover != NULL) {
                printf("Invalid ROOT command.\n");
            } else {
                // Change current directory to ROOT
                set_root(disk);
            }

            // Invalid commands that don't match any above
        } else { 
            printf("Invalid command. Please try again.\n");
        }
    }
}

/* 
Entry point for program to define disk instance and run interactive command prompt
*/
int main(void) { 

    if (!validate_block_layout()) {
        return 1;
    }

    Disk disk; 

    initialize_disk(&disk);

    get_user_input(&disk);
}
