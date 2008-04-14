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

#ifndef _PAK_
#define _PAK_

#include "common/scummsys.h"
#include "common/util.h"
#include "common/endian.h"
#include "common/file.h"
#include "comet/pak.h"
#include "comet/unpack.h"

struct pakInfoStruct // warning: allignement unsafe
{
  uint32 discSize;
  uint32 uncompressedSize;
  uint8 compressionFlag;
  uint8 info5;
  uint16 offset;
};

uint8 *loadFromPak(const char *name, int index);
int loadPakToPtr(const char *name, int index, uint8 *ptr);
int getPakSize(const char *name, int index);
unsigned int PAK_getNumFiles(const char *name);

#endif
