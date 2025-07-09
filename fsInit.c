/**************************************************************
* Class::  CSC-415-0# Spring 2024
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
#include <stdint.h>
#include <time.h>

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


struct DirectoryEntry
{
    char name[32];
    uint32_t fileSize;
    uint32_t inWhichBlock;
    uint32_t createdTime;
	uint8_t isDirectory;
	uint8_t padding[11];
};



int initFileSystem (uint64_t numberOfBlocks, uint64_t blockSize)
	{
	printf ("Initializing File System with %ld blocks with a block size of %ld\n", numberOfBlocks, blockSize);
	/* TODO: Add any code you need to initialize your file system. */

	struct VCBtype* VCB;

	VCB = malloc(blockSize);
	if (!VCB) 
	{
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

// memory for directory entries
void *rootEntries = malloc(blocksNeed* blockSize);
if(!rootEntries)
{
	perror("Failed to allocate entries");
	free(VCB);
	return 1;
}
//Initialize to 0
memset(rootEntries, 0, blocksNeed * blockSize);

//get blocks from free space
uint32_t StartBlock = allocate_blocks(blocksNeed);
if(StartBlock == (uint32_t)-1){
	perror("Failed to allocate");
	free(rootEntries);
	free(VCB);
	return 1;
}
// set "." beginning of rootEntries
struct DirectoryEntry *entry=(struct DirectoryEntry*)rootEntries;

strncpy(entry[0].name,".", 32);
entry[0].fileSize=(entries -2)*size;
entry[0].inWhichBlock = StartBlock;
entry[0].createdTime=time(NULL);
entry[0].isDirectory = 1;


//setting entry ".."
strncpy(entry[1].name, "..", 32);
entry[1].fileSize=entry[0].fileSize;
entry[1].inWhichBlock = StartBlock;
entry[1].createdTime = entry[0].createdTime;
entry[1].isDirectory =1; 

//root directory to disk
if(LBAwrite(rootEntries, blocksNeed, StartBlock)!= blocksNeed)
{
	perror("Failed to write root directory");
	free(rootEntries);
	free(VCB);
	return 1;
}
//VCB with root directory Location
VCB->rootDir = StartBlock;

		uint64_t write = LBAwrite(VCB, 1, 0);
		if (write != 1) 
		{
			perror("Can't write VCB to disk");
			free(rootEntries);
			free(VCB);
			return 1;
		}

	free(rootEntries);
	}

	free(VCB);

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

uint32_t allocate_blocks(uint32_t numBlocks){
	uint8_t *bitmap = NULL;
	uint32_t tolBlocks =0;
	
	//loading bitmap
	if(bitmap == NULL)
	{
		struct VCBtype vcb;
		LBAread(&vcb, 1, 0);//reading location

		bitmap = malloc(vcb.mapLength * vcb.blockSize);
		if(bitmap == NULL)
		{
			perror("Failed to load bitmap");
			return 1;
		}
		LBAread(bitmap, vcb.mapLength, vcb.mapStart);
		tolBlocks = vcb.numberOfBlocks;
		
	}
	// free blocks
	uint32_t startBlock = 0;
	uint32_t Freeblocks = 0;

	//find free blocks
	for(uint32_t i =0; i< tolBlocks; i++){
		int byte = i/8;
		int bit = i%8;
		
		//checking for free blocks
		if(!(bitmap[byte] & (1 << bit))){
			Freeblocks++;
			if(Freeblocks == numBlocks){
				startBlock = i - numBlocks +1;
				 break;
			}
		}else {
			Freeblocks =0;
		}
	}
	if(Freeblocks < numBlocks){
		return -1;
	}
	//used blocks
	for(uint32_t i = startBlock; i < startBlock + numBlocks;i++){
		int bytes = i/8;
		int bits = i %8;

		bitmap[bytes] |=( 1 << bits);
	}
	//updates bitmap
	struct VCBtype vcb;
	LBAread(&vcb, 1, 0);
	LBAwrite(bitmap, vcb.mapLength, vcb.mapStart);

	return startBlock;

}
	
void exitFileSystem ()
	{
	printf ("System exiting\n");
	}
