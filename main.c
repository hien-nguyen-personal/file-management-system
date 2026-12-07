#include <stdio.h>
#include <string.h>
#include "headers/disk.h"  
#include "headers/block.h"


void print_dir() {
    printf("printing dir\n");
}

void get_user_input(Disk *disk) {

    char input[100];

    while (1) {
        printf("> "); 

        fgets(input, sizeof(input), stdin); 

        if (strcmp(input, "EXIT\n") == 0) {
            break;
        } else if (strncmp (input, "CREATE ", 7) == 0) {
            printf("Creating \n");
        } else if (strncmp(input, "OPEN ", 5) == 0) {

        } else if (strncmp(input, "DELETE ", 7) == 0) {

        } else if (strncmp(input, "CLOSE", 5) == 0) { 

        } else if (strncmp(input, "READ ", 5) == 0) {

        } else if (strncmp(input, "WRITE ", 6) == 0) {

        } else if (strncmp(input, "SEEK ", 5) == 0) {

        } else if (strncmp(input, "DIR", 3) == 0) {
            print_dir();
        } else if (strncmp(input, "CD ", 3) == 0) { 

        } else if (strncmp(input, "ROOT", 4) == 0) {

        } else { 
            printf("Invalid command. Please try again.\n");
        }
    }
}

int main() { 

    if (!validate_block_layout()) {
        return 1;
    }

    Disk disk; 

    initialize_disk(&disk);

    get_user_input(&disk);
}