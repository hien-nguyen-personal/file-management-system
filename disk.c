#include "headers/block.h"
#include "headers/sector_number.h"
#include "headers/disk.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>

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

int open_file(Disk *disk, const char *name, char mode) {
    if (file_is_open(disk)) {
        printf("Unable to open file, another file is already open.\n");
        return 0;
    }

    union block *directory_sector = NULL;
    int entry_index = -1;

    if (!find_entry(disk, name, &directory_sector, &entry_index)) {
        printf("Unable to open file, entry does not exist.\n");
        return 0;
    }

    if (directory_sector->directory.dir[entry_index].type != 'U') {
        printf("Unable to open file, entry is a directory.\n");
        return 0;
    }

    short file_size =
        directory_sector->directory.dir[entry_index].size;

    int initial_position = 0;
    if (mode == 'O') {
        initial_position = file_size;
    }

    set_open_file(
        disk,
        directory_sector,
        entry_index,
        mode,
        initial_position
    );

    printf("Successfully opened file.\n");
    return 1;
}

int close_file(Disk *disk) {
    if (!file_is_open(disk)) {
        printf("Unable to close file, no file is open.\n");
        return 0;
    }

    clear_open_file(disk);
    printf("Successfully closed file.\n");
    return 1;
}

int read_file(Disk *disk, int requested_bytes) {
    if (!file_is_open(disk)) {
        printf("Unable to read, no file is open.\n");
        return 0;
    }

    if (!file_allows_read(disk)) {
        printf("Unable to read, file was not opened for reading.\n");
        return 0;
    }

    union block *directory_sector = get_open_file_directory(disk);
    int entry_index = get_open_file_entry_index(disk);

    if (directory_sector == NULL ||
        entry_index < 0 ||
        entry_index >= 25) {
        printf("Unable to read, open-file state is invalid.\n");
        return 0;
    }

    int file_size = directory_sector->directory.dir[entry_index].size;
    int position = get_open_file_position(disk);

    if (position >= file_size) {
        printf("End of file has already been reached.\n");
        return 0;
    }

    int remaining_bytes = file_size - position;
    int bytes_to_read = requested_bytes;

    if (bytes_to_read > remaining_bytes) {
        bytes_to_read = remaining_bytes;
    }

    int sector_number = directory_sector->directory.dir[entry_index].link;
    int sectors_to_skip = position / 504;
    int offset = position % 504;

    for (int i = 0; i < sectors_to_skip; i++) {
        if (sector_number <= 0 || sector_number >= 100) {
            printf("Unable to read, file data chain is invalid.\n");
            return 0;
        }

        sector_number =
            disk->sectors[sector_number].data.frwdf;
    }

    int bytes_read = 0;

    while (bytes_read < bytes_to_read) {
        if (sector_number <= 0 || sector_number >= 100) {
            printf("Unable to read, file data chain is invalid.\n");
            return bytes_read;
        }

        int available_in_sector = 504 - offset;
        int remaining_to_read = bytes_to_read - bytes_read;
        int chunk_size = available_in_sector;

        if (chunk_size > remaining_to_read) {
            chunk_size = remaining_to_read;
        }

        fwrite(&disk->sectors[sector_number].data.userdata[offset], 1, chunk_size, stdout);

        bytes_read += chunk_size;
        offset = 0;

        if (bytes_read < bytes_to_read) {
            sector_number = disk->sectors[sector_number].data.frwdf;
        }
    }

    move_open_file_position(disk, bytes_read);
    putchar('\n');

    if (bytes_read < requested_bytes) {
        printf("File ended before all requested bytes could be returned.\n");
    }

    return bytes_read;
}

int allocate_file_sector(Disk *disk) {
    int sector_number = allocate_sector(disk);

    if (sector_number == -1) {
        return -1;
    }

    disk->sectors[sector_number] = create_file(0, 0);
    return sector_number;
}

int append_file_sector(Disk *disk, int previous_sector) {
    if (previous_sector <= 0 || previous_sector >= 100) {
        return -1;
    }

    int new_sector = allocate_file_sector(disk);

    if (new_sector == -1) {
        return -1;
    }

    disk->sectors[previous_sector].data.frwdf = new_sector;
    disk->sectors[new_sector].data.backf = previous_sector;
    disk->sectors[new_sector].data.frwdf = 0;

    return new_sector;
}

int write_file(Disk *disk, const char *data, int requested_bytes) {
    if (!file_is_open(disk)) {
        printf("Unable to write, no file is open.\n");
        return 0;
    }

    if (!file_allows_write(disk)) {
        printf("Unable to write, file access is not permitted.\n");
        return 0;
    }

    union block *directory_sector = get_open_file_directory(disk);
    int entry_index = get_open_file_entry_index(disk);

    if (directory_sector == NULL ||
        entry_index < 0 ||
        entry_index >= 25) {
        printf("Unable to write, open-file state is invalid.\n");
        return 0;
    }

    int position = get_open_file_position(disk);
    int original_size = directory_sector->directory.dir[entry_index].size;

    if (position > SHRT_MAX ||
        requested_bytes > SHRT_MAX - position) {
        printf("Unable to write, maximum file size exceeded.\n");
        return 0;
    }

    int overwrites_existing_data = position < original_size;

    if (directory_sector->directory.dir[entry_index].link == 0) {
        int first_sector = allocate_file_sector(disk);

        if (first_sector == -1) {
            printf("Unable to write, no more free sectors.\n");
            return 0;
        }

        directory_sector->directory.dir[entry_index].link = first_sector;
    }

    int sector_number =directory_sector->directory.dir[entry_index].link;
    int sector_index = position / 504;
    int offset = position % 504;

    for (int i = 0; i < sector_index; i++) {
        if (sector_number <= 0 || sector_number >= 100) {
            printf("Unable to write, file data chain is invalid.\n");
            return 0;
        }

        int next_sector = disk->sectors[sector_number].data.frwdf;

        if (next_sector == 0) {
            next_sector = append_file_sector(disk, sector_number);

            if (next_sector == -1) {
                printf("Unable to write, no more free sectors.\n");
                return 0;
            }
        }

        sector_number = next_sector;
    }

    int bytes_written = 0;

    while (bytes_written < requested_bytes) {
        if (sector_number <= 0 || sector_number >= 100) {
            printf("Unable to write, file data chain is invalid.\n");
            break;
        }

        int available_in_sector = 504 - offset;
        int remaining_bytes = requested_bytes - bytes_written;
        int chunk_size = available_in_sector;

        if (chunk_size > remaining_bytes) {
            chunk_size = remaining_bytes;
        }

        memcpy(&disk->sectors[sector_number].data.userdata[offset], &data[bytes_written], chunk_size);

        bytes_written += chunk_size;
        offset = 0;

        if (bytes_written < requested_bytes) {
            int next_sector =
                disk->sectors[sector_number].data.frwdf;

            if (next_sector == 0) {
                next_sector = append_file_sector(disk, sector_number);

                if (next_sector == -1) {
                    break;
                }
            }

            sector_number = next_sector;
        }
    }

    move_open_file_position(disk, bytes_written);

    int final_position = position + bytes_written;

    if (final_position > directory_sector->directory.dir[entry_index].size) {
        directory_sector->directory.dir[entry_index].size =(short) final_position;
    }

    if (overwrites_existing_data && bytes_written > 0) {
        printf("Warning: existing bytes have been overwritten.\n");
    }

    if (bytes_written < requested_bytes) {
        printf(
            "Only %d of %d bytes were written.\n",
            bytes_written,
            requested_bytes
        );
        printf("No more free sectors are available.\n");
    } else {
        printf("Successfully wrote %d bytes.\n", bytes_written);
    }

    return bytes_written;
}

int seek_file(Disk *disk, int requested_position) {
    if (!file_is_open(disk)) {
        printf("Unable to seek, no file is open.\n");
        return 0;
    }

    short file_size = get_open_file_size(disk);

    if (file_size < 0) {
        printf("Unable to seek, open-file state is invalid.\n");
        return 0;
    }

    if (requested_position < 0 || requested_position > file_size) {
        printf(
            "Unable to seek, position must be between 0 and %d.\n",
            file_size
        );
        return 0;
    }

    set_open_file_position(disk, requested_position);
    printf("Current position changed to %d.\n", requested_position);
    return 1;
}

int find_entry(Disk *disk, const char *name, union block **parent_sector, int *entry_index) {
    union block *directory = disk->currentDirectory;

    while (directory != NULL) {
        for (int i = 0; i < 25; i++) {
            if (directory->directory.dir[i].type != 'F' &&
                strcmp(directory->directory.dir[i].name, name) == 0) {
                *parent_sector = directory;
                *entry_index = i;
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

void release_file_data(Disk *disk, int first_sector) {
    int sector_number = first_sector;

    while (sector_number > 0) {
        int next_sector =
            disk->sectors[sector_number].data.frwdf;

        insert_free_sector(disk, sector_number);
        sector_number = next_sector;
    }
}

int directory_is_empty(Disk *disk, int first_sector) {
    if (first_sector <= 0) {
        return 0;
    }

    int sector_number = first_sector;

    while (sector_number > 0) {
        union block *directory = &disk->sectors[sector_number];

        for (int i = 0; i < 25; i++) {
            if (directory->directory.dir[i].type != 'F') {
                return 0;
            }
        }

        sector_number = directory->directory.frwd;
    }

    return 1;
}

void release_directory_chain(Disk *disk, int first_sector) {
    int sector_number = first_sector;

    while (sector_number > 0) {
        int next_sector =
            disk->sectors[sector_number].directory.frwd;

        insert_free_sector(disk, sector_number);
        sector_number = next_sector;
    }
}

void clear_directory_entry(union block *parent_sector, int entry_index) {
    parent_sector->directory.dir[entry_index].type = 'F';
    parent_sector->directory.dir[entry_index].name[0] = '\0';
    parent_sector->directory.dir[entry_index].link = 0;
    parent_sector->directory.dir[entry_index].size = 0;
    parent_sector->directory.free++;
}

void delete_entry(Disk *disk, const char *name) {
    union block *parent_sector = NULL;
    int entry_index = -1;

    if (!find_entry(disk, name, &parent_sector, &entry_index)) {
        printf("Unable to delete, entry does not exist.\n");
        return;
    }

    if (open_file_matches(disk, parent_sector, entry_index)) {
        printf("Unable to delete, file is currently open.\n");
        return;
    }

    char type = parent_sector->directory.dir[entry_index].type;
    int first_sector = parent_sector->directory.dir[entry_index].link;

    if (type == 'U') {
        release_file_data(disk, first_sector);
    } else if (type == 'D') {
        if (!directory_is_empty(disk, first_sector)) {
            printf("Unable to delete, subdirectory is not empty.\n");
            return;
        }

        release_directory_chain(disk, first_sector);
    } else {
        printf("Unable to delete, invalid entry type.\n");
        return;
    }

    clear_directory_entry(parent_sector, entry_index);
    printf("Successfully deleted %s.\n", name);
}

void set_current_directory(Disk *disk, union block *directory) {
    disk->currentDirectory = directory;
}

int change_directory(Disk *disk, const char *name) {
    if (file_is_open(disk)) {
        printf("Unable to change directory, close the open file first.\n");
        return 0;
    }

    union block *directory_sector = NULL;
    int entry_index = -1;

    if (!find_entry(disk, name, &directory_sector, &entry_index)) {
        printf("Unable to change directory, directory does not exist.\n");
        return 0;
    }

    if (directory_sector->directory.dir[entry_index].type != 'D') {
        printf("Unable to change directory, entry is not a directory.\n");
        return 0;
    }

    int first_sector = directory_sector->directory.dir[entry_index].link;

    if (first_sector <= 0 || first_sector >= 100) {
        printf("Unable to change directory, directory link is invalid.\n");
        return 0;
    }

    set_current_directory(disk, &disk->sectors[first_sector]);
    printf("Successfully changed directory to %s.\n", name);
    return 1;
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
