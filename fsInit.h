/**************************************************************
* Class::  CSC-415-01 Summer 2025
* Name:: Anmol Tadikonda, Yuhang Wei, Bryan Escobar, Edgar Jaquez
* Student IDs:: 922643511, 923749629, 922876796, 923919292
* GitHub-Name:: csc415-filesystem-JustinWei110
* Group-Name:: Operating System 2
* Project:: Basic File System
*
* File:: fsInit.h
*
* Description:: The header file for the main driver for file system assignment.
*
* This file is we declared our VCB, and Directory entry along with some custom functions.
*
**************************************************************/
#include "fsLow.h"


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
    time_t createdTime;
    uint32_t isDirectory;
    uint32_t padding[2];
};

uint32_t allocate_blocks(uint32_t numBlocks);
int deallocate_blocks(uint32_t blockStart, uint32_t size);
int initFreeSpace(uint64_t numberOfBlocks);