#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include "headers/disk.h"  
#include "headers/block.h"


void get_user_input(Disk *disk) {
    char input[100];

    while (1) {
        printf("> "); 

        fgets(input, sizeof(input), stdin); 

        if (strcmp(input, "EXIT\n") == 0) {
            break;
        } else if (strncmp (input, "CREATE ", 7) == 0) {
            char *type = strtok(input + 7, " \t\n");
            char *name = strtok(NULL, " \t\n"); 
            char *leftover = strtok(NULL, " \t\n");

            if (type == NULL || name == NULL || leftover != NULL || strlen(name) > 8) {
                printf("Invalid CREATE command or name.\n");
            } else if (strcmp(type, "U") == 0) {
                create_file_entry(disk, name);
            } else if (strcmp(type, "D") == 0) {    
                create_directory_entry(disk, name);
            } else {
                printf("Invalid entry type.");
            }
        } else if (strncmp(input, "OPEN ", 5) == 0) {
            char *mode = strtok(input + 5, " \t\n");
            char *name = strtok(NULL, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            if (mode == NULL || name == NULL || leftover != NULL || strlen(mode) != 1 || strlen(name) > 8) {
                printf("Invalid OPEN command.\n");
            } else if (strcmp(mode, "I") == 0 || strcmp(mode, "O") == 0 || strcmp(mode, "U") == 0) {
                open_file(disk, name, mode[0]);
            } else {
                printf("Invalid OPEN mode.\n");
            }
        } else if (strncmp(input, "DELETE ", 7) == 0) {
            char *name = strtok(input + 7, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            if (name == NULL || leftover != NULL || strlen(name) > 8) {
                printf("Invalid DELETE command or name.\n");
            } else {
                delete_entry(disk, name);
            }
        } else if (strncmp(input, "CLOSE", 5) == 0) { 
            char *command = strtok(input, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            if (command == NULL ||
                strcmp(command, "CLOSE") != 0 ||
                leftover != NULL) {
                printf("Invalid CLOSE command.\n");
            } else {
                close_file(disk);
            }
        } else if (strncmp(input, "READ ", 5) == 0) {
            char *number_token = strtok(input + 5, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            if (number_token == NULL || leftover != NULL) {
                printf("Invalid READ command.\n");
            } else {
                char *end_pointer = NULL;
                errno = 0;

                long requested_bytes =
                    strtol(number_token, &end_pointer, 10);

                if (errno == ERANGE || end_pointer == number_token || *end_pointer != '\0' || requested_bytes <= 0 ||  requested_bytes > INT_MAX) {
                    printf("READ amount must be greater than 0.\n");
                } else {
                    read_file(disk, (int)requested_bytes);
                }
            }
        } else if (strncmp(input, "WRITE ", 6) == 0) {
            char *number_start = input + 6;
            char *end_pointer = NULL;

            errno = 0;

            long requested_bytes =
                strtol(number_start, &end_pointer, 10);

            if (errno == ERANGE || end_pointer == number_start || requested_bytes <= 0 || requested_bytes > INT_MAX || *end_pointer != ' ') {
                printf("Invalid WRITE byte count.\n");
            } else {
                char *data = end_pointer + 1;
                size_t data_length = strlen(data);

                if (data_length > 0 &&
                    data[data_length - 1] == '\n') {
                    data[data_length - 1] = '\0';
                    data_length--;
                }

                if (data_length < (size_t)requested_bytes) {
                    printf(
                        "WRITE provided fewer data bytes than requested.\n"
                    );
                } else {
                    write_file(
                        disk,
                        data,
                        (int)requested_bytes
                    );
                }
            }
        } else if (strncmp(input, "SEEK ", 5) == 0) {
            char *number_token = strtok(input + 5, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            if (number_token == NULL || leftover != NULL) {
                printf("Invalid SEEK command.\n");
            } else {
                char *end_pointer = NULL;
                errno = 0;

                long requested_position =
                    strtol(number_token, &end_pointer, 10);

                if (errno == ERANGE || end_pointer == number_token || *end_pointer != '\0' || requested_position < 0 || requested_position > SHRT_MAX) {
                    printf("Invalid SEEK position.\n");
                } else {
                    seek_file(disk, (int) requested_position);
                }
            }
        } else if (strncmp(input, "DIR", 3) == 0) {
            char *command = strtok(input, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            if (command == NULL || strcmp(command, "DIR") != 0 || leftover != NULL) {
                printf("Invalid DIR command.\n");
            } else {
                print_directory(disk);
            }
        } else if (strncmp(input, "CD ", 3) == 0) {
            char *name = strtok(input + 3, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            if (name == NULL || leftover != NULL || strlen(name) > 8) {
                printf("Invalid CD command or directory name.\n");
            } else {
                change_directory(disk, name);
            }
        } else if (strncmp(input, "ROOT", 4) == 0) {
            char *command = strtok(input, " \t\n");
            char *leftover = strtok(NULL, " \t\n");

            if (command == NULL || strcmp(command, "ROOT") != 0 || leftover != NULL) {
                printf("Invalid ROOT command.\n");
            } else {
                set_root(disk);
            }
        } else { 
            printf("Invalid command. Please try again.\n");
        }
    }
}

int main(void) { 

    if (!validate_block_layout()) {
        return 1;
    }

    Disk disk; 

    initialize_disk(&disk);

    get_user_input(&disk);
}
