/**************************************************************
* Class::  CSC-415-01 Summer 2025
* Name::
* Student IDs::
* GitHub-Name::
* Group-Name::
* Project:: Basic File System
*
* File:: fsInit.c
*
* Description:: Main driver for file system assignment.
*
* This file is where you will start and initialize your system
*
**************************************************************/


#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdio.h>
#include <string.h>

#include "fsLow.h"
#include "mfs.h"

#define BLOCKSIZE 512
#define TOTALBLOCKS 19531
#define BITMAPBLOCK 5


int initFileSystem (uint64_t numberOfBlocks, uint64_t blockSize)
	{
	printf ("Initializing File System with %ld blocks with a block size of %ld\n", numberOfBlocks, blockSize);
	/* TODO: Add any code you need to initialize your file system. */

	void* VCB = malloc(blockSize);

	if (VCB != PART_SIGNATURE && VCB != PART_SIGNATURE2) {

	}

	return 0;
	}
	
	
void exitFileSystem ()
	{
	printf ("System exiting\n");
	}

uint8_t * initFreeSpace() {
	uint8_t * spaceBitMap = calloc(1, BLOCKSIZE * BITMAPBLOCK);
	if (!spaceBitMap) {
		perror("Can't allocate bitmap");
		return NULL;
	}

	for (int i = 0; i < 6; i++) {
		int index = i / 8;
		int offset = i % 8;
		spaceBitMap[index] |= (1 << offset);
	}

	uint64_t write = LBAwrite(spaceBitMap, BITMAPBLOCK, 1);
	if (write != BITMAPBLOCK) {
		perror("Can't write to disk");
		return 1;
	}

	return spaceBitMap;
}
