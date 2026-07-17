#include "Disk_Class/Disk.h"
#include "Buffer/StaticBuffer.h"
#include "FrontendInterface/FrontendInterface.h"
#include "Buffer/BlockBuffer.h"
#include "Cache/AttrCacheTable.h"
#include "Cache/OpenRelTable.h"
#include "Cache/RelCacheTable.h"
#include "define/constants.h"
#include <iostream>
#include <cstdio>
#include <cstring>


int main(int argc, char *argv[]) {
  /*Disk disk_run;
  StaticBuffer buffer;
  RecBuffer relCatBuffer(RELCAT_BLOCK);
  RecBuffer attrCatBuffer(ATTRCAT_BLOCK);

  HeadInfo relCatHeader;
  HeadInfo attrCatHeader;

  // load the headers of both the blocks into relCatHeader and attrCatHeader.
  // (we will implement these functions later)
  relCatBuffer.getHeader(&relCatHeader);
  attrCatBuffer.getHeader(&attrCatHeader);


  int totalRelations = relCatHeader.numEntries;

  for (int i = 0; i < totalRelations; i++) {
    Attribute relCatRecord[RELCAT_NO_ATTRS];
    relCatBuffer.getRecord(relCatRecord, i);

    printf("Relation: %s\n", relCatRecord[RELCAT_REL_NAME_INDEX].sVal);

    int attrBlock = ATTRCAT_BLOCK;
    

    while(attrBlock!=-1){

      RecBuffer attrCatBuffer(attrBlock);
      HeadInfo attrCatHeader;
      attrCatBuffer.getHeader(&attrCatHeader);

      for (int j = 0; j < attrCatHeader.numEntries; j++) {

        Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
        attrCatBuffer.getRecord(attrCatRecord, j);
        const char *RelName = relCatRecord[RELCAT_REL_NAME_INDEX].sVal;

        if (strcmp(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal, RelName) == 0) {
          
          if (strcmp(RelName, "Students") == 0 &&strcmp(attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,"Class") == 0) {

            strcpy(attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,"Batch");
          }
          const char *attrName = attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal;
          const char *attrType = attrCatRecord[ATTRCAT_ATTR_TYPE_INDEX].nVal == NUMBER ? "NUM" : "STR";
          printf("  %s: %s\n",attrName, attrType);
        }
      }
      attrBlock = attrCatHeader.rblock;
    }
    printf("\n");

  }

  
  return 0;*/

  Disk disk_run;
  StaticBuffer buffer;
  
  


  RecBuffer attrCatBlock(ATTRCAT_BLOCK);
  Attribute attrCatRecord[ATTRCAT_NO_ATTRS];

  for (int slot = 0; slot < SLOTMAP_SIZE_RELCAT_ATTRCAT; slot++) {

    if (attrCatBlock.getRecord(attrCatRecord, slot) != SUCCESS)
      continue;

    if (strcmp(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal, "Students") == 0 &&
        strcmp(attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, "Class") == 0) {

      strcpy(attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, "Batch");
      attrCatBlock.setRecord(attrCatRecord, slot);
      break;
    }
  }
  OpenRelTable cache; 

  /*char relName[ATTR_SIZE] = "Students";

  int ret = OpenRelTable::openRel(relName);
  if (ret != SUCCESS) {
      printf("Error opening Students relation\n");
      return 0;
  }

  
  // initializes cache automatically

  // RELCAT_RELID = 0
  // ATTRCAT_RELID = 1
  
  for (int i = 0; i < MAX_OPEN; i++) {

    RelCatEntry relEntry;
    int ret = RelCacheTable::getRelCatEntry(i, &relEntry);

    if (ret != SUCCESS)
        continue;   // relation not open

    printf("Relation: %s\n", relEntry.relName);

    for (int j = 0; j < relEntry.numAttrs; j++) {

        AttrCatEntry attrEntry;
        ret = AttrCacheTable::getAttrCatEntry(i, j, &attrEntry);

        if (ret != SUCCESS)
            continue;

        const char *typeStr =
            (attrEntry.attrType == NUMBER) ? "NUM" : "STR";

        printf("  %s: %s\n", attrEntry.attrName, typeStr);
    }

    printf("\n");
}





  return 0;*/
  
  

  return FrontendInterface::handleFrontend(argc, argv);
}
