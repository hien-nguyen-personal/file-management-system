#include "headers/block.h"
#include "headers/sector_number.h"
#include "headers/disk.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>

static void initialize_root_directory(Disk *disk) {
    union block root = create_directory(-1, -1);
    
    disk->sectors[0] = root;

    disk->currentDirectory = &disk->sectors[0];
}

void build_free_list(Disk *disk) {
    for (int i = 0; i < 99; i++) {
        disk->freeSectors[i].number = i + 1; 
    }

    for (int i = 0; i < 98; i++) {
        disk->freeSectors[i].link = &disk->freeSectors[i + 1];
    }

    disk->freeSectors[98].link = NULL;

    disk->freeSector = &disk->freeSectors[0];
}

void set_open_file(Disk *disk, union block *file) {
    disk->openFile = file;
}

void set_current_directory(Disk *disk, union block *directory) {
    disk->currentDirectory = directory;
}

void set_root(Disk *disk) {
    disk->currentDirectory = &disk->sectors[0];
}

void print_directory(union block *directory) {
    print_block(directory);
}

void initialize_disk(Disk *disk) {
    initialize_root_directory(disk); 
    build_free_list(disk);

    disk->openFile = 0;
    disk->currentPosition = 0;
}

int find_free_entry(union block *block) {
    for (int i = 0; i < 25; i++) {
        if (block->directory.dir[i].type == 'F') {
            return i;
        }
    }
    return -1;
}

int allocate_sector(Disk *disk) {
    if (disk->freeSector == NULL) {
        return -1;
    }

    SectorNumber *current = disk->freeSector;

    int sector_number = current->number; 

    disk->freeSector = current->link; 
    current->link = NULL;

    return sector_number;
}

int insert_free_sector(Disk *disk, int sector_number) {

    if (sector_number < 1 || sector_number > 99) { 
        return -1;
    }

    if (disk->freeSector == NULL) { 
        disk->freeSector = &disk->freeSectors[sector_number - 1]; 
        disk->freeSector->link = NULL;
        return 1;
    }

    SectorNumber *current = disk->freeSector;
    while (current->link != NULL) {
        current = current->link;
    }

    current->link = &disk->freeSectors[sector_number - 1];
    current = current->link; 
    current->link = NULL;

    return 1;
}

void create_file_entry(Disk *disk, const char *name) {
    union block *directory = disk->currentDirectory;

    while (directory->directory.frwd > 0) { 
        directory = &disk->sectors[directory->directory.frwd];
    }

    if (directory->directory.free > 0) { 

        // Check for duplicate names
        int duplicates = 0;
        for (int i = 0; i < 25; i++) {
            if (strcmp(name, directory->directory.dir[i].name) == 0) {
                duplicates = 1;
                break;
            }
        }

        if (duplicates == 1) { 
            printf("Unable to create file, duplicate name exists.\n"); 
        } else { 
            int entry_number = find_free_entry(directory);

            if (entry_number == -1) { 
                printf("Unable to create subdirectory, no more directory entries.\n");
            } else { 
                directory->directory.dir[entry_number].type = 'U';
                strcpy(directory->directory.dir[entry_number].name, name);
                directory->directory.dir[entry_number].link = 0;
                directory->directory.dir[entry_number].size = 0;

                directory->directory.free = directory->directory.free - 1;
                printf("Successfully created file\n");
            }
        }
    } else { 
        int sector_number = allocate_sector(disk); 

        if (sector_number == -1) {
            printf("Unable to create subdirectory, no more free sectors.\n"); 
        } else { 
            // Extend sector to next available block and link accordingly 
            int last_sector = (int) (directory - disk->sectors);
            disk->sectors[sector_number] = create_directory(last_sector, 0); 
            directory->directory.frwd = sector_number;

            // Move current sector to the next block 
            directory = &disk->sectors[directory->directory.frwd];

            // Create empty entry
            directory->directory.dir[0].type = 'U';
            strcpy(directory->directory.dir[0].name, name);
            directory->directory.dir[0].link = 0; 
            directory->directory.dir[0].size = 0;

            directory->directory.free = directory->directory.free - 1;

            printf("Successfully created file\n");

        }
    }
}

void create_directory_entry(Disk *disk, const char *name) {
    union block *directory = disk->currentDirectory;

    while (directory->directory.frwd > 0) { 
        directory = &disk->sectors[directory->directory.frwd];
    }

    if (directory->directory.free > 0) {

        // Check for duplicate names
        int duplicates = 0;
        for (int i = 0; i < 25; i++) {
            if (strcmp(name, directory->directory.dir[i].name) == 0) {
                duplicates = 1;
                break;
            }
        }

        if (duplicates == 1) {
            printf("Unable to create subdirectory, duplicate name exists.\n");
        } else {
            int entry_number = find_free_entry(directory);
    
            if (entry_number == -1) {
                printf("Unable to create subdirectory, no more directory entries.\n");
            } else {
                int sector_number = allocate_sector(disk);

                if (sector_number != -1) {
                    directory->directory.dir[entry_number].type = 'D';
                    strcpy(directory->directory.dir[entry_number].name, name);
                    directory->directory.dir[entry_number].link = sector_number;
                    directory->directory.dir[entry_number].size = 0;

                    disk->sectors[sector_number] = create_directory(-1, 0);

                    directory->directory.free = directory->directory.free - 1;
                    printf("Successfully created subdirectory\n");
                } else { 
                    printf("Unable to create subdirectory, no more free sectors.\n");
                }
            }
            
        }
    } else {
        int sector_number = allocate_sector(disk); 

        if (sector_number == -1) {
            printf("Unable to create subdirectory, no more free sectors.\n"); 
        } else { 
            int last_sector = (int) (directory - disk->sectors);

            disk->sectors[sector_number] = create_directory(last_sector, 0); 
            directory->directory.frwd = sector_number;

            directory = &disk->sectors[directory->directory.frwd];

            int new_sector = allocate_sector(disk); 

            if (new_sector == -1) { 
                printf("Unable to create subdirectory, no more free sectors after extension.\n"); 
            } else { 
                directory->directory.dir[0].type = 'D';
                strcpy(directory->directory.dir[0].name, name);
                directory->directory.dir[0].link = new_sector; 
                directory->directory.dir[0].size = 0;

                disk->sectors[new_sector] = create_directory(-1, 0);

                directory->directory.free = directory->directory.free - 1;
                printf("Successfully created subdirectory\n");
            }
            
            
        }
    }
}





