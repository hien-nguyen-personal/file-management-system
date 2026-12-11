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

void initialize_open_file_state(Disk *disk) {
    disk->openFile.isOpen = 0;
    disk->openFile.directorySector = NULL;
    disk->openFile.entryIndex = -1;
    disk->openFile.mode = '\0';
    disk->openFile.position = 0;
}

int file_is_open(Disk *disk) {
    return disk->openFile.isOpen;
}

int file_allows_read(Disk *disk) {
    return file_is_open(disk) && (disk->openFile.mode == 'I' || disk->openFile.mode == 'U');
}

int file_allows_write(Disk *disk) {
    return file_is_open(disk) && (disk->openFile.mode == 'O' || disk->openFile.mode == 'U');
}

void set_open_file(Disk *disk, union block *directory_sector, int entry_index, char mode, int initial_position) {
    disk->openFile.isOpen = 1;
    disk->openFile.directorySector = directory_sector;
    disk->openFile.entryIndex = entry_index;
    disk->openFile.mode = mode;
    disk->openFile.position = initial_position;
}

void clear_open_file(Disk *disk) {
    initialize_open_file_state(disk);
}

union block *get_open_file_directory(Disk *disk) {
    if (!file_is_open(disk)) {
        return NULL;
    }

    return disk->openFile.directorySector;
}

int get_open_file_entry_index(Disk *disk) {
    if (!file_is_open(disk)) {
        return -1;
    }

    return disk->openFile.entryIndex;
}

short get_open_file_size(Disk *disk) {
    union block *directory = get_open_file_directory(disk);
    int entry_index = get_open_file_entry_index(disk);

    if (directory == NULL || entry_index < 0 || entry_index >= 25) {
        return -1;
    }

    return directory->directory.dir[entry_index].size;
}

int open_file_matches(Disk *disk, union block *directory_sector, int entry_index) {
    return file_is_open(disk) && disk->openFile.directorySector == directory_sector &&
           disk->openFile.entryIndex == entry_index;
}

int get_open_file_position(Disk *disk) {
    return disk->openFile.position;
}

void set_open_file_position(Disk *disk, int position) {
    disk->openFile.position = position;
}

int move_open_file_position(Disk *disk, int amount) {
    if (!file_is_open(disk) || amount < 0) {
        return 0;
    }

    disk->openFile.position += amount;
    return 1;
}

void set_current_directory(Disk *disk, union block *directory) {
    disk->currentDirectory = directory;
}

void set_root(Disk *disk) {
    disk->currentDirectory = &disk->sectors[0];
}

void print_directory(Disk *disk) {
    union block *directory = disk->currentDirectory;

    while (directory != NULL) {
        print_block(directory);

        if (directory->directory.frwd <= 0) {
            break;
        }

        directory = &disk->sectors[directory->directory.frwd];
    }
}

void initialize_disk(Disk *disk) {
    initialize_root_directory(disk); 
    build_free_list(disk);

    initialize_open_file_state(disk);
}

int find_free_entry(union block *block) {
    for (int i = 0; i < 25; i++) {
        if (block->directory.dir[i].type == 'F') {
            return i;
        }
    }
    return -1;
}

static union block *find_last_directory_sector(Disk *disk) {
    union block *directory = disk->currentDirectory;

    while (directory->directory.frwd > 0) {
        directory = &disk->sectors[directory->directory.frwd];
    }

    return directory;
}

static int directory_name_exists(Disk *disk, const char *name) {
    union block *directory = disk->currentDirectory;

    while (directory != NULL) {
        for (int i = 0; i < 25; i++) {
            if (directory->directory.dir[i].type != 'F' &&
                strcmp(name, directory->directory.dir[i].name) == 0) {
                return 1;
            }
        }

        if (directory->directory.frwd <= 0) {
            break;
        }

        directory = &disk->sectors[directory->directory.frwd];
    }

    return 0;
}

static void set_directory_entry(union block *directory,
                                int entry_number,
                                char type,
                                const char *name,
                                int link) {
    directory->directory.dir[entry_number].type = type;
    strcpy(directory->directory.dir[entry_number].name, name);
    directory->directory.dir[entry_number].link = link;
    directory->directory.dir[entry_number].size = 0;
    directory->directory.free--;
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
    if (directory_name_exists(disk, name)) {
        printf("Unable to create file, duplicate name exists.\n");
        return;
    }

    union block *directory = find_last_directory_sector(disk);
    int entry_number = find_free_entry(directory);

    if (entry_number >= 0) {
        set_directory_entry(directory, entry_number, 'U', name, 0);
        printf("Successfully created file\n");
        return;
    }

    int extension_sector = allocate_sector(disk);
    if (extension_sector == -1) {
        printf("Unable to create file, no more free sectors.\n");
        return;
    }

    int last_sector = (int)(directory - disk->sectors);
    disk->sectors[extension_sector] = create_directory(last_sector, 0);
    directory->directory.frwd = extension_sector;

    directory = &disk->sectors[extension_sector];
    set_directory_entry(directory, 0, 'U', name, 0);
    printf("Successfully created file\n");
}

void create_directory_entry(Disk *disk, const char *name) {
    if (directory_name_exists(disk, name)) {
        printf("Unable to create subdirectory, duplicate name exists.\n");
        return;
    }

    union block *directory = find_last_directory_sector(disk);
    int entry_number = find_free_entry(directory);

    if (entry_number >= 0) {
        int child_sector = allocate_sector(disk);
        if (child_sector == -1) {
            printf("Unable to create subdirectory, no more free sectors.\n");
            return;
        }

        disk->sectors[child_sector] = create_directory(-1, 0);
        set_directory_entry(directory, entry_number, 'D', name, child_sector);
        printf("Successfully created subdirectory\n");
        return;
    }

    int extension_sector = allocate_sector(disk);
    if (extension_sector == -1) {
        printf("Unable to create subdirectory, no more free sectors.\n");
        return;
    }

    int child_sector = allocate_sector(disk);
    if (child_sector == -1) {
        insert_free_sector(disk, extension_sector);
        printf("Unable to create subdirectory, not enough free sectors.\n");
        return;
    }

    int last_sector = (int)(directory - disk->sectors);
    disk->sectors[extension_sector] = create_directory(last_sector, 0);
    directory->directory.frwd = extension_sector;

    disk->sectors[child_sector] = create_directory(-1, 0);
    directory = &disk->sectors[extension_sector];
    set_directory_entry(directory, 0, 'D', name, child_sector);
    printf("Successfully created subdirectory\n");
}





