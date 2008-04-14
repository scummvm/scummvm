/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "comet/pak.h"
#include "common/debug.h"

void readPakInfo(pakInfoStruct* pPakInfo, Common::File &file) {
	memset(pPakInfo, 0, sizeof(pakInfoStruct));
    file.read(&pPakInfo->discSize, 4);
    file.read(&pPakInfo->uncompressedSize, 4);
    file.read(&pPakInfo->compressionFlag, 1);
    file.read(&pPakInfo->info5, 1);
    file.read(&pPakInfo->offset, 2);
    pPakInfo->discSize = READ_LE_UINT32(&pPakInfo->discSize);
    pPakInfo->uncompressedSize = READ_LE_UINT32(&pPakInfo->uncompressedSize);
    pPakInfo->offset = READ_LE_UINT16(&pPakInfo->offset);
}

unsigned int PAK_getNumFiles(const char *name) {

    Common::File file;
    uint32 fileOffset;

    file.open(name);
    if (!file.isOpen())
        return 0;

    file.seek(4);
    file.read(&fileOffset, 4);
    file.close();
    
    return fileOffset / 4 - 2;
}

int loadPakToPtr(const char *name, int index, uint8 *ptr) {
    uint8 *tempData;
    tempData = loadFromPak(name, index);
    memcpy(ptr, tempData, getPakSize(name, index));
    free(tempData);
    return 1;
}

int getPakSize(const char *name, int index) {

    Common::File file;
    uint32 fileOffset;
    uint32 additionalDescriptorSize;
    pakInfoStruct pakInfo;
    uint32 size = 0;

    file.open(name);
  
    if (!file.isOpen())
        return 0;

    file.seek((index + 1) * 4);

    file.read(&fileOffset, 4);
    file.seek(fileOffset);

    file.read(&additionalDescriptorSize, 4);

    readPakInfo(&pakInfo, file);

    file.seek(pakInfo.offset, SEEK_CUR);

    if (pakInfo.compressionFlag == 0) {
        size = pakInfo.discSize;
    } else if (pakInfo.compressionFlag == 1 || pakInfo.compressionFlag == 4) {
        size = pakInfo.uncompressedSize;
    }

    file.close();

    return size;
}

uint8 *loadFromPak(const char *name, int index) {

    char nameBuffer[256];
    Common::File file;
    uint32 fileOffset;
    uint32 additionalDescriptorSize;
    pakInfoStruct pakInfo;
    uint8 *ptr = NULL;

	debug("name = %s; index = %d", name, index);

    file.open(name);
  
    if (!file.isOpen())
        return NULL;

	debug("PAK: index = %d", index);

    file.seek((index + 1) * 4);

    file.read(&fileOffset, 4);

	debug("PAK: offset = %08X", fileOffset);



    file.seek(fileOffset);

    file.read(&additionalDescriptorSize, 4);

    readPakInfo(&pakInfo, file);

    if (pakInfo.offset) {
        file.read(nameBuffer, pakInfo.offset);
        debug("name = %s", nameBuffer);
    } else {
        file.seek(pakInfo.offset, SEEK_CUR);
    }
    
	debug("pakInfo.compressionFlag = %d", pakInfo.compressionFlag);


    switch (pakInfo.compressionFlag) {
    case 0:
        {
            ptr = (uint8*)malloc(pakInfo.discSize);
            file.read(ptr, pakInfo.discSize);
            break;
        }
    case 1:
        {
			debug("pakInfo.uncompressedSize = %d; pakInfo.discSize = %d", pakInfo.uncompressedSize, pakInfo.discSize);

			debug("%08X", pakInfo.uncompressedSize);

            ptr = (uint8*)malloc(pakInfo.uncompressedSize);

            debug("ptr = %p", ptr);

            uint8 *compressedDataPtr = (uint8*)malloc(pakInfo.discSize);
            
            debug("compressedDataPtr = %p", compressedDataPtr);
            
            file.read(compressedDataPtr, pakInfo.discSize);
            memset(ptr, 0, pakInfo.uncompressedSize);
            PAK_explode(compressedDataPtr, ptr, pakInfo.discSize, pakInfo.uncompressedSize, pakInfo.info5);
            free(compressedDataPtr);
            break;
        }
/*
    case 4:
      {
        char * compressedDataPtr = (char *) malloc(pakInfo.discSize);
        fread(compressedDataPtr, pakInfo.discSize, 1, fileHandle);
        ptr = (char *) malloc(pakInfo.uncompressedSize);

        PAK_deflate(compressedDataPtr, ptr, pakInfo.discSize, pakInfo.uncompressedSize);

        free(compressedDataPtr);
        break;
      }
*/
    default:
        debug("PAK: Compression method %d not supported", pakInfo.compressionFlag);

    }
    
    /*
    */
    
    file.close();

    return ptr;
}
