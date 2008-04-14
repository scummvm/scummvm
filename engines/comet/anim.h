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

#ifndef COMET_ANIM_H
#define COMET_ANIM_H

#include "common/scummsys.h"
#include "common/util.h"
#include "common/endian.h"

#include "comet/comet.h"

namespace Comet {

class Anim {

public:
    Anim(CometEngine *vm);
    ~Anim();
    
    void load(const char *pakFilename, int fileIndex);

    byte *getSection(int section);
    byte *getSubSection(int section, int subSection);
    int getFrameWidth(uint16 index);
    int getFrameHeight(uint16 index);
    void drawFrame(uint16 index, int x, int y, byte *destBuffer);
	void unpackRle(int x, int y, byte *rleData, byte *destBuffer);
    void runSeq1(uint16 index, int x, int y);

        byte *_animData;

private:
    CometEngine *_vm;
    void decompressLine(byte *&sourceBuf, byte *destBuf);
    void skipLine(byte *&sourceBuf);
};

} // End of namespace Comet

#endif
