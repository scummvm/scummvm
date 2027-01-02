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

#include "common/system.h"
#include "common/util.h"

#include "gob/draw.h"
#include "gob/gob.h"
#include "gob/util.h"
#include "gob/video.h"

#include "gob/pregob/onceupon/input.h"
#include "gob/pregob/onceupon/onceupon.h"

namespace Gob {

namespace OnceUpon {

bool OnceUpon::endFrame() {
	if (_pendingRestore)
		return false;
	_vm->_draw->blitInvalidated();
	_yield = kInputYield;
	publishPreparedPage();
	const bool waited = waitFrame();
	if (waited && !_pendingRestore)
		_vm->_util->processInput();
	_yield = kNotYielded;
	if (!waited || _pendingRestore)
		return false;
#ifdef USE_TTS
	publishCaptionNarration();
	publishMenuNarration();
	_narration.update(g_system->getMillis());
#endif
	return !_pendingRestore && !_vm->shouldQuit();
}

void OnceUpon::pauseGameplay() {
	const bool paused = _clock.paused();
	_clock.pause();
	if (!paused)
		_menuFrameStart = g_system->getMillis();
}

void OnceUpon::setFrameRate(int16 rate) {
	_vm->_util->setFrameRate(rate);
	restartFrameTimer();
}

void OnceUpon::restartFrameTimer() {
	_frameStart = _clock.now();
	_menuFrameStart = g_system->getMillis();
}

bool OnceUpon::waitFrame() {
	if (_pendingRestore)
		return false;
	// Menus share the pacing order but use wall milliseconds while gameplay is
	// frozen. A nested engine pause cannot shift either scene deadline twice.
	const bool menu = _clock.paused();
	uint32 &started = menu ? _menuFrameStart : _frameStart;
	uint32 current = menu ? g_system->getMillis() : _clock.now();
	const int32 elapsed = current - started;
	if (elapsed > 1000 || elapsed < 0) {
		_vm->_video->retrace();
		if (_pendingRestore)
			return false;
		started = menu ? g_system->getMillis() : _clock.now();
		return true;
	}
	const int32 interval = 1000 / MAX<int16>(1, _vm->_util->getFrameRate());
	int32 remaining = 0;
	do {
		if (remaining > 0) {
			const uint speed = menu ? 1 : _clock.speed();
			g_system->delayMillis(MAX<int32>(1, MIN<int32>(remaining, 10) / speed));
		}
		_vm->_util->processInput();
		if (_pendingRestore)
			return false;
		if (_actionCursorANI && !menu) {
			int16 x = 0, y = 0;
			_vm->_util->getMouseState(&x, &y, nullptr);
			int16 boundedX = x, boundedY = y;
			KeyboardInput::clampActionPointer(boundedX, boundedY);
			if (x != boundedX || y != boundedY) {
				_vm->_util->setMousePos(boundedX, boundedY);
				_vm->_util->processInput();
				if (_pendingRestore)
					return false;
			}
		}
		_vm->_video->retrace();
		if (_pendingRestore)
			return false;
		current = menu ? g_system->getMillis() : _clock.now();
		remaining = interval - (int32)(current - started);
	} while (remaining > 0);
	// Preserve the native no-catch-up policy after a late frame.
	started = current;
	return true;
}

} // End of namespace OnceUpon

} // End of namespace Gob
