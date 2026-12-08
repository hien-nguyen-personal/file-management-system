#ifndef DISK_H
#define DISK_H

#include "block.h"
#include "sector_number.h"

typedef struct { 
    union block sectors[100]; 
    SectorNumber freeSectors[99]; 
    SectorNumber *freeSector;
    union block *currentDirectory;
    union block *openFile; 
    int currentPosition;
} Disk;

void initialize_disk(Disk *disk);
void set_root(Disk *disk);
void print_directory(union block *directory);
void build_free_list(Disk *disk);
int allocate_sector(Disk *disk);
int insert_free_sector(Disk *disk, int sector_number);
void create_file_entry(Disk *disk, const char *name);
void create_directory_entry(Disk *disk, const char *name);
#endif 
