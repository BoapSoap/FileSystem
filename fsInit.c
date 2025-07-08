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
#include <math.h>

struct VCBtype
	{
	uint32_t numberOfBlocks;
	uint32_t blockSize;
	uint32_t mapStart;
	uint32_t mapLength;
	uint32_t rootDir;
	long long signature;
	char name[64];
	};


typedef struct {
    uint8_t name;
    uint32_t fileSize;
    uint32_t inWhichBlock;
    uint32_t createdTime;
};


#define BLOCKSIZE 512
#define TOTALBLOCKS 19531
#define BITMAPBLOCK 5


int initFileSystem (uint64_t numberOfBlocks, uint64_t blockSize)
	{
	printf ("Initializing File System with %ld blocks with a block size of %ld\n", numberOfBlocks, blockSize);
	/* TODO: Add any code you need to initialize your file system. */

	struct VCBtype* VCB;

	VCB = malloc(blockSize);
	if (!VCB) {
		perror("Can't allocate VCB");
		return 1;
	}

	// Check if first block actually contains a valid VCB
	LBAread(VCB, 1, 0);

	if (VCB->signature != PART_SIGNATURE && VCB->signature != PART_SIGNATURE2) {

		// If it doesn't then initialize it
		VCB->numberOfBlocks = numberOfBlocks;
		VCB->blockSize = blockSize;
		VCB->signature = PART_SIGNATURE;


		// Initialize free space
		uint64_t bitMapNumBlocks = initFreeSpace(numberOfBlocks, blockSize);

		VCB->mapStart = 1;
		VCB->mapLength = bitMapNumBlocks;

		// Initialize root directory
		// *TO DO*

                uint32_t entries = 50;
       	        uint32_t size = 60;  
       	        uint32_t bytes = entries * size;
       	        uint32_t blocksNeed = ceil((double)bytes / blockSize);

		uint64_t write = LBAwrite(VCB, 1, 0);
		if (write != 1) {
			perror("Can't write VCB to disk");
			free(VCB);
			return 1;
		}

	}

<<<<<<< HEAD
=======
	free(VCB);

>>>>>>> origin/AnmolBranch
	return 0;
	}
	
uint64_t initFreeSpace(uint64_t numberOfBlocks, uint64_t blockSize) {

	uint64_t bitMapNumBlocks = ceil(ceil((float)numberOfBlocks / 4.0f) / (float)blockSize);


	u_int8_t* spaceBitMap = calloc(1, blockSize * bitMapNumBlocks);
	if (!spaceBitMap) {
		perror("Can't allocate bitmap");
		return 1;
	}

	for (int i = 0; i < 6; i++) {
		int index = i / 8;
		int offset = i % 8;
		spaceBitMap[index] |= (1 << offset);
	}

	uint64_t write = LBAwrite(spaceBitMap, bitMapNumBlocks, 1);
	if (write != bitMapNumBlocks) {
		perror("Can't write bit map to disk");
		free(spaceBitMap);
		return 1;
	}

	free(spaceBitMap);

	return bitMapNumBlocks;
}

	
void exitFileSystem ()
	{
	printf ("System exiting\n");
	}
<<<<<<< HEAD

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
=======
>>>>>>> origin/AnmolBranch
