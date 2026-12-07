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

#include "common/system.h"
#include "common/util.h"

#include "bolt/carnival/cdi_display.h"
#include "bolt/carnival/cdi_pointer.h"

namespace Bolt {

static const int32 kPadCursorSpeed = 240;
static const int32 kPadSteeringStep = 12;
static const uint32 kPadFirstReadMs = 16;
static const uint32 kPadMaxElapsedMs = 100;

CdiPointer::CdiPointer() {
	_buttons = 0;
	_latched = 0;
	_hostX = 0;
	_hostY = 0;
	_hostValid = false;
	_hostMoved = false;
	_steering = false;
	_steeringAllowed = false;
	_padKeys = 0;
	_padButton = false;
	_padMoved = false;
	_padTime = 0;
	_padCarry = 0;
}

void CdiPointer::setSteeringAllowed(bool allowed) {
	_steeringAllowed = allowed;

	if (!allowed)
		_steering = false;
}

void CdiPointer::setHostPointer(int32 x, int32 y) {
	if (_hostValid && x == _hostX && y == _hostY)
		return;

	_hostX = x;
	_hostY = y;
	_hostValid = true;

	if (_steering && x == CdiCompositor::kScreenWidth / 2 && y == CdiCompositor::kScreenHeight / 2)
		return;

	_hostMoved = true;
}

void CdiPointer::releaseAll() {
	_buttons = 0;
	_latched = 0;
	_padKeys = 0;
	_padButton = false;
	_padMoved = false;
	_padTime = 0;
	_padCarry = 0;
}

void CdiPointer::setButtons(uint32 buttons) {
	_latched |= buttons & ~_buttons;
	_buttons = buttons;
}

void CdiPointer::setPadKey(int32 key, bool down) {
	if (down)
		_padKeys |= key;
	else
		_padKeys &= ~key;
}

void CdiPointer::setPadButton(bool down) {
	if (down && !_padButton)
		_latched |= 1;

	_padButton = down;
}

uint32 CdiPointer::getButtons() {
	uint32 buttons = (_buttons | _latched | (_padButton ? 1 : 0)) & 0xFFFF;

	_latched = 0;

	return buttons;
}

void CdiPointer::getDelta(bool cursorVisible, int32 hotX, int32 hotY, int32 *dx, int32 *dy) {
	int32 centerX = CdiCompositor::kScreenWidth / 2;
	int32 centerY = CdiCompositor::kScreenHeight / 2;
	int32 padX = 0;
	int32 padY = 0;
	int32 steps = 0;
	uint32 now;
	uint32 elapsed;

	*dx = 0;
	*dy = 0;

	if (_padKeys != 0) {
		if (!cursorVisible) {
			steps = kPadSteeringStep;
		} else {
			now = g_system->getMillis();
			elapsed = (_padTime == 0) ? kPadFirstReadMs : MIN<uint32>(now - _padTime, kPadMaxElapsedMs);
			_padTime = now;
			_padCarry += elapsed * kPadCursorSpeed;
			steps = _padCarry / 1000;
			_padCarry %= 1000;
		}

		padX = steps * (((_padKeys & kPadRight) ? 1 : 0) - ((_padKeys & kPadLeft) ? 1 : 0));
		padY = steps * (((_padKeys & kPadDown) ? 1 : 0) - ((_padKeys & kPadUp) ? 1 : 0));
	} else {
		_padTime = 0;
		_padCarry = 0;
	}

	if (!cursorVisible && !_steeringAllowed) {
		_hostMoved = false;
		return;
	}

	if (!cursorVisible) {
		if (!_steering) {
			_steering = true;
			_hostMoved = false;

			if (_hostValid && (_hostX != centerX || _hostY != centerY)) {
				g_system->warpMouse(centerX, centerY);
				_hostX = centerX;
				_hostY = centerY;
			}
		}

		if (_hostMoved) {
			*dx = _hostX - centerX;
			*dy = _hostY - centerY;
			_hostMoved = false;
			g_system->warpMouse(centerX, centerY);
			_hostX = centerX;
			_hostY = centerY;
		}

		*dx += padX;
		*dy += padY;
		return;
	}

	if (_steering) {
		_steering = false;
		_hostMoved = false;
		_padMoved = false;
	}

	if (_hostMoved) {
		_hostMoved = false;
		_padMoved = false;
		*dx = _hostX - hotX;
		*dy = _hostY - hotY;
		return;
	}

	if (_padKeys != 0) {
		_padMoved = true;
		*dx = padX;
		*dy = padY;
		return;
	}

	if (_hostValid && !_padMoved) {
		*dx = _hostX - hotX;
		*dy = _hostY - hotY;
	}
}

} // End of namespace Bolt
