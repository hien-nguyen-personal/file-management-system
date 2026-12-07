#ifndef SECTORNUMBER_H
#define SECTORNUMBER_H

typedef struct SectorNumber {
    int number; 
    struct SectorNumber *link;
} SectorNumber;

#endif