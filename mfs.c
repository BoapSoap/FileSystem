/**************************************************************
* Class::  CSC-415-01 Summer 2025
* Name:: Anmol Tadikonda, Yuhang Wei, Bryan Escobar, Edgar Jaquez
* Student IDs:: 922643511, 923749629, 922876796, 923919292
* GitHub-Name:: csc415-filesystem-JustinWei110
* Group-Name:: Operating System 2
* Project:: Basic File System
*
* File:: mfs.c
*
* Description:: This file includes all the fs functions to assist with shell functionality and implementation.
*
* 
*
**************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "mfs.h"
#include "fsInit.h"
#include <errno.h>

#define INVALIDBLOCK ((uint32_t) - 1)
#define MAXLENGTH 100

//define a struct to get block and path
typedef struct {
    char currentPath[MAXLENGTH];
    uint32_t currentBlock;
} currentDir;
currentDir cwd = { "/", 6 };

//compare with the name
uint32_t ParsePath(char* pathname) {

    if (pathname[0] != '/') {
        printf("Invalid pathname, needs a forward slash at beginning\n");
        return -1;
    }

    char tempString[MAXLENGTH];
    strncpy(tempString, pathname, MAXLENGTH);

    //check the name is empty
    if (tempString == NULL || strlen(tempString) == 0) {
        perror("Failed path!");
        return -1;
    }

    uint32_t block = 6;

    if (strcmp(tempString, "/") == 0) {
        return block;
    }

    struct VCBtype* vcb = malloc(512);
    //check VCB can allocate block
    if (!vcb) {
        perror("VCB allocated failed!");
        return INVALIDBLOCK;
    }

    LBAread(vcb, 1, 0);

    //allocate directory block to read
    uint32_t blockSize = vcb->blockSize;

    //get from fsInit.c
    uint32_t entriesCount = 50;
    uint32_t size = 60;

    //calculate the total bytes
    uint32_t totalBytes = entriesCount * size;

    //calculate the blocks what we needed
    uint32_t neededBlocks = (totalBytes + blockSize - 1) / blockSize;

    struct DirectoryEntry* entriesBuffer = malloc(blockSize * neededBlocks);
    //check entries is succeed
    if (!entriesBuffer) {
        perror("Directory allocated failed!");
        return INVALIDBLOCK;
    }

    char* token = strtok(tempString, "/");
    while (token != NULL) {

        //printf("%s\n", token);

        int found = 0;

        LBAread(entriesBuffer, neededBlocks, block);

        //find the block
        for (int i = 2; i < entriesCount; i++) {
            if (strcmp(entriesBuffer[i].name, token) == 0) {
                block = entriesBuffer[i].inWhichBlock;
                found = 1;
            }
        }
        if (found == 0) {
          //  printf("Could not find %s\n", token);
            return INVALIDBLOCK;
        }
        token = strtok(NULL, "/");
        
    }
    free(vcb);
    free(entriesBuffer);
    return block;

}


int fs_setcwd(char* pathname) {
    //check the name is empty
    if (pathname == NULL || strlen(pathname) == 0) {
        perror("Failed path!");
        return -1;
    }
    char tempString[MAXLENGTH];
    strcpy(tempString, pathname);
    //check the block is valid
    uint32_t block = ParsePath(pathname);
    if (block == INVALIDBLOCK) {
        perror("Invalid block!");
        return -1;
    }

    struct VCBtype* vcb = malloc(512);
    //check VCB can allocate block
    if (!vcb) {
        perror("VCB allocated failed!");
        return -1;
    }
    //printf("test\n");
    LBAread(vcb, 1, 0);

    //allocate directory block to read
    uint32_t blockSize = vcb->blockSize;

    //get from fsInit.c
    uint32_t entriesCount = 50;
    uint32_t size = 60;

    //calculate the total bytes
    uint32_t totalBytes = entriesCount * size;

    //calculate the blocks what we needed
    uint32_t neededBlocks = (totalBytes + blockSize - 1) / blockSize;

    struct DirectoryEntry* entries = malloc(blockSize * neededBlocks);
    //check entries is succeed
    if (!entries) {
        perror("Directory allocated failed!");
        return -1;
    }
    
    //read the content
    LBAread(entries, neededBlocks, block);


    //printf("Setting %s to %s\n", cwd.currentPath, tempString);
    //printf("Setting %d to %d\n", cwd.currentBlock, block);

    //set the path and blocks
    strncpy(cwd.currentPath, tempString, MAXLENGTH);
    cwd.currentBlock = block;

    //printf("New currentPath %s\n", cwd.currentPath);
    

    //free memory to avoid leak
    free(vcb);
    free(entries);

    return 0;
}


char* fs_getcwd(char* buffer, size_t size) {
    //check pathbuffer is valid
    if (buffer == NULL || size == 0) {
        perror("No pathbuffer");
        return NULL;
    }

    //printf("Returning %s\n", cwd.currentPath);

    strncpy(buffer, cwd.currentPath, size);

    return buffer;
}


int fs_isFile(char* filename) {

    char tempString[MAXLENGTH];

    //check filename is NULL or empty
    if (filename == NULL || strlen(filename) == 0) {
        perror("No filename!");
        return 0;
    }

    strcpy(tempString, filename);

    int fileBlockNum = ParsePath(tempString);

    char* lastSlash = strrchr(tempString, '/');

    if (lastSlash == NULL) {
        printf("No forward slash in pathname\n");
        return -1;
    }
    else {
        lastSlash[1] = '\0';
    }

    //printf("tempString : %s\n", tempString);

    int dirBlock = ParsePath(tempString);

    //printf("dirBlock : %d\n", dirBlock);

    //check if block is valid
    if (dirBlock == INVALIDBLOCK) {
        perror("Invalid block!");
        return 0;
    }

    struct VCBtype* vcb = malloc(512);
    //check VCB can allocate block
    if (!vcb) {
        perror("VCB allocated failed!");
        return 0;
    }

    LBAread(vcb, 1, 0);

    //allocate directory block to read
    uint32_t blockSize = vcb->blockSize;

    //get from fsInit.c
    uint32_t entriesCount = 50;
    uint32_t size = 60;

    //calculate the total bytes
    uint32_t totalBytes = entriesCount * size;

    //calculate the blocks what we needed
    uint32_t neededBlocks = (totalBytes + blockSize - 1) / blockSize;

    struct DirectoryEntry* parentEntries = malloc(blockSize * neededBlocks);
    //check entries is succeed
    if (!parentEntries) {
        perror("Directory allocated failed!");
        free(vcb);
        return -1;
    }

    LBAread(parentEntries, neededBlocks, dirBlock);

    //search and compare with the filename in directory
    for (int i = 0; i < entriesCount; i++) {
        if ((parentEntries[i].inWhichBlock == fileBlockNum) && (parentEntries[i].isDirectory == 0)) {
            return 1;
        }
    }

    free(parentEntries);
    free(vcb);
    return 0;

}


int fs_isDir(char* pathname) {
    char tempString[MAXLENGTH];

    //check filename is NULL or empty
    if (pathname == NULL || strlen(pathname) == 0) {
        perror("No filename!");
        return 0;
    }

    strcpy(tempString, pathname);

    int fileBlockNum = ParsePath(tempString);

    char* lastSlash = strrchr(tempString, '/');

    if (lastSlash == NULL) {
        printf("No forward slash in pathname\n");
        return -1;
    }
    else {
        lastSlash[1] = '\0';
    }

    //printf("tempString : %s\n", tempString);

    int dirBlock = ParsePath(tempString);

    //printf("dirBlock : %d\n", dirBlock);

    //check if block is valid
    if (dirBlock == INVALIDBLOCK) {
        perror("Invalid block!");
        return 0;
    }

    struct VCBtype* vcb = malloc(512);
    //check VCB can allocate block
    if (!vcb) {
        perror("VCB allocated failed!");
        return 0;
    }

    LBAread(vcb, 1, 0);

    //allocate directory block to read
    uint32_t blockSize = vcb->blockSize;

    //get from fsInit.c
    uint32_t entriesCount = 50;
    uint32_t size = 60;

    //calculate the total bytes
    uint32_t totalBytes = entriesCount * size;

    //calculate the blocks what we needed
    uint32_t neededBlocks = (totalBytes + blockSize - 1) / blockSize;

    struct DirectoryEntry* parentEntries = malloc(blockSize * neededBlocks);
    //check entries is succeed
    if (!parentEntries) {
        perror("Directory allocated failed!");
        free(vcb);
        return -1;
    }

    LBAread(parentEntries, neededBlocks, dirBlock);

    //search and compare with the filename in directory
    for (int i = 0; i < entriesCount; i++) {
        if ((parentEntries[i].inWhichBlock == fileBlockNum) && (parentEntries[i].isDirectory == 1)) {
            return 1;
        }
    }

    free(parentEntries);
    free(vcb);
    return 0;
}


int fs_mkdir(const char* pathname, mode_t mode) {
    // Check if path is NULL or too long

    char tempName[MAXLENGTH];

    strcpy(tempName, pathname);
    if (ParsePath(tempName) != INVALIDBLOCK) {
        printf("Directory already exists\n");
        return -1;
    }

    char* modPathname = tempName;
    //printf("modPathname\n");

    size_t length = strlen(modPathname);
    //printf("length\n");

    if (modPathname == NULL || length >= MAXLENGTH) {
        errno = ENAMETOOLONG;
        return -1;
    }
    //printf("errorcheck\n");

    char dirName[32];

    int count = 0;

    // Iterate backward to find length of last word in pathname
    for (int i = length - 1; i > -1; i--) {
        if (modPathname[i] != '/') {
            count++;
        }
        else {
            break;
        }
    }
    //printf("backwardforloop\n");


    // Write last word to a separate variable
    int j = 0;

    for (int i = length - count; i < length; i++) {
        if (j >= 32) {
            printf("Directory name is too large");
            return -1;
        }
        dirName[j] = modPathname[i];
        j++;
    }

    dirName[j] = '\0';
    //printf("forwardforloop\n");

    modPathname[length - count] = '\0'; // Cut off the last word so we can use this for ParsePath
    //printf("modPathname : %s\n", modPathname);
    //printf("dirName : %s\n", dirName);
    if (strcmp(modPathname, "/") != 0) {
        modPathname[strlen(modPathname) - 1] = '\0';
    }
    int parentBlock = ParsePath(modPathname);
    struct DirectoryEntry* parentEntries = malloc(512 * 6); // Allocates memory for parent directory entries
    if (!parentEntries) return -1;
    LBAread(parentEntries, 6, parentBlock); // Reads the directory

    uint32_t newDirStartBlock = allocate_blocks(6);
    if (newDirStartBlock == -1) {
        printf("Cannot allocate enough blocks for directory\n");
        return -1;
    }

    struct DirectoryEntry parentInfo = parentEntries[0];
    strcpy(parentInfo.name, "..");
    struct DirectoryEntry newDirInfo;

    for (int i = 2; i < 50; i++) { // Goes through entries
        if (!parentEntries[i].name[0]) {   // Stops if empty
            strcpy(newDirInfo.name, ".");
            newDirInfo.inWhichBlock = newDirStartBlock;
            newDirInfo.createdTime = time(NULL);
            newDirInfo.isDirectory = 1;
            newDirInfo.fileSize = 50 * 60;
            parentEntries[i] = newDirInfo;
            strcpy(parentEntries[i].name, dirName);
            break;
        }
    }

    struct DirectoryEntry* newDirEntries = malloc(512 * 6); // Allocates memory for directory entries
    if (!newDirEntries) return -1;
    LBAread(newDirEntries, 6, newDirStartBlock); // Reads the directory

    // Set first two entries of our new directory
    memset(newDirEntries, 0, 512 * 6);
    newDirEntries[0] = newDirInfo;
    newDirEntries[1] = parentInfo;

    LBAwrite(parentEntries, 6, parentBlock);
    LBAwrite(newDirEntries, 6, newDirStartBlock);

    free(parentEntries);
    free(newDirEntries);

    // Success
    return 0;
}


fdDir* fs_opendir(const char* pathname) {

    //printf("pathname : %s\n", pathname);

    uint32_t block = ParsePath(pathname);
    //printf("ParsePath completed\n");

    //printf("block : %d\n", block);

    struct DirectoryEntry* dir = malloc(512 * 6);
    if (!dir) {
        perror("dir malloc failed in fs_opendir\n");
        return -1;
    }

    LBAread(dir, 6, block);  // Loads the directory
    fdDir* fddir = malloc(sizeof(fdDir));
    if (!fddir) {
        perror("fddir malloc failed in fs_opendir\n");
        return -1;
    }

    fddir->d_reclen = dir[0].fileSize;
    //printf("reclen\n");
    fddir->dirBlock = block;
    //printf("fddir\n");
    fddir->dirEntryPosition = 0;
    fddir->di = fs_readdir(fddir);
    //printf("readdir\n");
    fddir->dirEntryPosition = 0;
    //printf("direntryposition\n");
    return fddir;

}


struct fs_diriteminfo* fs_readdir(fdDir* DIRdirp) {
   
    struct fs_diriteminfo* itemInfo = malloc(sizeof(*itemInfo));

    struct DirectoryEntry* dir = malloc(512 * 6);
    //printf("readdir malloced\n");
    LBAread(dir, 6, DIRdirp->dirBlock);  // Loads the directory

    while (DIRdirp->dirEntryPosition < 50) {
        if (!dir[DIRdirp->dirEntryPosition].name || dir[DIRdirp->dirEntryPosition].name[0] == 0) {
            DIRdirp->dirEntryPosition++;
            continue;
        }
        else {
            itemInfo->d_reclen = dir[DIRdirp->dirEntryPosition].fileSize;

            strcpy(itemInfo->d_name, dir[DIRdirp->dirEntryPosition].name);

            DIRdirp->dirEntryPosition++;
            break;
        }
    }
    
    
    free(dir);

    //printf("Found entry %s\n", itemInfo->d_name);

    if (DIRdirp->dirEntryPosition == 50) {
        return NULL;
    }
    else {
        return itemInfo;
    }
    
    

}


int fs_closedir(fdDir* dirp) {
    // check for null direcotry
    if (dirp == NULL) {
        printf("Error: Cannot close directory - pointer is NULL!\n");
        return -1;
    }
    
    // Free used memory
    if(dirp->di) {
        free(dirp->di);
    }

    free(dirp);

    return 0;
}

// Retrieves and returns directory based on the path
int fs_stat(const char* path, struct fs_stat* stat) {
    struct DirectoryEntry* entries = malloc(512 * 6); // Allocates memory for directory entries
    if (!entries) return -1;
    int pos = ParsePath(path);     // Gets block from path
    if (pos < 0) {
        free(entries); return -1;
    }
    LBAread(entries, 6, pos); // Reads the directory
    struct DirectoryEntry entry = entries[0];
    stat->st_size = entry.fileSize;
    free(entries);  // Frees memory
    return 0;
}

// Delete the file from the directory
int fs_delete(char* filename) {

    char tempString[MAXLENGTH];

    //check filename is NULL or empty
    if (filename == NULL || strlen(filename) == 0) {
        perror("No filename!");
        return 0;
    }

    strcpy(tempString, filename);

    int fileBlockNum = ParsePath(tempString);

    char* lastSlash = strrchr(tempString, '/');

    if (lastSlash == NULL) {
        printf("No forward slash in pathname\n");
        return -1;
    }
    else {
        lastSlash[1] = '\0';
    }

    //printf("tempString : %s\n", tempString);

    int dirBlock = ParsePath(tempString);

    //printf("dirBlock : %d\n", dirBlock);

    //check if block is valid
    if (dirBlock == INVALIDBLOCK) {
        perror("Invalid block!");
        return 0;
    }

    struct DirectoryEntry* dir = malloc(512 * 6); // Load the directory
    LBAread(dir, 6, dirBlock);   // Read from disk

    for (int i = 0; i < 50; i++) { //Goes through directory entires
        if (dir[i].inWhichBlock == fileBlockNum) {  // Checks if block matches
            dir[i].name[0] = 0;   // Marks as deleted
            LBAwrite(dir, 6, dirBlock);
            deallocate_blocks(dir[i].inWhichBlock, dir[i].fileSize); // Deallocate blocks from bitmap
            free(dir);   // Frees memory
            return 0;
        }
    }

    printf("File not found\n");
    return -1;

}

// Removes directory if empty 
int fs_rmdir(const char* pathname) {
    struct DirectoryEntry* dir = malloc(512 * 6); 

    uint32_t block = ParsePath(pathname); 

    LBAread(dir, 6, block);  // Loads the directory

    for (int i = 2; i < 50; i++) { // Goes through entries
        if (dir[i].name[0]) {   // Stops if something's inside
            printf("Directory cannot be removed because it is not empty\n");
            return free(dir), -1; // If not empty returns error
        }
    }

    struct DirectoryEntry* parentDir = malloc(512 * 6); 

    LBAread(parentDir, 6, dir[1].inWhichBlock); // Loads the parent directory

    for (int i = 2; i < 50; i++) { //Goes through entries
        if (parentDir[i].inWhichBlock == block) {   // Stops if found directory entry in parent directory for this directory
            parentDir[i].name[0] = 0; // Marks as deleted
        }
    }

    deallocate_blocks(block, 512 * 6); // Deallocate blocks from bitmap
    LBAwrite(parentDir, 6, dir[1].inWhichBlock);
    LBAwrite(dir, 6, block); // This writes back
    free(parentDir);
    free(dir);    // Free memory
    return 0;
}