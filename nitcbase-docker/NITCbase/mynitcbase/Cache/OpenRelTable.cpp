#include "OpenRelTable.h"

#include "../Disk_Class/Disk.h"
#include "../define/constants.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

/*OpenRelTable::OpenRelTable() {

  
  for (int i = 0; i < MAX_OPEN; ++i) {
    RelCacheTable::relCache[i] = nullptr;
    AttrCacheTable::attrCache[i] = nullptr;
  }

  
  RecBuffer relCatBlock(RELCAT_BLOCK);
  Attribute relCatRecord[RELCAT_NO_ATTRS];

  relCatBlock.getRecord(relCatRecord, RELCAT_SLOTNUM_FOR_RELCAT);

  RelCacheEntry *relCatEntry =
      (RelCacheEntry*) malloc(sizeof(RelCacheEntry));

  RelCacheTable::recordToRelCatEntry(
      relCatRecord, &relCatEntry->relCatEntry);

  relCatEntry->recId.block = RELCAT_BLOCK;
  relCatEntry->recId.slot  = RELCAT_SLOTNUM_FOR_RELCAT;
  relCatEntry->dirty = false;

  RelCacheTable::relCache[RELCAT_RELID] = relCatEntry;

  
  relCatBlock.getRecord(relCatRecord, RELCAT_SLOTNUM_FOR_ATTRCAT);

  RelCacheEntry *attrCatEntry =
      (RelCacheEntry*) malloc(sizeof(RelCacheEntry));

  RelCacheTable::recordToRelCatEntry(
      relCatRecord, &attrCatEntry->relCatEntry);

  attrCatEntry->recId.block = RELCAT_BLOCK;
  attrCatEntry->recId.slot  = RELCAT_SLOTNUM_FOR_ATTRCAT;
  attrCatEntry->dirty = false;

  RelCacheTable::relCache[ATTRCAT_RELID] = attrCatEntry;

  
  int studentsRelId = -1;
  for (int i = 0; i < MAX_OPEN; i++) {
    if (RelCacheTable::relCache[i] == nullptr) {
      studentsRelId = i;
      break;
    }
  }

  if (studentsRelId == -1)
    return; // cache full (should never happen here)

  
  RecBuffer relCatBlock2(RELCAT_BLOCK);
  Attribute relCatRecord2[RELCAT_NO_ATTRS];

  for (int slot = 0; slot < SLOTMAP_SIZE_RELCAT_ATTRCAT; slot++) {

    if (relCatBlock2.getRecord(relCatRecord2, slot) != SUCCESS)
      continue;

    if (strcmp(relCatRecord2[RELCAT_REL_NAME_INDEX].sVal, "Students") == 0) {

      RelCacheEntry *studentsEntry =
          (RelCacheEntry*) malloc(sizeof(RelCacheEntry));

      RelCacheTable::recordToRelCatEntry(
          relCatRecord2, &studentsEntry->relCatEntry);

      studentsEntry->recId.block = RELCAT_BLOCK;
      studentsEntry->recId.slot  = slot;
      studentsEntry->dirty = false;

      RelCacheTable::relCache[studentsRelId] = studentsEntry;
      break;
    }
  }

  
  RecBuffer attrCatBlock(ATTRCAT_BLOCK);
  Attribute attrCatRecord[ATTRCAT_NO_ATTRS];

  AttrCacheEntry *head = nullptr, *prev = nullptr;

  for (int i = 0; i <= 5; i++) {
    attrCatBlock.getRecord(attrCatRecord, i);

    AttrCacheEntry *node =
        (AttrCacheEntry*) malloc(sizeof(AttrCacheEntry));

    AttrCacheTable::recordToAttrCatEntry(
        attrCatRecord, &node->attrCatEntry);

    node->recId.block = ATTRCAT_BLOCK;
    node->recId.slot  = i;
    node->next = nullptr;

    if (!head) head = node;
    else prev->next = node;
    prev = node;
  }

  AttrCacheTable::attrCache[RELCAT_RELID] = head;

  
  head = prev = nullptr;

  for (int i = 6; i <= 11; i++) {
    attrCatBlock.getRecord(attrCatRecord, i);

    AttrCacheEntry *node =
        (AttrCacheEntry*) malloc(sizeof(AttrCacheEntry));

    AttrCacheTable::recordToAttrCatEntry(
        attrCatRecord, &node->attrCatEntry);

    node->recId.block = ATTRCAT_BLOCK;
    node->recId.slot  = i;
    node->next = nullptr;

    if (!head) head = node;
    else prev->next = node;
    prev = node;
  }

  AttrCacheTable::attrCache[ATTRCAT_RELID] = head;

  
  head = prev = nullptr;

  for (int slot = 0; slot < SLOTMAP_SIZE_RELCAT_ATTRCAT; slot++) {

    if (attrCatBlock.getRecord(attrCatRecord, slot) != SUCCESS)
      continue;

    if (strcmp(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal, "Students") == 0) {

      AttrCacheEntry *node =
          (AttrCacheEntry*) malloc(sizeof(AttrCacheEntry));

      AttrCacheTable::recordToAttrCatEntry(
          attrCatRecord, &node->attrCatEntry);

      node->recId.block = ATTRCAT_BLOCK;
      node->recId.slot  = slot;
      node->next = nullptr;

      if (!head) head = node;
      else prev->next = node;
      prev = node;
    }
  }

  AttrCacheTable::attrCache[studentsRelId] = head;
}*/


/*int OpenRelTable::getRelId(char relName[ATTR_SIZE]) {

  for (int i = 0; i < MAX_OPEN; i++) {
    if (RelCacheTable::relCache[i] &&
        strcmp(RelCacheTable::relCache[i]->relCatEntry.relName, relName) == 0)
      return i;
  }

  return E_RELNOTOPEN;
}

int OpenRelTable::openRel(char relName[ATTR_SIZE]) {

  int relId = getRelId(relName);
  if (relId >= 0)
    return SUCCESS;

  for (relId = 0; relId < MAX_OPEN; relId++)
    if (RelCacheTable::relCache[relId] == nullptr)
      break;

  if (relId == MAX_OPEN)
    return E_CACHEFULL;

  RecBuffer relCatBlock(RELCAT_BLOCK);
  Attribute relCatRecord[RELCAT_NO_ATTRS];

  int slotFound = -1;

  for (int slot = 0; slot < SLOTMAP_SIZE_RELCAT_ATTRCAT; slot++) {
    if (relCatBlock.getRecord(relCatRecord, slot) == SUCCESS &&
        strcmp(relCatRecord[RELCAT_REL_NAME_INDEX].sVal, relName) == 0) {
      slotFound = slot;
      break;
    }
  }

  if (slotFound == -1)
    return E_RELNOTEXIST;

  RelCacheEntry *entry =
      (RelCacheEntry*) malloc(sizeof(RelCacheEntry));

  RelCacheTable::recordToRelCatEntry(
      relCatRecord, &entry->relCatEntry);

  entry->recId.block = RELCAT_BLOCK;
  entry->recId.slot  = slotFound;
  entry->dirty = false;

  RelCacheTable::relCache[relId] = entry;

  return SUCCESS;
}*/





OpenRelTableMetaInfo OpenRelTable::tableMetaInfo[MAX_OPEN];

OpenRelTable::OpenRelTable() {

  for (int i = 0; i < MAX_OPEN; i++) {
    RelCacheTable::relCache[i] = nullptr;
    AttrCacheTable::attrCache[i] = nullptr;
    tableMetaInfo[i].free = true;
  }

  

  /************ RELATION CATALOG ************/
  RecBuffer relCatBlock(RELCAT_BLOCK);
  Attribute relCatRecord[RELCAT_NO_ATTRS];

  relCatBlock.getRecord(relCatRecord, RELCAT_SLOTNUM_FOR_RELCAT);

  RelCacheEntry *relCatEntry =
      (RelCacheEntry*) malloc(sizeof(RelCacheEntry));

  RelCacheTable::recordToRelCatEntry(
      relCatRecord, &relCatEntry->relCatEntry);

  relCatEntry->recId.block = RELCAT_BLOCK;
  relCatEntry->recId.slot  = RELCAT_SLOTNUM_FOR_RELCAT;
  relCatEntry->dirty = false;

  RelCacheTable::relCache[RELCAT_RELID] = relCatEntry;

  /************ ATTRIBUTE CATALOG ************/
  relCatBlock.getRecord(relCatRecord, RELCAT_SLOTNUM_FOR_ATTRCAT);

  RelCacheEntry *attrCatEntry =
      (RelCacheEntry*) malloc(sizeof(RelCacheEntry));

  RelCacheTable::recordToRelCatEntry(
      relCatRecord, &attrCatEntry->relCatEntry);

  attrCatEntry->recId.block = RELCAT_BLOCK;
  attrCatEntry->recId.slot  = RELCAT_SLOTNUM_FOR_ATTRCAT;
  attrCatEntry->dirty = false;

  RelCacheTable::relCache[ATTRCAT_RELID] = attrCatEntry;




  // load the relation and attribute catalog into the attribute cache (we did this already)


  RecBuffer attrCatBlock(ATTRCAT_BLOCK);
  Attribute attrCatRecord[ATTRCAT_NO_ATTRS];

  AttrCacheEntry *head = nullptr, *prev = nullptr;

  for (int i = 0; i <= 5; i++) {
    attrCatBlock.getRecord(attrCatRecord, i);

    AttrCacheEntry *node =
        (AttrCacheEntry*) malloc(sizeof(AttrCacheEntry));

    AttrCacheTable::recordToAttrCatEntry(
        attrCatRecord, &node->attrCatEntry);

    node->recId.block = ATTRCAT_BLOCK;
    node->recId.slot  = i;
    node->next = nullptr;

    if (!head) head = node;
    else prev->next = node;
    prev = node;
  }

  AttrCacheTable::attrCache[RELCAT_RELID] = head;

  /************ ATTRIBUTE CACHE: ATTRCAT ************/
  head = prev = nullptr;

  for (int i = 6; i <= 11; i++) {
    attrCatBlock.getRecord(attrCatRecord, i);

    AttrCacheEntry *node =
        (AttrCacheEntry*) malloc(sizeof(AttrCacheEntry));

    AttrCacheTable::recordToAttrCatEntry(
        attrCatRecord, &node->attrCatEntry);

    node->recId.block = ATTRCAT_BLOCK;
    node->recId.slot  = i;
    node->next = nullptr;

    if (!head) head = node;
    else prev->next = node;
    prev = node;
  }

  AttrCacheTable::attrCache[ATTRCAT_RELID] = head;

  /************ Setting up tableMetaInfo entries ************/

  tableMetaInfo[RELCAT_RELID].free = false;
  strcpy(tableMetaInfo[RELCAT_RELID].relName, RELCAT_RELNAME);

  tableMetaInfo[ATTRCAT_RELID].free = false;
  strcpy(tableMetaInfo[ATTRCAT_RELID].relName, ATTRCAT_RELNAME);
}



int OpenRelTable::getRelId(char relName[ATTR_SIZE]) {

  /* traverse through the tableMetaInfo array,
     find the entry in the Open Relation Table corresponding to relName. */

  for (int i = 0; i < MAX_OPEN; i++) {
    if (!tableMetaInfo[i].free &&
        strcmp((char*)relName, tableMetaInfo[i].relName) == 0) {
      return i;
    }
  }

  // relation does not have an entry in the Open Relation Table
  return E_RELNOTOPEN;
}



int OpenRelTable::getFreeOpenRelTableEntry() {

  /* traverse through the tableMetaInfo array,
     find a free entry in the Open Relation Table. */

  for (int i = 0; i < MAX_OPEN; i++) {
    if (tableMetaInfo[i].free) {
      return i;
    }
  }

  // no free entry found
  return E_CACHEFULL;
}




int OpenRelTable::openRel(char relName[ATTR_SIZE]) {

    int relId=getRelId(relName);
    if(relId>=0){
        return relId;
    }

    relId = OpenRelTable:: getFreeOpenRelTableEntry();
    if (relId == E_CACHEFULL)
        return E_CACHEFULL;

    Attribute record;
    strcpy(record.sVal, relName);
	RelCacheTable::resetSearchIndex(RELCAT_RELID);

  	RecId relcatRecId = BlockAccess::linearSearch(RELCAT_RELID, RELCAT_ATTR_RELNAME, record, EQ);

	if (relcatRecId.block==-1 and relcatRecId.slot==-1) {
		//! the relation is not found in the Relation Catalog
		return E_RELNOTEXIST;
	}

	// TODO: read the record entry corresponding to relcatRecId and create a relCacheEntry
	// TODO: on it using RecBuffer::getRecord() and RelCacheTable::recordToRelCatEntry().
	RecBuffer relBuffer (relcatRecId.block);
	Attribute relRecord [RELCAT_NO_ATTRS];
	RelCacheEntry *relCacheBuffer = nullptr;

	relBuffer.getRecord(relRecord, relcatRecId.slot);

	//* NOTE: make sure to allocate memory for the RelCacheEntry using malloc()
	relCacheBuffer = (RelCacheEntry*) malloc (sizeof(RelCacheEntry));
	RelCacheTable::recordToRelCatEntry(relRecord, &(relCacheBuffer->relCatEntry));

	// update the recId field of this Relation Cache entry to relcatRecId.
	relCacheBuffer->recId.block = relcatRecId.block;
	relCacheBuffer->recId.slot = relcatRecId.slot;
	
	// use the Relation Cache entry to set the relId-th entry of the RelCacheTable.
	RelCacheTable::relCache[relId] = relCacheBuffer;
    Attribute attrCatRecord[ATTRCAT_NO_ATTRS];

	// let listHead be used to hold the head of the linked list of attrCache entries.
	AttrCacheEntry  *head = nullptr;
    AttrCacheEntry *prev=nullptr;

	int numattributes = RelCacheTable::relCache[relId]->relCatEntry.numAttrs;

	RelCacheTable::resetSearchIndex(ATTRCAT_RELID);
	// while (numberOfAttributes--)
	for (int attr = 0; attr < numattributes; attr++)
	{
        AttrCacheEntry*Entry=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
		// AttrCacheTable::resetSearchIndex(relId, attr);
		RecId attrcatRecId = BlockAccess::linearSearch(ATTRCAT_RELID, RELCAT_ATTR_RELNAME, record, EQ);

		RecBuffer attrCatBlock(attrcatRecId.block);
		attrCatBlock.getRecord(attrCatRecord, attrcatRecId.slot);

		AttrCacheTable::recordToAttrCatEntry(
			attrCatRecord,
			&(Entry->attrCatEntry)
		);

		Entry->recId.block = attrcatRecId.block;
		Entry->recId.slot = attrcatRecId.slot;
        Entry->next=nullptr;
        if (!head) {
        head = Entry;  // first node becomes head
    } else {
        prev->next = Entry;  // link previous node to current
    }

    prev = Entry;
	}

	// set the relIdth entry of the AttrCacheTable to listHead.
	AttrCacheTable::attrCache[relId] = head;

  	/** Setting up metadata in the Open Relation Table for the relation****/

	// update the relIdth entry of the tableMetaInfo with free as false and
	// relName as the input.
	tableMetaInfo[relId].free = false;
	strcpy(tableMetaInfo[relId].relName, relName);

  	return relId;
}

int OpenRelTable::closeRel(int relId)
{
    if (relId == RELCAT_RELID || relId == ATTRCAT_RELID)
        return E_NOTPERMITTED;

    if (relId < 0 || relId >= MAX_OPEN)
        return E_OUTOFBOUND;

    if (tableMetaInfo[relId].free == true)
        return E_RELNOTOPEN;

    if (RelCacheTable::relCache[relId]->dirty == true)
    {
        Attribute record[RELCAT_NO_ATTRS];
        RelCatEntry relCatEntry;
        RelCacheTable::getRelCatEntry(relId, &relCatEntry);
        RelCacheTable::relCatEntryToRecord(&relCatEntry, record);
        RecId recId = RelCacheTable::relCache[relId]->recId;

        RecBuffer relCatBlock(recId.block);
        relCatBlock.setRecord(record, recId.slot);
    }
    free(RelCacheTable::relCache[relId]);
    RelCacheTable::relCache[relId] = nullptr;

    AttrCacheEntry *listHead = AttrCacheTable::attrCache[relId];
    while (listHead != nullptr)
    {
        if (listHead->dirty == true)
        {
            Attribute record[ATTRCAT_NO_ATTRS];
            AttrCacheTable::attrCatEntryToRecord(&(listHead->attrCatEntry), record);
            RecId recId = listHead->recId;

            RecBuffer attrCatBlock(recId.block);
            attrCatBlock.setRecord(record, recId.slot);
        }
        AttrCacheEntry *entry = listHead;
        listHead = listHead->next;
        free(entry);
    }
    AttrCacheTable::attrCache[relId] = nullptr;

    tableMetaInfo[relId].free = true;

    return SUCCESS;
}


OpenRelTable::~OpenRelTable() {

    // Close all open relations except catalog relations
  for(int i = 2; i < MAX_OPEN; i++) {
      if(!tableMetaInfo[i].free) {
          OpenRelTable::closeRel(i);
      }
  }

  /**** Closing the catalog relations in the relation cache ****/

  /* -------- Attribute Catalog -------- */

  if(RelCacheTable::relCache[ATTRCAT_RELID]->dirty) {

    union Attribute record[RELCAT_NO_ATTRS];

    RelCacheTable::relCatEntryToRecord(
        &(RelCacheTable::relCache[ATTRCAT_RELID]->relCatEntry),
        record
    );

    RecId recId = RelCacheTable::relCache[ATTRCAT_RELID]->recId;

    RecBuffer relCatBlock(recId.block);
    relCatBlock.setRecord(record, recId.slot);
  }

  // free relation cache entry
  free(RelCacheTable::relCache[ATTRCAT_RELID]);
  RelCacheTable::relCache[ATTRCAT_RELID] = nullptr;



  /* -------- Relation Catalog -------- */

  if(RelCacheTable::relCache[RELCAT_RELID]->dirty) {

    union Attribute record[RELCAT_NO_ATTRS];

    RelCacheTable::relCatEntryToRecord(
        &(RelCacheTable::relCache[RELCAT_RELID]->relCatEntry),
        record
    );

    RecId recId = RelCacheTable::relCache[RELCAT_RELID]->recId;

    RecBuffer relCatBlock(recId.block);
    relCatBlock.setRecord(record, recId.slot);
  }

  // free relation cache entry
  free(RelCacheTable::relCache[RELCAT_RELID]);
  RelCacheTable::relCache[RELCAT_RELID] = nullptr;


  // free attribute cache entries
  // Relation Catalog attributes
  AttrCacheEntry *curr = AttrCacheTable::attrCache[RELCAT_RELID];
  while (curr != nullptr) {
      AttrCacheEntry *next = curr->next;
      free(curr);
      curr = next;
  }
  AttrCacheTable::attrCache[RELCAT_RELID] = nullptr;


  // Attribute Catalog attributes
  curr = AttrCacheTable::attrCache[ATTRCAT_RELID];
  while (curr != nullptr) {
      AttrCacheEntry *next = curr->next;
      free(curr);
      curr = next;
  }
  AttrCacheTable::attrCache[ATTRCAT_RELID] = nullptr;
}