/**************************************************************
* Class::  CSC-415-01 Summer 2025
* Name:: Anmol Tadikonda, Yuhang Wei, Bryan Escobar, Edgar Jaquez
* Student IDs:: 922643511, 923749629, 922876796, 923919292
* GitHub-Name:: csc415-filesystem-JustinWei110
* Group-Name:: Operating System 2
* Project:: Basic File System
*
* File:: b_io.h
*
* Description:: Interface of basic I/O Operations
*
* 
*
**************************************************************/
#ifndef _B_IO_H
#define _B_IO_H
#include <fcntl.h>

typedef int b_io_fd;



b_io_fd b_open (char * filename, int flags);
int b_read (b_io_fd fd, char * buffer, int count);
int b_write (b_io_fd fd, char * buffer, int count);
int b_seek (b_io_fd fd, off_t offset, int whence);
int b_close (b_io_fd fd);

#endif