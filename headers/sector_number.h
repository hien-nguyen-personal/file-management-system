#ifndef SECTORNUMBER_H
#define SECTORNUMBER_H


// Structure to represent sector number 
typedef struct SectorNumber {
    int number; 

    // Link to be used as a linked list node
    struct SectorNumber *link;
} SectorNumber;

#endif
