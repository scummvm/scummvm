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

#ifndef COMET_FONT_H
#define COMET_FONT_H

#include "common/scummsys.h"
#include "common/util.h"

namespace Comet {

class Font {

public:

    Font();
    ~Font();
    
    void load(const char *pakFilename, int fileIndex);
    void setColor(byte color);
    void drawText(int x, int y, byte *destBuffer, char *text);
    void drawTextOutlined(int x, int y, byte *destBuffer, char *text, byte color2, byte color);
    //void drawTextColor(int x, int y, char *text, byte *destBuffer, uint8 color);
    int getTextWidth(char *text);

private:
	byte *_fontData;
    byte *_charData;
    byte *_charInfo;
    byte _color;
    int _charHeight, _bytesPerLine;
};

}

#endif
