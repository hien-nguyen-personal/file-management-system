#ifndef DISK_H
#define DISK_H

#include "block.h"
#include "sector_number.h"

typedef struct {
    int isOpen;
    union block *directorySector;
    int entryIndex;
    char mode;
    int position;
} OpenFileState;

typedef struct { 
    union block sectors[100]; 
    SectorNumber freeSectors[99]; 
    SectorNumber *freeSector;
    union block *currentDirectory;
    OpenFileState openFile; 
} Disk;

void initialize_disk(Disk *disk);
void set_current_directory(Disk *disk, union block *directory);
void set_root(Disk *disk);
void build_free_list(Disk *disk);

int allocate_sector(Disk *disk);
int insert_free_sector(Disk *disk, int sector_number);
void create_file_entry(Disk *disk, const char *name);
void create_directory_entry(Disk *disk, const char *name);

void print_directory(Disk *disk);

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

#endif 
