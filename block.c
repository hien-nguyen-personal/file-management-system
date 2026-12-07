#include <stdio.h>
#include "headers/block.h"
union block create_directory(int back, int frwd) {
    union block b; 

    b.directory.back = back; 
    b.directory.frwd = frwd; 
    b.directory.free = 25;

    for (int i = 0; i < 25; i++) {
        b.directory.dir[i].type = 'F'; 
        b.directory.dir[i].name[0] = '\0'; 
        b.directory.dir[i].link = 0; 
        b.directory.dir[i].size = 0;
    }

    return b;
}

union block create_file(int backf, int frwdf) {
    union block d; 

    d.data.backf = backf; 
    d.data.frwdf = frwdf; 
    d.data.userdata[0] = '\0';

    return d;
}

void print_block(union block *block) {
    for (int i = 0; i < 25; i++) {
        if (block->directory.dir[i].type == 'U') {
            printf("File: %s - %hd bytes\n", 
            block->directory.dir[i].name, 
            block->directory.dir[i].size);
        } else if (block->directory.dir[i].type == 'D') { 
            printf("Subdirectory: %s\n", 
            block->directory.dir[i].name);
        }
    }
}

int validate_block_layout(void) {
    size_t directory_entry_size = sizeof(((union block *) 0)->directory.dir[0]);

    size_t block_size = sizeof(union block);

    if (directory_entry_size != 20) {
        printf("Directory entry size is not 20 bytes.\n");
        return 0;
    }

    if (block_size != 512) {
        printf("Block size is not 512 bytes.\n");
        return 0;
    }

    printf("Directory entry size is 20 bytes. Block size is 512 bytes.\n");
    return 1;
}
