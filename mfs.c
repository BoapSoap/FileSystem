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
currentDir cwd = { "/", 0 };

//compare with the name
uint32_t ParsePath(char* pathname) {
    //check the name is empty
    if (pathname == NULL || strlen(pathname) == 0) {
        perror("Failed path!");
    }

    struct VCBtype* vcb = malloc(sizeof(struct VCBtype));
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

    struct DirectoryEntry* entries = malloc(blockSize * neededBlocks);
    //check entries is succeed
    if (!entries) {
        perror("Directory allocated failed!");
        return INVALIDBLOCK;
    }

    LBAread(entries, neededBlocks, cwd.currentBlock);

    //find the block
    for (int i = 0; i < entriesCount; i++) {
        if (strcmp(entries[i].name, pathname) == 0) {
            uint32_t block = entries[i].inWhichBlock;
            free(vcb);
            free(entries);
            return block;
        }
    }

    return INVALIDBLOCK;

}


int fs_setcwd(char* pathname) {
    //check the name is empty
    if (pathname == NULL || strlen(pathname) == 0) {
        perror("Failed path!");
        return -1;
    }

    //check the block is valid
    uint32_t block = ParsePath(pathname);
    if (block == INVALIDBLOCK) {
        perror("Invalid block!");
        return -1;
    }

    struct VCBtype* vcb = malloc(sizeof(struct VCBtype));
    //check VCB can allocate block
    if (!vcb) {
        perror("VCB allocated failed!");
        return -1;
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

    struct DirectoryEntry* entries = malloc(blockSize * neededBlocks);
    //check entries is succeed
    if (!entries) {
        perror("Directory allocated failed!");
        return -1;
    }

    //read the content
    LBAread(entries, neededBlocks, block);

    //set the path and blocks
    strncpy(cwd.currentPath, pathname, MAXLENGTH);
    cwd.currentBlock = block;

    //free memory to avoid leak
    free(vcb);
    free(entries);

    return 0;
}


char* fs_getcwd(char* pathname, size_t size) {
    //check pathbuffer is valid
    if (pathname == NULL || size == 0) {
        perror("No pathbuffer");
        return NULL;
    }

    //set the current path to buffer, and in order to get path
    strncpy(pathname, cwd.currentPath, size - 1);

    //set the last char is '\0'
    pathname[size - 1] = '\0';

    return pathname;
}


int fs_isFile(char* filename) {
    //check filename is NULL or enmty
    if (filename == NULL || strlen(filename) == 0) {
        perror("No filename!");
        return 0;
    }

    //check if block is valid
    uint32_t block = ParsePath(filename);
    if (block == INVALIDBLOCK) {
        perror("Invalid block!");
        return 0;
    }

    struct VCBtype* vcb = malloc(sizeof(struct VCBtype));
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

    struct DirectoryEntry* entries = malloc(blockSize * neededBlocks);
    //check entries is succeed
    if (!entries) {
        perror("Directory allocated failed!");
        free(vcb);
        return -1;
    }

    //read the content
    LBAread(entries, neededBlocks, block);

    //search the last '/' to get the position
    char* lastSingal = strrchr(filename, '/');
    if (lastSingal == NULL) {
        lastSingal = filename;
    }
    else {
        lastSingal = lastSingal + 1;
    }

    //search and compare with the filename in directory
    for (int i = 0; i < entriesCount; i++) {
        if (strcmp(entries[i].name, lastSingal) == 0 && entries[i].isDirectory == 0) {
            return 1;
        }
    }

    return 0;

}


int fs_isDir(char* pathname) {
    //check pathname is NULL or enmty
    if (pathname == NULL || strlen(pathname) == 0) {
        perror("No filename!");
        return 0;
    }

    //check if block is valid
    uint32_t block = ParsePath(pathname);
    if (block == INVALIDBLOCK) {
        perror("Invalid block!");
        return 0;
    }

    struct VCBtype* vcb = malloc(sizeof(struct VCBtype));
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

    struct DirectoryEntry* entries = malloc(blockSize * neededBlocks);
    //check entries is succeed
    if (!entries) {
        perror("Directory allocated failed!");
        free(vcb);
        return -1;
    }

    //read the content
    LBAread(entries, neededBlocks, block);

    //search the last '/' to get the position
    char* lastSingal = strrchr(pathname, '/');
    if (lastSingal == NULL) {
        lastSingal = pathname;
    }
    else {
        lastSingal = lastSingal + 1;
    }

    //search and compare with the pathname 
    for (int i = 0; i < entriesCount; i++) {
        if (strcmp(entries[i].name, lastSingal) == 0 && entries[i].isDirectory == 1) {
            return 1;
        }
    }

    return 0;
}


int fs_mkdir(const char* pathname, mode_t mode) {
    // Check if path is NULL or too long

    char* modPathname = pathname;

    size_t length = strlen(modPathname);

    if (modPathname == NULL || length >= MAXLENGTH) {
        errno = ENAMETOOLONG;
        return -1;
    }

    if (ParsePath(modPathname) != INVALIDBLOCK) {
        printf("Directory already exists");
        return -1;
    }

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


    // Write last word to a separate variable
    int j = 0;

    for (int i = length - 1 - count; i < length; i++) {
        if (j >= 32) {
            printf("Directory name is too large");
            return -1;
        }
        dirName[j] = modPathname[i];
        j++;
    }

    modPathname[length - 1 - count - 1] = '\0'; // Cut off the last word so we can use this for ParsePath

    int parentBlock = ParsePath(modPathname);

    struct DirectoryEntry* parentEntries = malloc(512 * 6); // Allocates memory for parent directory entries
    if (!parentEntries) return -1;
    LBAread(parentEntries, 6, parentBlock); // Reads the directory

    uint32_t newDirStartBlock = allocate_blocks(6);

    struct DirectoryEntry parentInfo = parentEntries[0];
    struct DirectoryEntry newDirInfo;

    for (int i = 2; i < 50; i++) { // Goes through entries
        if (!parentEntries[i].name[0]) {   // Stops if empty
            strcpy(newDirInfo.name, dirName);
            newDirInfo.inWhichBlock = newDirStartBlock;
            newDirInfo.createdTime = time(NULL);
            newDirInfo.isDirectory = 1;
            newDirInfo.fileSize = 50 * 60;
            parentEntries[i] = newDirInfo;
            break;
        }
    }
    
    struct DirectoryEntry* newDirEntries = malloc(512 * 6); // Allocates memory for directory entries
    if (!newDirEntries) return -1;
    LBAread(newDirEntries, 6, newDirStartBlock); // Reads the directory

    // Set first two entries of our new directory
    newDirEntries[0] = newDirInfo;
    newDirEntries[1] = parentInfo;

    // Success
    return 0;
}


fdDir* fs_opendir(const char* pathname) {


    uint32_t block = ParsePath(pathname);

    struct DirectoryEntry* dir = malloc(512 * 6);
    LBAread(dir, 6, block);  // Loads the directory

    fdDir* fddir;

    fddir->d_reclen = dir[0].fileSize;
    fddir->dirEntryPosition = 0;
    fddir->di = fs_readdir(fddir);
    fddir->dirBlock = block;

    return fddir;

}


struct fs_diriteminfo* fs_readdir(fdDir* DIRdirp) {
   
    struct fs_diriteminfo* itemInfo;

    struct DirectoryEntry* dir = malloc(512 * 6);
    LBAread(dir, 6, DIRdirp->dirBlock);  // Loads the directory

    itemInfo->d_reclen = dir[DIRdirp->dirEntryPosition].fileSize;
    strcpy(itemInfo->d_name, dir[DIRdirp->dirEntryPosition].name);

    DIRdirp->dirEntryPosition++;

    return itemInfo;

}


int fs_closedir(fdDir* dirp) {
    // check for null direcotry
    if (dirp == NULL) {
        printf("Error: Cannot close directory - pointer is NULL!\n");
        return -1;
    }

    // Free used memory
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
    struct DirectoryEntry* dir = malloc(512 * 6); // Load the directory
    int block = cwd.currentBlock;   // Get the block location
    LBAread(dir, 6, block);   // Read from disk

    for (int i = 0; i < 50; i++) { //Goes through directory entires
        if (!strcmp(filename, dir[i].name)) {  // Checks name match in directoy
            dir[i].name[0] = 0;   // Marks as deleted
            LBAwrite(dir, 6, block);
            deallocate_blocks(dir[i].inWhichBlock, dir[i].fileSize); // Deallocate blocks from bitmap
            free(dir);   // Frees memory
            return 0;
        }
    }
}

// Removes directory if empty 
int fs_rmdir(const char* pathname) {
    struct DirectoryEntry* dir = malloc(512 * 6); 

    uint32_t block = ParsePath(pathname); 

    LBAread(dir, 6, block);  // Loads the directory

    for (int i = 2; i < 50; i++) { // Goes through entries
        if (dir[i].name[0]) {   // Stops if something's inside
            return free(dir), -1; // If not empty returns error
        }
    }

    struct DirectoryEntry* parentDir = malloc(512 * 6); 

    LBAread(parentDir, 6, dir[1].inWhichBlock); // Loads the parent directory

    for (int i = 2; i < 50; i++) { //Goes through entries
        if (!strcmp(parentDir[i].name, dir[0].name)) {   // Stops if found directory entry in parent directory for this directory
            parentDir[i].name[0] = 0; // Marks as deleted
        }
    }

    deallocate_blocks(block, 512 * 6); // Deallocate blocks from bitmap
    LBAwrite(dir, 6, block); // This writes back
    free(dir);    // Free memory
    return 0;
}