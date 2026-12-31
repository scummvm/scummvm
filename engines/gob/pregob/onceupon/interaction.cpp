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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "gob/gob.h"
#include "gob/util.h"
#include "gob/video.h"

#include "gob/pregob/onceupon/onceupon.h"

namespace Gob {

namespace OnceUpon {

void OnceUpon::pauseChanged(bool paused, uint32) {
	if (paused)
		pauseGameplay();
	else
		_clock.resume();
}

bool OnceUpon::handleKeyEvent(const Common::Event &event) {
	return event.type == Common::EVENT_KEYDOWN && event.kbdRepeat && event.kbd.keycode == Common::KEYCODE_ESCAPE;
}

void OnceUpon::handleMouseDown(int16 x, int16 y, MouseButtons buttons) {
	MouseButtons held;
	int16 mouseX, mouseY;
	_vm->_util->getMouseState(&mouseX, &mouseY, &held);
	if ((held & buttons) || _activations.size() >= 16)
		return;
	Activation activation;
	activation.x = x + _vm->_video->_scrollOffsetX - _vm->_video->_screenDeltaX;
	activation.y = y + _vm->_video->_scrollOffsetY - _vm->_video->_screenDeltaY;
	activation.buttons = buttons;
	_activations.push_back(activation);
}

} // End of namespace OnceUpon

} // End of namespace Gob
