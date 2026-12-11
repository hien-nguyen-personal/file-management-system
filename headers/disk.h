#ifndef DISK_H
#define DISK_H

#include "block.h"
#include "sector_number.h"

// Structure to hold open file state
typedef struct {
    int isOpen;
    union block *directorySector;
    int entryIndex;
    char mode;
    int position;
} OpenFileState;

// Structure to represent disk with 100 sectors and 99 free blocks (exclude root)
typedef struct { 
    union block sectors[100]; 
    SectorNumber freeSectors[99]; 
    SectorNumber *freeSector;
    union block *currentDirectory;
    OpenFileState openFile; 
} Disk;

// Functions for initializing disk  
void initialize_disk(Disk *disk);
void set_current_directory(Disk *disk, union block *directory);
void set_root(Disk *disk);
void build_free_list(Disk *disk);

// Functions for creating file/subdirectory
int allocate_sector(Disk *disk);
int insert_free_sector(Disk *disk, int sector_number);
void create_file_entry(Disk *disk, const char *name);
void create_directory_entry(Disk *disk, const char *name);

void print_directory(Disk *disk);

// Functions for open file information and opening a file
void initialize_open_file_state(Disk *disk); 
int file_is_open(Disk *disk); 
int file_allows_read(Disk *disk); 
int file_allows_write(Disk *disk); 
void set_open_file(Disk *disk, union block *directory_sector, int entry_index, char mode, int initial_position); 
void clear_open_file(Disk *disk); 
union block *get_open_file_directory(Disk *disk); 
int get_open_file_entry_index(Disk *disk);
short get_open_file_size(Disk *disk); 
int open_file_matches(Disk *disk, union block *directory_sector, int entry_index); 
int get_open_file_position(Disk *disk);
void set_open_file_position(Disk *disk, int position);
int move_open_file_position(Disk *disk, int amount);
int open_file(Disk *disk, const char *name, char mode);
int close_file(Disk *disk);

// Function for reading bytes from a file
int read_file(Disk *disk, int requested_bytes);

// Function for writing bytes to a file
int write_file(Disk *disk, const char *data, int requested_bytes);

// Function for changing position in open file via SEEK command
int seek_file(Disk *disk, int requested_position);

// Function for changing the current directory via CD command
int change_directory(Disk *disk, const char *name);

// Functions for deletion of a file/subdirectory 
int find_entry(Disk *disk, const char *name, union block **parent_sector, int *entry_index);
void release_file_data(Disk *disk, int first_sector);
int directory_is_empty(Disk *disk, int first_sector);
void release_directory_chain(Disk *disk, int first_sector);
void clear_directory_entry(union block *parent_sector, int entry_index);
void delete_entry(Disk *disk, const char *name);

#endif 
