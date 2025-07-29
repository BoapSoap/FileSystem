/**************************************************************
* Class::  CSC-415-01 Summer 2025
* Name:: Anmol Tadikonda, Yuhang Wei, Bryan Escobar, Edgar Jaquez
* Student IDs:: 922643511, 923749629, 922876796, 923919292
* GitHub-Name:: csc415-filesystem-JustinWei110
* Group-Name:: Operating System 2
* Project:: Basic File System
*
* File:: b_io.c
*
* Description:: Basic File System - Key File I/O Operations
*
* 
*
**************************************************************/

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>			// for malloc
#include <string.h>			// for memcpy
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "b_io.h"
#include "fsInit.h"
#include "mfs.h"
#define MAXFCBS 20
#define B_CHUNK_SIZE 512

typedef struct fileInfo {
	char fileName[64];		//filename
	int fileSize;			//file size in bytes
	int location;			//starting lba (block number) for the file data
	int dirLocation;
} fileInfo;

typedef struct b_fcb
{
	/** TODO add all the information you need in the file control block **/
	fileInfo* fi;	//holds the low level systems file info

	// Add any other needed variables here to track the individual open file

	// We just need to keep track of current byte and store the buffer here.
	// The buffer is of type void because we are treating it as binary, so
	// no type needs to be associated with it.
	void* buf;		//holds the open file buffer
	int index;		//holds the current position in the FILE
	//int buflen;		//holds how many valid bytes are in the buffer
	int flags;
} b_fcb;

b_fcb fcbArray[MAXFCBS];

int startup = 0;	//Indicates that this has not been initialized

//Method to initialize our file system
void b_init()
{
	if (startup)
		return;			//already initialized

	//init fcbArray to all free
	for (int i = 0; i < MAXFCBS; i++)
	{
		fcbArray[i].fi = NULL; //indicates a free fcbArray
		fcbArray[i].buf = NULL;
		fcbArray[i].index = 0;
	}

	startup = 1;
}

//Method to get a free FCB element
b_io_fd b_getFCB()
{
	for (int i = 0; i < MAXFCBS; i++)
	{
		if (fcbArray[i].fi == NULL)
		{
			fcbArray[i].fi = (fileInfo*)-2;
			return i;		//Not thread safe (But do not worry about it for this assignment)
		}
	}
	return (-1);  //all in use
}

// Interface to open a buffered file
// Modification of interface for this assignment, flags match the Linux flags for open
// O_RDONLY, O_WRONLY, or O_RDWR

b_io_fd b_open(char* filename, int flags)
{

	char tempString[100];

	//check filename is NULL or empty
	if (filename == NULL || strlen(filename) == 0) {
		perror("No filename!");
		return 0;
	}

	strcpy(tempString, filename);

	int fileBlockNum = ParsePath(tempString);

	//printf("filename %s\n", filename);

	char* lastSlash = strrchr(tempString, '/');

	if (lastSlash == NULL) {
		printf("No forward slash in pathname\n");
		return -1;
	}

	//printf("lastSlash %s\n", lastSlash);

	char lastWord[32];

	if (strlen(lastSlash) >= 32) {
		printf("File name is too long\n");
		return -1;
	}

	strcpy(lastWord, lastSlash);

	//printf("lastWord %s\n", lastWord);

	if (lastSlash != NULL) {
		lastSlash[1] = '\0';
	}

	//printf("filename %s\n", filename);

	int dirBlock = ParsePath(tempString);

	if (dirBlock == (uint32_t)-1) {
		printf("Invalid directory\n");
		return -1;
	}

	struct DirectoryEntry* entries = malloc(512 * 6);

	if (fileBlockNum == (uint32_t) - 1) {
		if ((flags & O_CREAT) != 0) {

			LBAread(entries, 6, dirBlock);

			int foundEmptyEntry = 0;

			for (int i = 0; i < 50; i++) {

				if (!entries[i].name || entries[i].name[0] == 0) {
					uint32_t startBlock = allocate_blocks(50);
					if (startBlock == -1) {
						printf("Cannot allocate enough blocks for file\n");
						return -1;
					}
					memmove(lastWord, lastWord + 1, strlen(lastWord));
					strcpy(entries[i].name, lastWord);
					entries[i].inWhichBlock = startBlock;
					entries[i].createdTime = time(NULL);
					entries[i].fileSize = 0;
					entries[i].isDirectory = 0;
					foundEmptyEntry = 1;
					fileBlockNum = startBlock;
					break;
				}

			}

			if (foundEmptyEntry == 0) {
				printf("Directory is full\n");
				return -1;
			}

			LBAwrite(entries, 6, dirBlock);



			// create file here
		}
		else {
			printf("Could not find specified file\n");
			return -1;
		}
	}

	LBAread(entries, 6, dirBlock);

	int fileEntryIndex = -1;

	int found = 0;

	for (int i = 0; i < 50; i++) {
		if (entries[i].inWhichBlock == fileBlockNum) {
			fileEntryIndex = i;
			found = 1;
			break;
		}
	}

	if (!found) {
		printf("Could not find directory entry for file\n");
		return -1;
	}

	if (startup == 0) b_init();  //Initialize our system

	// We need to find the file info for the file that the user requests
	// If the file does not exist then we need to print that

	

	if ((flags & O_TRUNC) != 0) {
		entries[fileEntryIndex].fileSize = 0;
	}

	LBAwrite(entries, 6, dirBlock);

	// We need to use the provided function to see if there is an available
	// space in fcbArray for a new file descriptor. If there isn't then 
	// print that.

	b_io_fd fd = b_getFCB();

	fileInfo* info = malloc(sizeof(fileInfo)); // get file info here

	strcpy(info->fileName, entries[fileEntryIndex].name);
	info->fileSize = entries[fileEntryIndex].fileSize;
	info->location = entries[fileEntryIndex].inWhichBlock;
	info->dirLocation = dirBlock;
	

	if (fd == -1) {
		printf("All FCBs are in use");
	}
	else {



		// We need to initialize our fcb for this file. Set all variables
		// and allocate memory for our buffer that will contain data from
		// the most recent LBAread call. This buffer will also be used to
		// copy data to the user defined buffer.

		fcbArray[fd].flags = flags;
		fcbArray[fd].fi = info;
		if ((flags & O_APPEND) != 0) {
			fcbArray[fd].index = fcbArray[fd].fi->fileSize;
		}
		else {
			fcbArray[fd].index = 0;
		}
		
		fcbArray[fd].buf = malloc(B_CHUNK_SIZE);
		if (fcbArray[fd].buf == NULL) {
			printf("Malloc failed\n");
			fcbArray[fd].fi = NULL;
			return -1;
		}
	}
	//printBinary(fcbArray[fd].flags);
	return (fd);						// all set
}


// Interface to seek function	
int b_seek(b_io_fd fd, off_t offset, int whence)
{
    if (startup == 0) b_init();  //Initialize our system

    // check that fd is between 0 and (MAXFCBS-1)
    if ((fd < 0) || (fd >= MAXFCBS))
    {
        return (-1);                     //invalid file descriptor
    }

    //check the fi 
    if (fcbArray[fd].fi == NULL) {
        perror("Open failed!");
        return -1;
    }

    //keep tracking the position
    int newPosition = 0;

    //confirm the position
    if (whence == SEEK_SET) {
        newPosition = offset;
    } else if (whence == SEEK_CUR) {
        newPosition = fcbArray[fd].index + offset;
    } else if (whence == SEEK_END) {
        newPosition = fcbArray[fd].fi->fileSize + offset;
    } else {
        perror("Failed position!");
        return -1;
    }

    //update the position
    fcbArray[fd].index = newPosition;

    return newPosition;
}



// Interface to write function	
int b_write(b_io_fd fd, char* buffer, int count)
{
	//printBinary(fcbArray[fd].flags);
	if ((fcbArray[fd].flags & O_RDONLY) == 0) {

		if (startup == 0) b_init();  //Initialize our system

		// check that fd is between 0 and (MAXFCBS-1)
		if ((fd < 0) || (fd >= MAXFCBS))
		{
			return (-1);                     //invalid file descriptor
		}

		//check the fi 
		if (fcbArray[fd].fi == NULL) {
			perror("Open failed!");
			return -1;
		}

		//keep tracking the number we wrote
		int written = 0;

		while (written < count) {
			//calculate the index position
			int index = fcbArray[fd].index;

			//calculate the block
			int blockNumber = index / B_CHUNK_SIZE;
			int offset = index % B_CHUNK_SIZE;

			//calculate the remaining space we can write
			int remainingToWrite = B_CHUNK_SIZE - offset;
			int neededToWrite = count - written;
			int actualToWrite = remainingToWrite;
			if (remainingToWrite > neededToWrite) {
				actualToWrite = neededToWrite;
			}

			//read the content to buffer
			LBAread(fcbArray[fd].buf, 1, fcbArray[fd].fi->location + blockNumber);

			//copy the content to the buffer
			memcpy((char*)fcbArray[fd].buf + offset, buffer + written, actualToWrite);

			//write to the disk and check if write is succeed
			if (LBAwrite(fcbArray[fd].buf, 1, fcbArray[fd].fi->location + blockNumber) != 1) {
				perror("Failed to write!");
				return -1;
			}

			//track the number we write to calculate the position
			fcbArray[fd].index += actualToWrite;
			written += actualToWrite;
		}

		//keep tracking the size of file
		fcbArray[fd].fi->fileSize = fcbArray[fd].index;




		return written;
	}
	else {
		printf("This file is read only, cannot write\n");
		return -1;
	}
}



// Interface to read a buffer

int b_read(b_io_fd fd, char* buffer, int count)
{
	//printBinary(fcbArray[fd].flags);
	if ((fcbArray[fd].flags & O_WRONLY) == 0) {
		if (startup == 0) b_init();  //Initialize our system

		// check that fd is between 0 and (MAXFCBS-1)
		if ((fd < 0) || (fd >= MAXFCBS))
		{
			return (-1); 					//invalid file descriptor
		}

		// and check that the specified FCB is actually in use	
		if (fcbArray[fd].fi == NULL)		//File not open for this descriptor
		{
			return -1;
		}

		// This function uses a loop to go through each B_CHUNK_SIZE byte block 
		// in the range of bytes that the user requested. To find the starting
		// block, we have to divide the currentByte by the chunk size. To find the
		// ending block, we have to do the same operation but as if currentByte is now 
		// "count" bytes further. This does not check if ending block goes further than
		// the file size, but we check this in the loop.

		int currentBlock = fcbArray[fd].index / B_CHUNK_SIZE;
		int endBlock = (fcbArray[fd].index + count - 1) / B_CHUNK_SIZE;

		int bytesRead = 0;

		int bytesToCopy = 0;

		for (currentBlock; currentBlock <= endBlock; currentBlock++) {

			// For each block that we want to copy, we need to find the number of bytes to copy.
			// We start by assuming that it is equal to the remaining bytes in the buffer. Then
			// we check if the amount of bytes the user requested is actually less than that, in
			// which case we set the number of bytes to copy equal to that smaller amount. We also
			// check if we are going over the size of the file, in which case we set the bytes to 
			// copy appropriately.

			bytesToCopy = B_CHUNK_SIZE - (fcbArray[fd].index) % B_CHUNK_SIZE;

			if (count - bytesRead < bytesToCopy) {
				bytesToCopy = count - bytesRead;
			}

			// This makes sure we do not go over the file size.
			if (fcbArray[fd].fi->fileSize - (fcbArray[fd].index) < bytesToCopy) {
				bytesToCopy = fcbArray[fd].fi->fileSize - (fcbArray[fd].index);
			}

			// Now we call LBAread to get the bytes from the file. We give the function our buffer
			// to copy to and the block to read from. This is just our current block plus the location
			// of the file. The if statement here is to check if we this current chunk is already in 
			// our buffer. We check this by checking if currentByte is a multiple of B_CHUNK_SIZE. If
			// it is then that means we are on the very start of this block and we haven't read from
			// it. In any other case where currentByte is in between blocks, then we must have read from
			// this current block already and we do not need to read again.

			if (fcbArray[fd].index % B_CHUNK_SIZE == 0) {

				// Another check is required to see if we are reading an entire block at once. In this case
				// we do not need to use the buffer and we just tell LBAread to send the result straight to
				// the user defined buffer.
				int check;

				if (bytesToCopy == 512) {
					check = LBAread(buffer + bytesRead, 1, currentBlock + fcbArray[fd].fi->location);
				}
				else {
					check = LBAread(fcbArray[fd].buf, 1, currentBlock + fcbArray[fd].fi->location);
				}
				if (check == -1) {
					perror("Read Failed");
					return -1;
				}
				
			}

			// We now use memcpy to copy the number of bytes to copy at once and give it the user defined
			// buffer and our buffer. We also have an offset for the user defined buffer. This is so that
			// if we go to the next iteration of this loop, then we know to keep copying where we left off
			// and not at the start of the buffer each time.

			if (bytesToCopy != 512) {
				memcpy(buffer + bytesRead, fcbArray[fd].buf + (fcbArray[fd].index) % B_CHUNK_SIZE, bytesToCopy);
			}

			//printf("bytesRead : %d\n", bytesRead);
			//printf("offset : %d\n", (fcbArray[fd].index) % B_CHUNK_SIZE);
			//printf("bytesToCopy : %d\n", bytesToCopy);

			//printf("read function : %s\n", buffer);

			// Now we finally update currentByte in the corresponding fcb and update how many bytes we have read.

			bytesRead += bytesToCopy;
			fcbArray[fd].index += bytesToCopy;

		}

		return bytesRead;
	}
	else {
		printf("This file is in write only, cannot read\n");
		return -1;
	}
}

// Interface to Close the file	
int b_close(b_io_fd fd)
{
	// check that fd is between 0 and (MAXFCBS-1)
	if ((fd < 0) || (fd >= MAXFCBS))
	{
		return (-1); 					//invalid file descriptor
	}

	// and check that the specified FCB is actually in use	
	if (fcbArray[fd].fi == NULL)		//File not open for this descriptor
	{
		return -1;
	}

	struct DirectoryEntry* entries = malloc(512 * 6);

	LBAread(entries, 6, fcbArray[fd].fi->dirLocation);

	for (int i = 0; i < 50; i++) {
		if (entries[i].inWhichBlock == fcbArray[fd].fi->location) {
			entries[i].fileSize = fcbArray[fd].fi->fileSize;
			break;
		}
	}

	LBAwrite(entries, 6, fcbArray[fd].fi->dirLocation);




	if (fcbArray[fd].buf != NULL) {
		free(fcbArray[fd].buf);
		fcbArray[fd].buf = NULL;
	}
	fcbArray[fd].index = 0;
	if (fcbArray[fd].fi != NULL) {
		free(fcbArray[fd].fi);
		fcbArray[fd].fi = NULL;
	}

	return 0;

}