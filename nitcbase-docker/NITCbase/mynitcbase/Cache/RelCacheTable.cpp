#include "RelCacheTable.h"
#include "../Disk_Class/Disk.h" 
#include "../define/constants.h" 
#include <iostream>
#include <cstring>
#include <cstdio>
#include <cstdlib>

RelCacheEntry* RelCacheTable::relCache[MAX_OPEN];

/*
Get the relation catalog entry for the relation with rel-id `relId` from the cache
NOTE: this function expects the caller to allocate memory for `*relCatBuf`
*/
int RelCacheTable::getRelCatEntry(int relId, RelCatEntry* relCatBuf) {
  if (relId < 0 || relId >= MAX_OPEN) {
    return E_OUTOFBOUND;
  }

  // if there's no entry at the rel-id
  if (relCache[relId] == nullptr) {
    return E_RELNOTOPEN;
  }

  // copy the value to the relCatBuf argument
  *relCatBuf = relCache[relId]->relCatEntry;

  return SUCCESS;
}

/* Converts a relation catalog record to RelCatEntry struct
    We get the record as Attribute[] from the BlockBuffer.getRecord() function.
    This function will convert that to a struct RelCatEntry type.
NOTE: this function expects the caller to allocate memory for `*relCatEntry`
*/
void RelCacheTable::recordToRelCatEntry(union Attribute record[RELCAT_NO_ATTRS],RelCatEntry* relCatEntry) {

  strcpy(relCatEntry->relName, record[RELCAT_REL_NAME_INDEX].sVal);

  relCatEntry->numAttrs = (int)record[RELCAT_NO_ATTRIBUTES_INDEX].nVal;
  relCatEntry->numRecs =(int) record[RELCAT_NO_RECORDS_INDEX].nVal;

  relCatEntry->firstBlk =(int) record[RELCAT_FIRST_BLOCK_INDEX].nVal;

  relCatEntry->lastBlk =(int) record[RELCAT_LAST_BLOCK_INDEX].nVal;

  relCatEntry->numSlotsPerBlk =(int) record[RELCAT_NO_SLOTS_PER_BLOCK_INDEX].nVal;

}

int RelCacheTable::getSearchIndex(int relId, RecId* searchIndex) {
  if (relId < 0 || relId >= MAX_OPEN) {
        return E_OUTOFBOUND;
    }

    // 2. relation open check
    if (relCache[relId] == nullptr) {
        return E_RELNOTOPEN;
    }

  // copy the searchIndex field of the Relation Cache entry corresponding
  //   to input relId to the searchIndex variable.
  *searchIndex = relCache[relId]->searchIndex;
  return SUCCESS;
}


int RelCacheTable::setSearchIndex(int relId, RecId* searchIndex) {

 if (relId < 0 || relId >= MAX_OPEN) {
        return E_OUTOFBOUND;
    }

    // 2. relation open check
    if (relCache[relId] == nullptr) {
        return E_RELNOTOPEN;
    }

    // 3. update searchIndex in cache
    relCache[relId]->searchIndex = *searchIndex;

  return SUCCESS;
}

int RelCacheTable::resetSearchIndex(int relId) {

    RecId invalidRecId;
    invalidRecId.block = -1;
    invalidRecId.slot = -1;

    return setSearchIndex(relId, &invalidRecId);
}





int RelCacheTable::setRelCatEntry(int relId, RelCatEntry *relCatBuf) {

    // Check bounds
    if (relId < 0 || relId >= MAX_OPEN) {
        return E_OUTOFBOUND;
    }

    // Check if relation is open
    if (relCache[relId] == NULL) {
        return E_RELNOTOPEN;
    }

    //Copy relCatBuf into cache entry
    relCache[relId]->relCatEntry = *relCatBuf;

    // Mark cache entry dirty
    relCache[relId]->dirty = true;

    return SUCCESS;
}



void RelCacheTable::relCatEntryToRecord(RelCatEntry *relCatEntry,Attribute *record) {

    
    strcpy(record[0].sVal, relCatEntry->relName);

   
    record[1].nVal = relCatEntry->numAttrs;

    
    record[2].nVal = relCatEntry->numRecs;

    
    record[3].nVal = relCatEntry->firstBlk;

    
    record[4].nVal = relCatEntry->lastBlk;

    
    record[5].nVal = relCatEntry->numSlotsPerBlk;
}
