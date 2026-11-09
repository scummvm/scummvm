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


#ifndef SNATCHER_INPUT_H
#define SNATCHER_INPUT_H

#include "common/scummsys.h"
#include "snatcher/state.h"


namespace Common {
class SeekableReadStream;
class SeekableWriteStream;
class EventManager;
}

namespace Snatcher {

class GraphicsEngine;
class InputHandler {
public:
	InputHandler(Common::EventManager *eventManager, GraphicsEngine *gfx) : _evt(eventManager), _gfx(gfx) {}
	~InputHandler() {}

	void handleEvents(GameState &state);

	void saveState(Common::SeekableWriteStream *out) const;
	void loadState(Common::SeekableReadStream *in);

	void enableLightGun(bool enable);
	const Common::Point &getLightGunLastRealPos() const { return _realLightGunPos; }
	
private:
	uint16 _lastKeys = 0;
	uint16 _releaseKeys = 0;
	Common::Point _realLightGunPos;
	bool _keyRepeat = false;
	bool _enableLightGun = false;

	GraphicsEngine *_gfx = nullptr;
	Common::EventManager *_evt = nullptr;
};

} // End of namespace Snatcher

#endif // SNATCHER_INPUT_H
