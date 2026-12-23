/* The two structs both the original code (through watcom.h) and dosfile.c use. */
#ifndef RC_DOSTYPES_H
#define RC_DOSTYPES_H

/* A FILE of our own, because the game copies FILEs and compares their _handle */
struct dos_file {
    int _handle;                /* -1: closed */
    int err;
    int writing;
    unsigned char *data;        /* the whole file */
    int size, room, pos;
    char path[1024];            /* where a written file goes at fclose */
};

struct find_t {
    int  next;
    char attrib;
    char name[13];
};

#endif
