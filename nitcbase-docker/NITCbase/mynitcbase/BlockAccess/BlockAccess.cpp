#include "BlockAccess.h"
#include <cstdlib>
#include <cstring>

RecId BlockAccess::linearSearch(int relId, char attrName[ATTR_SIZE], union Attribute attrVal, int op) {
    
    RecId prevRecId;

    // get previous search index
    int ret = RelCacheTable::getSearchIndex(relId, &prevRecId);
    if (ret != SUCCESS) {
        return RecId{-1, -1};
    }

    int block, slot;


    // if the current search index record is invalid(i.e. both block and slot = -1)
    if (prevRecId.block == -1 && prevRecId.slot == -1)
    {
        RelCatEntry relCatEntry;
        ret = RelCacheTable::getRelCatEntry(relId, &relCatEntry);
        if (ret != SUCCESS) {
            return RecId{-1, -1};
        }

        block = relCatEntry.firstBlk;
        slot = 0;
    }
    else
    {
        block = prevRecId.block;
        slot  = prevRecId.slot + 1;
    }

    /* The following code searches for the next record in the relation
       that satisfies the given condition
       We start from the record id (block, slot) and iterate over the remaining
       records of the relation
    */
    while (block != -1)
    {
        RecBuffer recBuf(block);

        // get header
        HeadInfo head;
        recBuf.getHeader(&head);

        // get slot map
        unsigned char slotMap[head.numSlots];
        recBuf.getSlotMap(slotMap);

        if (slot >= head.numSlots) {
            block = head.rblock;   // move to next block
            slot = 0;
            continue;
        }

        // if slot is free skip the loop
        // (i.e. check if slot'th entry in slot map of block contains SLOT_UNOCCUPIED)
        if (slotMap[slot] == SLOT_UNOCCUPIED) {
            slot++;
            continue;
        }

        union Attribute record[head.numAttrs];
        recBuf.getRecord(record, slot);

        // get attribute catalog entry
        AttrCatEntry attrCatEntry;
        ret = AttrCacheTable::getAttrCatEntry(relId, attrName, &attrCatEntry);
        if (ret != SUCCESS) {
            return RecId{-1, -1};
        }

        int cmpVal;  // will store the difference between the attributes
        cmpVal = compareAttrs(record[attrCatEntry.offset],attrVal,attrCatEntry.attrType);

        /* Next task is to check whether this record satisfies the given condition.
           It is determined based on the output of previous comparison and
           the op value received.
           The following code sets the cond variable if the condition is satisfied.
        */
        if (
            (op == NE && cmpVal != 0) ||    // if op is "not equal to"
            (op == LT && cmpVal < 0) ||     // if op is "less than"
            (op == LE && cmpVal <= 0) ||    // if op is "less than or equal to"
            (op == EQ && cmpVal == 0) ||    // if op is "equal to"
            (op == GT && cmpVal > 0) ||     // if op is "greater than"
            (op == GE && cmpVal >= 0)       // if op is "greater than or equal to"
        ) {
           RecId currRecId{block, slot};
            RelCacheTable::setSearchIndex(relId, &currRecId);
            return currRecId;
        }

        slot++;
    }

    // no record in the relation with Id relid satisfies the given condition
    return RecId{-1, -1};
}





int BlockAccess::renameRelation(char oldName[ATTR_SIZE],char newName[ATTR_SIZE]) {

    /* reset the searchIndex of the relation catalog */
    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    Attribute newRelationName;
    strcpy(newRelationName.sVal, newName);

    char relcatAttrName[ATTR_SIZE];
    strcpy(relcatAttrName, RELCAT_ATTR_RELNAME);

    char attrcatAttrName[ATTR_SIZE];
    strcpy(attrcatAttrName, ATTRCAT_ATTR_RELNAME);


    // Check if relation with newName already exists
    RecId RelCatrecId =
        BlockAccess::linearSearch(RELCAT_RELID,relcatAttrName,newRelationName,EQ);

    if (RelCatrecId.block != -1 && RelCatrecId.slot != -1) {
        return E_RELEXIST;
    }

    /* reset the searchIndex of the relation catalog */
    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    Attribute oldRelationName;
    strcpy(oldRelationName.sVal, oldName);

    // Search for old relation name
     RelCatrecId =BlockAccess::linearSearch(RELCAT_RELID,relcatAttrName,oldRelationName,EQ);

    if (RelCatrecId.block == -1 && RelCatrecId.slot == -1) {
        return E_RELNOTEXIST;
    }

    /* Get relation catalog record */
    Attribute relCatRecord[RELCAT_NO_ATTRS];
    RecBuffer relCatBuf(RelCatrecId.block);
    relCatBuf.getRecord(relCatRecord, RelCatrecId.slot);

    /* Update relation name */
    strcpy(relCatRecord[RELCAT_REL_NAME_INDEX].sVal, newName);

    /* Set back the updated record */
    relCatBuf.setRecord(relCatRecord, RelCatrecId.slot);

    /*
      Update all attribute catalog entries corresponding to this relation
    */

    /* reset the searchIndex of the attribute catalog */
    RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

    while (true) {

        RelCatrecId =BlockAccess::linearSearch(ATTRCAT_RELID,attrcatAttrName,oldRelationName,EQ);

        if (RelCatrecId.block == -1 && RelCatrecId.slot == -1) {
            break;
        }

        Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
        RecBuffer attrCatBuf(RelCatrecId.block);
        attrCatBuf.getRecord(attrCatRecord, RelCatrecId.slot);

        // Update relation name in attribute catalog
        strcpy(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal, newName);

        attrCatBuf.setRecord(attrCatRecord, RelCatrecId.slot);
    }

    return SUCCESS;
}




int BlockAccess::renameAttribute(char relName[ATTR_SIZE],char oldName[ATTR_SIZE],char newName[ATTR_SIZE]) {

    /* reset the searchIndex of the relation catalog */
    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    Attribute relNameAttr;
    strcpy(relNameAttr.sVal, relName);

    char relcatAttrName[ATTR_SIZE];
    strcpy(relcatAttrName, RELCAT_ATTR_RELNAME);

    char attrcatAttrName[ATTR_SIZE];
    strcpy(attrcatAttrName, ATTRCAT_ATTR_RELNAME);

    // Search for the relation in relation catalog
    RecId RelCatrecId =
        BlockAccess::linearSearch(RELCAT_RELID,relcatAttrName,relNameAttr,EQ);

    if (RelCatrecId.block == -1 && RelCatrecId.slot == -1) {
        return E_RELNOTEXIST;
    }

    /* reset the searchIndex of the attribute catalog */
    RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

    RecId attrToRenameRecId{-1, -1};
    Attribute attrCatEntryRecord[ATTRCAT_NO_ATTRS];

    while (true) {

        // linear search on attribute catalog for RelName = relNameAttr
        RecId recId =
            BlockAccess::linearSearch(ATTRCAT_RELID,attrcatAttrName,relNameAttr,EQ);

        // no more attributes
        if (recId.block == -1 && recId.slot == -1) {
            break;
        }

        // get the record
        RecBuffer recBuf(recId.block);
        recBuf.getRecord(attrCatEntryRecord, recId.slot);

        // if attribute to rename found
        if (strcmp(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,
                   oldName) == 0) {
            attrToRenameRecId = recId;
            break;
        }

        // if new attribute name already exists
        if (strcmp(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,
                   newName) == 0) {
            return E_ATTREXIST;
        }
    }

    // attribute to rename not found
    if (attrToRenameRecId.block == -1 &&
        attrToRenameRecId.slot == -1) {
        return E_ATTRNOTEXIST;
    }

    // Update the attribute catalog entry
    RecBuffer recBuf(attrToRenameRecId.block);
    Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
    recBuf.getRecord(attrCatRecord, attrToRenameRecId.slot);

    strcpy(attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, newName);

    recBuf.setRecord(attrCatRecord, attrToRenameRecId.slot);

    return SUCCESS;
}





int BlockAccess::insert(int relId, Attribute *record) {

    RelCatEntry relCat;
    RelCacheTable::getRelCatEntry(relId, &relCat);

    int blockNum = relCat.firstBlk;
    int prevBlock = -1;
    RecId rid = {-1, -1};

    // Search for free slot
    while (blockNum != -1) {

        RecBuffer buf(blockNum);
        HeadInfo header;
        buf.getHeader(&header);

        unsigned char slotMap[header.numSlots];
        buf.getSlotMap(slotMap);

        for (int i = 0; i < header.numSlots; i++) {
            if (slotMap[i] == SLOT_UNOCCUPIED) {
                rid.block = blockNum;
                rid.slot = i;
                break;
            }
        }

        if (rid.block != -1) break;

        prevBlock = blockNum;
        blockNum = header.rblock;
    }

    // Allocate new block if needed
    if (rid.block == -1) {

        RecBuffer newBlock;
        int newBlockNum = newBlock.getBlockNum();
        if (newBlockNum == E_DISKFULL)
            return E_DISKFULL;

        HeadInfo header;
        header.blockType = REC;
        header.pblock = -1;
        header.lblock = prevBlock;
        header.rblock = -1;
        header.numEntries = 0;
        header.numSlots = relCat.numSlotsPerBlk;
        header.numAttrs = relCat.numAttrs;

        newBlock.setHeader(&header);

        unsigned char slotMap[header.numSlots];
        for (int i = 0; i < header.numSlots; i++)
            slotMap[i] = SLOT_UNOCCUPIED;

        newBlock.setSlotMap(slotMap);

        if (prevBlock != -1) {
            RecBuffer prev(prevBlock);
            HeadInfo prevHeader;
            prev.getHeader(&prevHeader);
            prevHeader.rblock = newBlockNum;
            prev.setHeader(&prevHeader);
        } else {
            relCat.firstBlk = newBlockNum;
        }

        relCat.lastBlk = newBlockNum;
        RelCacheTable::setRelCatEntry(relId, &relCat);

        rid.block = newBlockNum;
        rid.slot = 0;
    }

    // Insert record
    RecBuffer target(rid.block);
    target.setRecord(record, rid.slot);

    unsigned char slotMap[relCat.numSlotsPerBlk];
    target.getSlotMap(slotMap);
    slotMap[rid.slot] = SLOT_OCCUPIED;
    target.setSlotMap(slotMap);

    HeadInfo header;
    target.getHeader(&header);
    header.numEntries++;
    target.setHeader(&header);

    relCat.numRecs++;
    RelCacheTable::setRelCatEntry(relId, &relCat);

    return SUCCESS;
}


int BlockAccess::search(int relId, Attribute *record, char attrName[ATTR_SIZE], Attribute attrVal, int op) {

    // Declare a variable called recid to store the searched record
    RecId recId;

    /* get the attribute catalog entry from the attribute cache corresponding
    to the relation with Id=relid and with attribute_name=attrName  */
    AttrCatEntry attrEntry;
    int ret = AttrCacheTable::getAttrCatEntry(relId, attrName, &attrEntry);
    // if this call returns an error, return the appropriate error code

    if (ret != SUCCESS)
        return ret;

    int rootBlock = attrEntry.rootBlock;
    // get rootBlock from the attribute catalog entry
    if (rootBlock == -1)
    {
        /* search for the record id (recid) corresponding to the attribute with
           attribute name attrName, with value attrVal and satisfying the
           condition op using linearSearch()
        */

        // Reset relation search index before linear search
        RelCacheTable::resetSearchIndex(relId);

        recId = BlockAccess::linearSearch(relId, attrName, attrVal, op);
    }
    else{
        // (index exists for the attribute)

        /* search for the record id (recid) corresponding to the attribute with
           attribute name attrName, with value attrVal and satisfying the
           condition op using BPlusTree::bPlusSearch()
        */

        recId = BPlusTree::bPlusSearch(relId, attrName, attrVal, op);
    }


    // if there's no record satisfying the given condition (recId = {-1, -1})
    //     return E_NOTFOUND;
    if (recId.block == -1 && recId.slot == -1)
        return E_NOTFOUND;

    /* Copy the record with record id (recId) to the record buffer (record).
       For this, instantiate a RecBuffer class object by passing the recId and
       call the appropriate method to fetch the record
    */
    RecBuffer recBuf(recId.block);
    recBuf.getRecord(record, recId.slot);

    return SUCCESS;
}



int BlockAccess::deleteRelation(char relName[ATTR_SIZE]) {
    
    if(strcmp(relName, RELCAT_RELNAME) == 0 || strcmp(relName, ATTRCAT_RELNAME) == 0)
    return E_NOTPERMITTED;

    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    //Convert relation name to Attribute
    Attribute relNameAttr;
    strcpy(relNameAttr.sVal, relName);

    //  find relation in relation catalog
    //returns the block where relation catalog is stored and the particular slot in which the relation is there
    RecId relRecId = linearSearch(RELCAT_RELID, RELCAT_ATTR_RELNAME, relNameAttr, EQ);

    if(relRecId.block == -1 && relRecId.slot == -1)
    return E_RELNOTEXIST;

    RecBuffer relBuffer(relRecId.block);
    //array to store the record
    Attribute relCatEntryRecord[RELCAT_NO_ATTRS];
    

    relBuffer.getRecord(relCatEntryRecord, relRecId.slot);
    
    int firstBlock = relCatEntryRecord[RELCAT_FIRST_BLOCK_INDEX].nVal;
    int numAttrs   = relCatEntryRecord[RELCAT_LAST_BLOCK_INDEX].nVal;

    /*
     Delete all the record blocks of the relation
    */

    int block = firstBlock;
    //for each record block,get the block header,store the next block and then release
    while(block != -1) {

        BlockBuffer buffer(block);

        HeadInfo header;
        buffer.getHeader(&header);

        int nextBlock = header.rblock;

        buffer.releaseBlock();

        block = nextBlock;
    }
    


    /***
        Deleting attribute catalog entries corresponding the relation and index
        blocks corresponding to the relation with relName on its attributes
    ***/

    
    RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

    int numberOfAttributesDeleted = 0;
    

    while(true) {
        RecId attrCatRecId;

        // search attribute catalog for entries with RelName = relNameAttr
        attrCatRecId = linearSearch(ATTRCAT_RELID, ATTRCAT_ATTR_RELNAME, relNameAttr, EQ);

        // if no more attributes
        if(attrCatRecId.block == -1 && attrCatRecId.slot == -1)
            break;

        numberOfAttributesDeleted++;

        // create RecBuffer for the block
        RecBuffer attrBuffer(attrCatRecId.block);

        // get header
        HeadInfo header;
        attrBuffer.getHeader(&header);

        // get the record
        Attribute attrRecord[ATTRCAT_NO_ATTRS];
        attrBuffer.getRecord(attrRecord, attrCatRecId.slot);

        // get root block (for index)
        int rootBlock = attrRecord[ATTRCAT_ROOT_BLOCK_INDEX].nVal;

        // update slotmap
        unsigned char slotMap[SLOTMAP_SIZE_RELCAT_ATTRCAT];
        attrBuffer.getSlotMap(slotMap);
        //below deletes the attribute record from the attr catalog
        slotMap[attrCatRecId.slot] = SLOT_UNOCCUPIED;

        attrBuffer.setSlotMap(slotMap);

        // decrease number of entries of attr catalog
        header.numEntries--;
        attrBuffer.setHeader(&header);

        // if block becomes empty
        if(header.numEntries == 0) {

            int lblock = header.lblock;
            int rblock = header.rblock;

            // fix left block pointer
            if(lblock != -1) {
                RecBuffer leftBuffer(lblock);

                HeadInfo leftHeader;
                leftBuffer.getHeader(&leftHeader);

                leftHeader.rblock = rblock;

                leftBuffer.setHeader(&leftHeader);
            }

            if(rblock != -1) {
                RecBuffer rightBuffer(rblock);

                HeadInfo rightHeader;
                rightBuffer.getHeader(&rightHeader);

                rightHeader.lblock = lblock;

                rightBuffer.setHeader(&rightHeader);
            }
            else {
                // block being deleted is the last block
                // update last block pointer in relation catalog entry
                relCatEntryRecord[RELCAT_LAST_BLOCK_INDEX].nVal = lblock;
            }

            // release the empty block
            BlockBuffer block(attrCatRecId.block);
            block.releaseBlock();
        }

    
    }

    /*** Delete the entry corresponding to the relation from relation catalog ***/
    /*RecBuffer relBuffer(relRecId.block);*/

    HeadInfo header;

    relBuffer.getHeader(&header);
    //decrease the numof enteries of relation catalog
    header.numEntries--;

    relBuffer.setHeader(&header);

    /* Get the slotmap in relation catalog, update it by marking the slot as
       free(SLOT_UNOCCUPIED) and set it back. */

    unsigned char slotMap[SLOTMAP_SIZE_RELCAT_ATTRCAT];

    relBuffer.getSlotMap(slotMap);
    //mark the slot as free in the slotmap of relation catalog
    slotMap[relRecId.slot] = SLOT_UNOCCUPIED;

    relBuffer.setSlotMap(slotMap);
    //Updating in the relation cache and attribute cache
    /*** Updating the Relation Cache Table ***/
    RelCatEntry relcatEntry;

    RelCacheTable::getRelCatEntry(RELCAT_RELID,&relcatEntry);

    relcatEntry.numRecs--;

    RelCacheTable::setRelCatEntry(RELCAT_RELID,&relcatEntry);

    /** Update attribute catalog entry (number of records in attribute catalog
        is decreased by numberOfAttributesDeleted) **/
    RelCatEntry attrcatEntry;

    RelCacheTable::getRelCatEntry(ATTRCAT_RELID,&attrcatEntry);

    attrcatEntry.numRecs -= numberOfAttributesDeleted;

    RelCacheTable::setRelCatEntry(ATTRCAT_RELID,&attrcatEntry);

    return SUCCESS;
}





/*
NOTE: the caller is expected to allocate space for the argument `record` based
      on the size of the relation. This function will only copy the result of
      the projection onto the array pointed to by the argument.
*/
int BlockAccess::project(int relId, Attribute *record) {
    
    RecId prevRecId;
    /*where the previous call stopped*/
    RelCacheTable::getSearchIndex(relId, &prevRecId);

    int block, slot;

    // declare block and slot which will be used to store the record id of the
    // slot we need to check.
    
    /* if the current search index record is invalid(i.e. = {-1, -1})
       (this only happens when the caller reset the search index)
    */
    if (prevRecId.block == -1 && prevRecId.slot == -1)
    {
        // start from beginning
        RelCatEntry relCatEntry;
        /*catalog entry of the block*/
        RelCacheTable::getRelCatEntry(relId, &relCatEntry);

        block = relCatEntry.firstBlk;
        slot = 0;
    }
    else
    {
        // continue from previous record
        block = prevRecId.block;
        slot = prevRecId.slot + 1;
    }


    // The following code finds the next record of the relation
    /* Start from the record id (block, slot) and iterate over the remaining
       records of the relation */
    while (block != -1)
    {
        RecBuffer recBuf(block);

        // get header
        HeadInfo header;
        recBuf.getHeader(&header);

        // get slot map
        unsigned char slotMap[header.numSlots];
        recBuf.getSlotMap(slotMap);

        if(slot >= header.numSlots)
        {
            // move to next block
            block = header.rblock;
            slot = 0;
        }
        else if (slotMap[slot] == SLOT_UNOCCUPIED)
        { // (i.e slot-th entry in slotMap contains SLOT_UNOCCUPIED)

            // skip free slot
            slot++;
        }
        else {
            // (the next occupied slot / record has been found)
            break;
        }
    }

    if (block == -1){
        // (a record was not found. all records exhausted)
        return E_NOTFOUND;
    }

    // declare nextRecId to store the RecId of the record found
    RecId nextRecId{block, slot};

    RelCacheTable::setSearchIndex(relId, &nextRecId);

    RecBuffer recBuf(block);
    recBuf.getRecord(record, slot);

    return SUCCESS;
}