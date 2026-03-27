#include "BlockBuffer.h"       // RecBuffer, HeadInfo
#include "../Disk_Class/Disk.h"           // Disk
// Attribute, NUMBER
#include "../define/constants.h"           // RELCAT_BLOCK, ATTRCAT_BLOCK, RELCAT_NO_ATTRS, ATTRCAT_NO_ATTRS
#include <iostream>
#include <cstring>
#include <cstdio>
#include <cstdlib>

// BlockBuffer constructor
BlockBuffer::BlockBuffer(int blockNum) {
    this->blockNum = blockNum;
}
BlockBuffer::BlockBuffer(char blocktype){
    // allocate a block on the disk and a buffer in memory to hold the new block of
    // given type using getFreeBlock function and get the return error codes if any.
	// * NOTE: this line should be changed later
	int blockType = blocktype == 'R' ? REC : UNUSED_BLK; 

	int blockNum = getFreeBlock(blockType);
	if (blockNum < 0 || blockNum >= DISK_BLOCKS) {
		std::cout << "Error: Block is not available\n";
		this->blockNum = blockNum;
		return;
	}

	// // int bufferIndex = StaticBuffer::getFreeBuffer(blockNum);
	// // if (bufferIndex < 0 || bufferIndex >= BUFFER_CAPACITY) {
	// // 	std::cout << "Error: Buffer is not available\n";
	// // 	return;
	// // }
		
    // set the blockNum field of the object to that of the allocated block
    // number if the method returned a valid block number,
    // otherwise set the error code returned as the block number.

	this->blockNum = blockNum;

    // (The caller must check if the constructor allocatted block successfully
    // by checking the value of block number field.)
}


// RecBuffer constructor (calls parent constructor)
RecBuffer::RecBuffer(int blockNum) : BlockBuffer(blockNum) {}
RecBuffer::RecBuffer() : BlockBuffer('R') {}

// ---------------------- BlockBuffer ----------------------
int BlockBuffer::getHeader(struct HeadInfo *head) {
  unsigned char *bufferPtr;
  int ret = loadBlockAndGetBufferPtr(&bufferPtr);
  if (ret != SUCCESS) {
    return ret;  
  }

  // populate the header fields
  memcpy(&head->numSlots,  bufferPtr + 24, 4);
  memcpy(&head->numEntries, bufferPtr + 16, 4);
  memcpy(&head->numAttrs,  bufferPtr + 20, 4);
  memcpy(&head->rblock,    bufferPtr + 12, 4);
  memcpy(&head->lblock,    bufferPtr + 8, 4);

  return SUCCESS;
}



// ---------------------- RecBuffer ----------------------
int RecBuffer::getRecord(union Attribute *rec, int slotNum) {
  struct HeadInfo head;

  // get the header using this.getHeader()
  this->getHeader(&head);

  int attrCount = head.numAttrs;
  int slotCount = head.numSlots;

  unsigned char *bufferPtr;
  int ret = loadBlockAndGetBufferPtr(&bufferPtr);
  if (ret != SUCCESS) {
    return ret;
  }

  int recordSize = attrCount * ATTR_SIZE;
  int slotMapSize = slotCount;

  unsigned char *slotPointer =
      bufferPtr + HEADER_SIZE + slotMapSize + (recordSize * slotNum);

  memcpy(rec, slotPointer, recordSize);

  return SUCCESS;
}


int BlockBuffer::loadBlockAndGetBufferPtr(unsigned char **buffPtr) {

    // 1. Check if block already present in buffer
    int bufferNum = StaticBuffer::getBufferNum(this->blockNum);

    if (bufferNum != E_BLOCKNOTINBUFFER) {

        // Buffer HIT → update LRU timestamps
        for (int i = 0; i < BUFFER_CAPACITY; i++) {
            if (StaticBuffer::metainfo[i].free == false) {
                StaticBuffer::metainfo[i].timeStamp++;
            }
        }
        StaticBuffer::metainfo[bufferNum].timeStamp = 0;

    } else {

        // 2. Buffer MISS → get a free buffer
        bufferNum = StaticBuffer::getFreeBuffer(this->blockNum);
        if (bufferNum == E_OUTOFBOUND) {
            return E_OUTOFBOUND;
        }

        // 3. Read block from disk into buffer
        Disk::readBlock(
            StaticBuffer::blocks[bufferNum],
            this->blockNum
        );

        // 4. Initialize metadata
        StaticBuffer::metainfo[bufferNum].dirty = false;

        // LRU update
        for (int i = 0; i < BUFFER_CAPACITY; i++) {
            if (StaticBuffer::metainfo[i].free == false) {
                StaticBuffer::metainfo[i].timeStamp++;
            }
        }
        StaticBuffer::metainfo[bufferNum].timeStamp = 0;
    }

    // 5. Return pointer to buffer
    *buffPtr = StaticBuffer::blocks[bufferNum];
    return SUCCESS;
}

int compareAttrs(Attribute attr1, Attribute attr2, int attrType) {

    if (attrType == STRING) {
        return strncmp(attr1.sVal, attr2.sVal, ATTR_SIZE);
    }

    if (attrType == NUMBER) {
        if (attr1.nVal < attr2.nVal) return -1;
        if (attr1.nVal > attr2.nVal) return 1;
        return 0;
    }

    return 0;
}
int RecBuffer::setRecord(union Attribute *rec, int slotNum) {
    unsigned char *bufferPtr;

    int status = loadBlockAndGetBufferPtr(&bufferPtr);
    if (status != SUCCESS) return status;

    struct HeadInfo head;
    getHeader(&head);

    int numAttrs = head.numAttrs;
    int numSlots = head.numSlots;

    if (slotNum < 0 || slotNum >= numSlots)
        return E_OUTOFBOUND;

    int recordSize = numAttrs * ATTR_SIZE;

    unsigned char *recordPtr =
        bufferPtr + HEADER_SIZE + numSlots + (slotNum * recordSize);

    memcpy(recordPtr, rec, recordSize);

    int ret=StaticBuffer::setDirtyBit(this->blockNum);
    if(ret!=SUCCESS){
      std::cout<<"Error\n";
    }

    return SUCCESS;
}
int BlockBuffer::setHeader(struct HeadInfo *head) {

    unsigned char *bufferPtr;

    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    // ATOMIC HEADER COPY
    memcpy(bufferPtr, head, sizeof(HeadInfo));

    return StaticBuffer::setDirtyBit(this->blockNum);
}

int BlockBuffer::setBlockType(int blockType) {

    unsigned char *bufferPtr;

    // Load block into buffer and get buffer pointer
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    // Store block type in the first 4 bytes of the block
    *((int32_t *)bufferPtr) = blockType;

    // Update block allocation map entry for this block
    StaticBuffer::blockAllocMap[this->blockNum] = blockType;

    // Mark buffer block as dirty
    ret = StaticBuffer::setDirtyBit(this->blockNum);
    if (ret != SUCCESS)
        return ret;

    return SUCCESS;
}
int BlockBuffer::getFreeBlock(int blockType) {

    int blockNum;
    for (blockNum = 0; blockNum < DISK_BLOCKS; blockNum++) {
        if (StaticBuffer::blockAllocMap[blockNum] == UNUSED_BLK)
            break;
    }

    if (blockNum == DISK_BLOCKS)
        return E_DISKFULL;

    this->blockNum = blockNum;

    int bufferNum = StaticBuffer::getFreeBuffer(blockNum);
    if (bufferNum < 0 || bufferNum >= BUFFER_CAPACITY)
        return bufferNum;

    HeadInfo header;
    header.blockType  = blockType;
    header.pblock     = -1;
    header.lblock     = -1;
    header.rblock     = -1;
    header.numEntries = 0;
    header.numAttrs   = 0;
    header.numSlots   = 0;

    setHeader(&header);

    // update allocation map ONCE
    StaticBuffer::blockAllocMap[blockNum] = blockType;
    StaticBuffer::setDirtyBit(blockNum);

    return blockNum;
}

int RecBuffer::setSlotMap(unsigned char *slotMap) {

    unsigned char *bufferPtr;

    int ret = loadBlockAndGetBufferPtr(&bufferPtr);
    if (ret != SUCCESS)
        return ret;

    HeadInfo header;
    ret = getHeader(&header);
    if (ret != SUCCESS)
        return ret;

    int numSlots = header.numSlots;

    memcpy(bufferPtr + HEADER_SIZE,
           slotMap,
           numSlots * sizeof(unsigned char));

    return StaticBuffer::setDirtyBit(this->blockNum);
}

int BlockBuffer::getBlockNum() {
  return this->blockNum;

  // return corresponding block number.
}


void BlockBuffer::releaseBlock() {

    // if block already invalid, do nothing
    if(blockNum == INVALID_BLOCKNUM)
        return;

    // get buffer number of this block
    int bufferNum = StaticBuffer::getBufferNum(blockNum);

    // if block is present in buffer
    if(bufferNum != E_BLOCKNOTINBUFFER) {
        // free the buffer
        StaticBuffer::metainfo[bufferNum].free = true;
    }

    // free the block in disk allocation map
    StaticBuffer::blockAllocMap[blockNum] = UNUSED_BLK;

    // invalidate this BlockBuffer object
    blockNum = INVALID_BLOCKNUM;
}


// call the corresponding parent constructor
IndBuffer::IndBuffer(char blockType) : BlockBuffer(blockType){}
// call the corresponding parent constructor
IndBuffer::IndBuffer(int blockNum) : BlockBuffer(blockNum){}


IndInternal::IndInternal() : IndBuffer('I'){}
// call the corresponding parent constructor
// 'I' used to denote IndInternal.
IndInternal::IndInternal(int blockNum) : IndBuffer(blockNum){}
// call the corresponding parent constructor

IndLeaf::IndLeaf() : IndBuffer('L'){} // this is the way to call parent non-default constructor.
// 'L' used to denote IndLeaf.
//this is the way to call parent non-default constructor.
IndLeaf::IndLeaf(int blockNum) : IndBuffer(blockNum){}


int IndInternal::getEntry(void *ptr, int indexNum)
{
    if (indexNum < 0 || indexNum >= MAX_KEYS_INTERNAL)
        return E_OUTOFBOUND;

    unsigned char *bufferPtr;
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);

    if (ret != SUCCESS)
        return ret;

    InternalEntry *internalEntry = (InternalEntry *)ptr;

    unsigned char *entryPtr =
        bufferPtr + HEADER_SIZE + (indexNum * 20);

    memcpy(&(internalEntry->lChild), entryPtr, sizeof(int32_t));
    memcpy(&(internalEntry->attrVal), entryPtr + 4, sizeof(Attribute));
    memcpy(&(internalEntry->rChild), entryPtr + 20, sizeof(int32_t));

    return SUCCESS;
}



int IndLeaf::getEntry(void *ptr, int indexNum)
{
    // Step 1: bounds check
    if (indexNum < 0 || indexNum >= MAX_KEYS_LEAF)
        return E_OUTOFBOUND;

    // Step 2: get block buffer
    unsigned char *bufferPtr;
    int ret = loadBlockAndGetBufferPtr(&bufferPtr);

    if (ret != SUCCESS)
        return ret;

    // Step 3: locate entry
    unsigned char *entryPtr =
        bufferPtr + HEADER_SIZE + (indexNum * LEAF_ENTRY_SIZE);

    // Step 4: copy entire entry
    memcpy((struct Index *)ptr, entryPtr, LEAF_ENTRY_SIZE);

    // Step 5: return
    return SUCCESS;
}