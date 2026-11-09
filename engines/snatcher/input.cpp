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

#include "snatcher/input.h"
#include "snatcher/graphics.h"
#include "common/events.h"
#include "common/stream.h"
#include "graphics/cursorman.h"

namespace Snatcher {

struct InputEvent {
	Common::EventType pressType;
	Common::EventType releaseType;
	Common::KeyCode kc;
	uint16 kFlag;
	uint16 internalEvent;
	bool updateCoords;
};

static const InputEvent _defaultKeyEvents[] = {
	// Arrow buttons
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_UP,			0x00, 0x01, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP8,		0x00, 0x01, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_DOWN,		0x00, 0x02, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP2,		0x00, 0x02, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_LEFT,		0x00, 0x04, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP4,		0x00, 0x04, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_RIGHT,		0x00, 0x08, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP6,		0x00, 0x08, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP7,		0x00, 0x05, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP9,		0x00, 0x09, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP3,		0x00, 0x0A, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP1,		0x00, 0x06, false },
	{ Common::EVENT_WHEELUP,		Common::EVENT_INVALID,		Common::KEYCODE_INVALID,	0x00, 0x01, false },
	{ Common::EVENT_WHEELDOWN,		Common::EVENT_INVALID,		Common::KEYCODE_INVALID,	0x00, 0x02, false },

	// A, B, C buttons
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_a,			0x00, 0x10, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_b,			0x00, 0x20, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_c,			0x00, 0x40, false },

	{ Common::EVENT_MBUTTONDOWN,	Common::EVENT_MBUTTONUP,	Common::KEYCODE_INVALID,	0x00, 0x20, false },

	// Start button
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_RETURN,		0x00, 0x80, false },
	{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_SPACE,		0x00, 0x80, false },

	// Lightgun
	{ Common::EVENT_LBUTTONDOWN,	Common::EVENT_LBUTTONUP,	Common::KEYCODE_INVALID,	0x00, 0x100, true },

	// Lightgun Start button
	{ Common::EVENT_RBUTTONDOWN,	Common::EVENT_RBUTTONUP,	Common::KEYCODE_INVALID,	0x00, 0x200, false }
};

static const uint8 _scdKeyConfigs[6][3] = {
	{ 6, 4, 5 }, { 6, 5, 4 }, { 4, 6, 5 },
	{ 4, 5, 6 }, { 5, 4, 6 }, { 5, 6, 4 }
};

void InputHandler::handleEvents(GameState &state) {
	Common::Event evt;
	_lastKeys &= ~_releaseKeys;
	_releaseKeys = 0;
	state.input.singleFrameControllerFlags = state.input.singleFrameControllerFlagsRemapped = 0;

	while (_evt->pollEvent(evt)) {
		for (const InputEvent &k : _defaultKeyEvents) {
			if (evt.type == k.pressType && (k.kc == Common::KEYCODE_INVALID || evt.kbd.keycode == k.kc) && (k.kFlag == 0 || (evt.kbd.flags & k.kFlag))) {
				if (k.kc != Common::KEYCODE_INVALID && k.releaseType != Common::EVENT_INVALID) {
					state.input.sustainedControllerFlags |= k.internalEvent;
					// The A, B and C buttons can be reconfigured in the main menu. This applies the setting.
					for (int f = 0; f < 3; ++f) {
						if (k.internalEvent & ((1 << f) << 4))
							state.input.sustainedControllerFlagsRemapped |= (1 << _scdKeyConfigs[state.conf.controllerSetup][f]);
					}
					state.input.sustainedControllerFlagsRemapped |= (k.internalEvent & ~0x70);
				}

				if (!(_lastKeys & k.internalEvent)) {
					state.input.singleFrameControllerFlags |= k.internalEvent;
					// The A, B and C buttons can be reconfigured in the main menu. This applies the setting.
					for (int f = 0; f < 3; ++f) {
						if (k.internalEvent & ((1 << f) << 4))
							state.input.singleFrameControllerFlagsRemapped |= (1 << _scdKeyConfigs[state.conf.controllerSetup][f]);
					}
					state.input.singleFrameControllerFlagsRemapped |= (k.internalEvent & ~0x70);
					_lastKeys |= k.internalEvent;
					if (_keyRepeat || k.releaseType == Common::EVENT_INVALID)
						_releaseKeys |= k.internalEvent;
					if (k.updateCoords) {
						_realLightGunPos = evt.mouse;
						// Revert aspect ratio correction, if necessary.
						_realLightGunPos.x = (_realLightGunPos.x * _gfx->screenWidth()) / _gfx->realScreenWidth();
						_realLightGunPos.y = (_realLightGunPos.y * _gfx->screenHeight()) / _gfx->realScreenHeight();
						// The lightgun coordinates are supposed to be based on a 256 x 256 system, with 128 being
						// the screen center. I solve this by always adding the diff to the y-bias.
						state.input.lightGunPos.x = CLIP<int>(_realLightGunPos.x - state.conf.lightGunBias.x, 0, 255);
						state.input.lightGunPos.y = CLIP<int>(_realLightGunPos.y - state.conf.lightGunBias.y, 0, 255);
					}
				}

			} else if ((evt.type == k.releaseType) && (k.kc == Common::KEYCODE_INVALID || evt.kbd.keycode == k.kc) && (k.kFlag == 0 || (evt.kbd.flags & k.kFlag))) {
				_lastKeys &= ~k.internalEvent;
				if (k.kc != Common::KEYCODE_INVALID && k.releaseType != Common::EVENT_INVALID) {
					state.input.sustainedControllerFlags &= ~k.internalEvent;
					for (int f = 0; f < 3; ++f) {
						if (k.internalEvent & ((1 << f) << 4))
							state.input.sustainedControllerFlagsRemapped &= ~(1 << _scdKeyConfigs[state.conf.controllerSetup][f]);
					}
					state.input.sustainedControllerFlagsRemapped &= ~(k.internalEvent & ~0x70);
				}
			}
		}
	}

	if (_enableLightGun && state.input.singleFrameControllerFlags & 0x100)
		_gfx->setVar(7, _gfx->getVar(7) | 4);
}

void InputHandler::saveState(Common::SeekableWriteStream *out) const {
	out->writeByte(_keyRepeat);
	out->writeByte(_enableLightGun);
}

void InputHandler::loadState(Common::SeekableReadStream *in) {
	_keyRepeat = in->readByte();
	_enableLightGun = in->readByte();
}

void InputHandler::enableLightGun(bool enable) {
	_enableLightGun = enable;
	_gfx->createMouseCursor();
	CursorMan.showMouse(enable);
}

} // End of namespace Snatcher
