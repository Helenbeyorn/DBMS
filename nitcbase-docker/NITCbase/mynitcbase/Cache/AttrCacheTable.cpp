#include "AttrCacheTable.h"
#include "../Disk_Class/Disk.h" 
#include "../define/constants.h" 
#include <iostream>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstring>

AttrCacheEntry* AttrCacheTable::attrCache[MAX_OPEN];

/* returns the attrOffset-th attribute for the relation corresponding to relId
NOTE: this function expects the caller to allocate memory for `*attrCatBuf`
*/
int AttrCacheTable::getAttrCatEntry(int relId, int attrOffset,AttrCatEntry* attrCatBuf) {

  // check if 0 <= relId < MAX_OPEN
  if (relId < 0 || relId >= MAX_OPEN) {
    return E_OUTOFBOUND;
  }

  // check if relation is open
  if (attrCache[relId] == nullptr) {
    return E_RELNOTOPEN;
  }

  // traverse the linked list of attribute cache entries
  for (AttrCacheEntry* entry = attrCache[relId];
       entry != nullptr;
       entry = entry->next) {

    if (entry->attrCatEntry.offset == attrOffset) {

      // copy entry->attrCatEntry to *attrCatBuf
      *attrCatBuf = entry->attrCatEntry;
      return SUCCESS;
    }
  }

  // there is no attribute at this offset
  return E_ATTRNOTEXIST;
}


/* Converts a attribute catalog record to AttrCatEntry struct
    We get the record as Attribute[] from the BlockBuffer.getRecord() function.
    This function will convert that to a struct AttrCatEntry type.
*/


void AttrCacheTable::recordToAttrCatEntry(union Attribute record[ATTRCAT_NO_ATTRS],AttrCatEntry* attrCatEntry) {

  strcpy(attrCatEntry->relName,record[ATTRCAT_REL_NAME_INDEX].sVal);

  strcpy(attrCatEntry->attrName,record[ATTRCAT_ATTR_NAME_INDEX].sVal);

  attrCatEntry->offset =(int) record[ATTRCAT_OFFSET_INDEX].nVal;

  attrCatEntry->attrType =(int) record[ATTRCAT_ATTR_TYPE_INDEX].nVal;

  attrCatEntry->primaryFlag =(int) record[ATTRCAT_PRIMARY_FLAG_INDEX].nVal;

  attrCatEntry->rootBlock =(int) record[ATTRCAT_ROOT_BLOCK_INDEX].nVal;
}


int AttrCacheTable::getAttrCatEntry(
    int relId,
    char attrName[ATTR_SIZE],
    AttrCatEntry* attrCatBuf
) {
    // 1. check relId bounds
    if (relId < 0 || relId >= MAX_OPEN) {
        return E_OUTOFBOUND;
    }

    // 2. check if relation is open
    if (attrCache[relId] == nullptr) {
        return E_RELNOTOPEN;
    }

    // 3. iterate through attribute cache linked list
    AttrCacheEntry* curr = attrCache[relId];

    while (curr != nullptr) {
        if (strcmp(curr->attrCatEntry.attrName, attrName) == 0) {
            // match found → copy entry
            *attrCatBuf = curr->attrCatEntry;
            return SUCCESS;
        }
        curr = curr->next;
    }

    // 4. attribute not found
    return E_ATTRNOTEXIST;
}







int AttrCacheTable::getSearchIndex(int relId,char attrName[ATTR_SIZE],IndexId *searchIndex)
{
    // relId bounds check
    if (relId < 0 || relId >= MAX_OPEN) {
        return E_OUTOFBOUND;
    }

    // relation not open (no entry in cache)
    if (attrCache[relId] == NULL) {
        return E_RELNOTOPEN;
    }

    // traverse all attributes (linked list)
    AttrCacheEntry *curr = attrCache[relId];

    while (curr != NULL)
    {
        if (strcmp(curr->attrCatEntry.attrName, attrName) == 0)
        {
            // copy searchIndex
            *searchIndex = curr->searchIndex;
            return SUCCESS;
        }

        curr = curr->next;
    }

    return E_ATTRNOTEXIST;
}




int AttrCacheTable::getSearchIndex(int relId,int attrOffset,IndexId *searchIndex)
{
    // relId bounds check
    if (relId < 0 || relId >= MAX_OPEN) {
        return E_OUTOFBOUND;
    }

    // relation not open
    if (attrCache[relId] == NULL) {
        return E_RELNOTOPEN;
    }

    // traverse linked list
    AttrCacheEntry *curr = attrCache[relId];

    while (curr != NULL)
    {
        if (curr->attrCatEntry.offset == attrOffset)
        {
            // copy searchIndex
            *searchIndex = curr->searchIndex;
            return SUCCESS;
        }

        curr = curr->next;
    }

    return E_ATTRNOTEXIST;
}



int AttrCacheTable::setSearchIndex(int relId,char attrName[ATTR_SIZE],IndexId *searchIndex)
{
    // relId bounds check
    if (relId < 0 || relId >= MAX_OPEN) {
        return E_OUTOFBOUND;
    }

    // relation not open
    if (attrCache[relId] == NULL) {
        return E_RELNOTOPEN;
    }

    // traverse linked list
    AttrCacheEntry *curr = attrCache[relId];

    while (curr != NULL)
    {
        if (strcmp(curr->attrCatEntry.attrName, attrName) == 0)
        {
            // copy input searchIndex into cache
            curr->searchIndex = *searchIndex;
            return SUCCESS;
        }

        curr = curr->next;
    }

    return E_ATTRNOTEXIST;
}



int AttrCacheTable::setSearchIndex(int relId,int attrOffset,IndexId *searchIndex)
{
    // relId bounds check
    if (relId < 0 || relId >= MAX_OPEN) {
        return E_OUTOFBOUND;
    }

    // relation not open
    if (attrCache[relId] == NULL) {
        return E_RELNOTOPEN;
    }

    // traverse linked list
    AttrCacheEntry *curr = attrCache[relId];

    while (curr != NULL)
    {
        if (curr->attrCatEntry.offset == attrOffset)
        {
            // copy input searchIndex into cache
            curr->searchIndex = *searchIndex;
            return SUCCESS;
        }

        curr = curr->next;
    }

    return E_ATTRNOTEXIST;
}




int AttrCacheTable::resetSearchIndex(int relId,char attrName[ATTR_SIZE])
{
    // declare IndexId with {-1, -1}
    IndexId idx;
    idx.block = -1;
    idx.index = -1;

    // call setSearchIndex and return its value
    return AttrCacheTable::setSearchIndex(relId, attrName, &idx);
}



int AttrCacheTable::resetSearchIndex(int relId,int attrOffset)
{
    // declare IndexId with {-1, -1}
    IndexId idx;
    idx.block = -1;
    idx.index = -1;

    // call setSearchIndex and return its value
    return AttrCacheTable::setSearchIndex(relId, attrOffset, &idx);
}


int AttrCacheTable::setAttrCatEntry(int relId, char attrName[ATTR_SIZE], AttrCatEntry *attrCatBuf)
{
    if (relId < 0 || relId >= MAX_OPEN)
        return E_OUTOFBOUND;

    if (attrCache[relId] == nullptr)
        return E_RELNOTOPEN;

    for (AttrCacheEntry *entry = attrCache[relId]; entry != nullptr; entry = entry->next)
    {
        if (strcmp(attrName, entry->attrCatEntry.attrName) == 0)
        {
            entry->attrCatEntry = *attrCatBuf;
            entry->dirty = true;
            return SUCCESS;
        }
    }

    return E_ATTRNOTEXIST;
}

int AttrCacheTable::setAttrCatEntry(int relId, int attrOffset, AttrCatEntry *attrCatBuf)
{
    if (relId < 0 || relId >= MAX_OPEN)
        return E_OUTOFBOUND;

    if (attrCache[relId] == nullptr)
        return E_RELNOTOPEN;

    for (AttrCacheEntry *entry = attrCache[relId]; entry != nullptr; entry = entry->next)
    {
        if (entry->attrCatEntry.offset == attrOffset)
        {
            entry->attrCatEntry = *attrCatBuf;
            entry->dirty = true;
            return SUCCESS;
        }
    }

    return E_ATTRNOTEXIST;
}




void AttrCacheTable::attrCatEntryToRecord(AttrCatEntry *attrCatEntry, union Attribute record[ATTRCAT_NO_ATTRS])
{
    strcpy(record[ATTRCAT_REL_NAME_INDEX].sVal, attrCatEntry->relName);
    strcpy(record[ATTRCAT_ATTR_NAME_INDEX].sVal, attrCatEntry->attrName);
    record[ATTRCAT_ATTR_TYPE_INDEX].nVal = (double)attrCatEntry->attrType;
    record[ATTRCAT_PRIMARY_FLAG_INDEX].nVal = (double)attrCatEntry->primaryFlag;
    record[ATTRCAT_ROOT_BLOCK_INDEX].nVal = (double)attrCatEntry->rootBlock;
    record[ATTRCAT_OFFSET_INDEX].nVal = (double)attrCatEntry->offset;
}