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

#ifndef BOLT_CARNIVAL_CDI_POINTER_H
#define BOLT_CARNIVAL_CDI_POINTER_H

#include "common/scummsys.h"

namespace Bolt {

class CdiPointer {
public:
	enum {
		kPadLeft = 1,
		kPadRight = 2,
		kPadUp = 4,
		kPadDown = 8
	};

	CdiPointer();

	void setHostPointer(int32 x, int32 y);
	void setButtons(uint32 buttons);
	void setPadKey(int32 key, bool down);
	void setPadButton(bool down);
	void setSteeringAllowed(bool allowed);
	void releaseAll();

	uint32 getButtons();
	void getDelta(bool cursorVisible, int32 hotX, int32 hotY, int32 *dx, int32 *dy);

private:
	uint32 _buttons;
	uint32 _latched;
	int32 _hostX;
	int32 _hostY;
	bool _hostValid;
	bool _hostMoved;
	bool _steering;
	bool _steeringAllowed;
	int32 _padKeys;
	bool _padButton;
	bool _padMoved;
	uint32 _padTime;
	int32 _padCarry;
};

} // End of namespace Bolt

#endif // BOLT_CARNIVAL_CDI_POINTER_H
