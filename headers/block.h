#ifndef BLOCK_H
#define BLOCK_H

// Structure to represent block
union block {

    // Directory entry 
    struct { 
        int back; 
        int frwd; 
        int free; 

        struct { 
            char type; 
            char name[9]; 
            int link;
            short size; 
        } dir[25]; 
    } directory; 

    // File entry
    struct {
        int backf; 
        int frwdf; 
        char userdata[504]; 
    } data;
};


union block create_directory(int back, int frwd); 

union block create_file(int backf, int frwdf);

void print_block(union block *block);

int validate_block_layout(void);

#endif
