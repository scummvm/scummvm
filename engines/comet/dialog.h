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

#ifndef COMET_DIALOG_H
#define COMET_DIALOG_H

#include "common/scummsys.h"
#include "common/util.h"
#include "common/array.h"

#include "comet/comet.h"

namespace Comet {

struct DialogItem {
	int16 index;
	char *text;
	byte *scriptIp;
};

class Dialog {
public:

	Dialog(CometEngine *vm);
    ~Dialog();

    void run(Script *script);
    void stop();
    void update();
	bool isRunning() const { return _dialogRunning; }
	byte *getChoiceScriptIp();
	
protected:

    CometEngine *_vm;

	int _dialogSelectedItemIndex, _dialogSelectedItemIndex2;
	int _dialogTextSubIndex, _dialogTextX, _dialogTextY;
	byte _dialogTextColor;
	int _dialogTextColorInc;
	bool _dialogRunning;
	Common::Array<DialogItem> _dialogItems;
	Common::Array<RectItem> _dialogRects;

	void drawTextBubbles();
	
};

}

#endif
