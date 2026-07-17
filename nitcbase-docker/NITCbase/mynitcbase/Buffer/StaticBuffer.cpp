#include "StaticBuffer.h"
#include "../define/constants.h"

/*
 * Static data members
 */
unsigned char StaticBuffer::blocks[BUFFER_CAPACITY][BLOCK_SIZE];
struct BufferMetaInfo StaticBuffer::metainfo[BUFFER_CAPACITY];
unsigned char StaticBuffer::blockAllocMap[DISK_BLOCKS];

/*
 * Constructor
 * Initializes all buffer blocks as free
 */
StaticBuffer::StaticBuffer(){
	for (int blockIndex = 0, blockAllocMapSlot = 0; blockIndex < 4; blockIndex++) {
		unsigned char buffer [BLOCK_SIZE];
		Disk::readBlock(buffer, blockIndex);

		for (int slot = 0; slot < BLOCK_SIZE; slot++, blockAllocMapSlot++)
			StaticBuffer::blockAllocMap[blockAllocMapSlot] = buffer[slot];
	}

	// initialise all blocks as free
	for (int bufferIndex = 0; bufferIndex < BUFFER_CAPACITY; bufferIndex++) {
		metainfo[bufferIndex].free = true;
		metainfo[bufferIndex].dirty = false;
		metainfo[bufferIndex].timeStamp = -1;
		metainfo[bufferIndex].blockNum = -1;
    }

}
/*
 * Destructor
 * No write-back in Stage 3
 */

   // write back all modified blocks on system exit
/*StaticBuffer::~StaticBuffer() {
    for (int i = 0; i < 4; i++) {
    Disk::writeBlock(blockAllocMap + (i * BLOCK_SIZE),i);
    }

    for (int bufferIndex = 0; bufferIndex < BUFFER_CAPACITY; bufferIndex++) {

        if (metainfo[bufferIndex].free == false &&
            metainfo[bufferIndex].dirty == true) {

            Disk::writeBlock(blocks[bufferIndex],metainfo[bufferIndex].blockNum);
        }
    }
}*/
StaticBuffer::~StaticBuffer() {
	for (int blockIndex = 0, blockAllocMapSlot = 0; blockIndex < 4; blockIndex++) {
		unsigned char buffer [BLOCK_SIZE];

		for (int slot = 0; slot < BLOCK_SIZE; slot++, blockAllocMapSlot++) 
			buffer[slot] = blockAllocMap[blockAllocMapSlot];

		Disk::writeBlock(buffer, blockIndex);
	}

  	// iterate through all the buffer blocks, write back blocks 
	// with metainfo as free=false,dirty=true using Disk::writeBlock()

	for (int bufferIndex = 0; bufferIndex < BUFFER_CAPACITY; bufferIndex++) {
		if (metainfo[bufferIndex].free == false 
			&& metainfo[bufferIndex].dirty == true)
			Disk::writeBlock(blocks[bufferIndex], metainfo[bufferIndex].blockNum);
	}
}

/*
 * Returns the index of a free buffer and associates it with blockNum
 */
int StaticBuffer::getFreeBuffer(int blockNum)
{
    // Check if blockNum is valid
    if (blockNum <= 0 || blockNum >= DISK_BLOCKS)
        return E_OUTOFBOUND;

    // increase the timeStamp in metaInfo of all occupied buffers
    for (int i = 0; i < BUFFER_CAPACITY; i++) {
        if (metainfo[i].free == false)
            metainfo[i].timeStamp++;
    }

    // let bufferNum be used to store the buffer number
    int bufferNum = -1;

    // iterate through metainfo and check if there is any buffer free
    for (int i = 0; i < BUFFER_CAPACITY; i++) {
        if (metainfo[i].free == true) {
            bufferNum = i;
            break;
        }
    }

    // if a free buffer is not available
    if (bufferNum == -1) {
        int maxTime = -1;

        // find the buffer with the largest timestamp
        for (int i = 0; i < BUFFER_CAPACITY; i++) {
            if (metainfo[i].timeStamp > maxTime) {
                maxTime = metainfo[i].timeStamp;
                bufferNum = i;
            }
        }

        // IF IT IS DIRTY, write back to disk
        if (metainfo[bufferNum].dirty == true) {
            Disk::writeBlock(blocks[bufferNum],metainfo[bufferNum].blockNum);
                             
        }
    }

    // update the metaInfo entry
    metainfo[bufferNum].free = false;
    metainfo[bufferNum].dirty = false;
    metainfo[bufferNum].blockNum = blockNum;
    metainfo[bufferNum].timeStamp = 0;

    // return the buffer number
    return bufferNum;
}


/*
 * Returns buffer index containing blockNum
 * or E_BLOCKNOTINBUFFER if not found
 */
int StaticBuffer::getBufferNum(int blockNum) {

    // check for valid disk block number
    if (blockNum < 0 || blockNum >= DISK_BLOCKS) {
        return E_OUTOFBOUND;
    }

    // search for block in buffer
    for (int bufferIndex = 0; bufferIndex < BUFFER_CAPACITY; bufferIndex++) {
        if (metainfo[bufferIndex].free == false &&
            metainfo[bufferIndex].blockNum == blockNum) {
            return bufferIndex;
        }
    }

    // block not present in buffer
    return E_BLOCKNOTINBUFFER;
}
int StaticBuffer::setDirtyBit(int blockNum){
    // find the buffer index corresponding to the block using getBufferNum().
	int bufferIndex = getBufferNum(blockNum);

    //! if block is not present in the buffer (bufferNum = E_BLOCKNOTINBUFFER)
	if (bufferIndex == E_BLOCKNOTINBUFFER)
        return E_BLOCKNOTINBUFFER;

    //! if blockNum is out of bound (bufferNum = E_OUTOFBOUND)
	if (bufferIndex == E_OUTOFBOUND)
        return E_OUTOFBOUND;

    // else (the bufferNum is valid)
    //     set the dirty bit of that buffer to true in metainfo
	metainfo[bufferIndex].dirty = true;

    return SUCCESS;
}
int StaticBuffer::getStaticBlockType(int blockNum) {

    // Step 1: Validate block number
    if (blockNum <= 0 || blockNum >= DISK_BLOCKS) {
        return E_OUTOFBOUND;
    }

    // Step 2: Return block type from allocation map
    return (int) blockAllocMap[blockNum];
}