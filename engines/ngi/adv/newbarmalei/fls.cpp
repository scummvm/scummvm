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

#include "common/file.h"

#include "ngi/ngi.h"

#include "ngi/adv/newbarmalei/fls.h"

namespace NGI {

namespace Newbarmalei {

bool FlsCues::load(Common::SeekableReadStream &stream) {
	return loadFlsCues(stream, _cues);
}

bool FlsCues::loadFile(const Common::String &fileName) {
	Common::File file;

	_cues.clear();

	if (!file.open(Common::Path(fileName)))
		return false;

	return load(file);
}

// Movie_play (4074C0)
void FlsCues::begin() {
	_frame = 0;
	_current = _cues.empty() ? -1 : 0;
	_next = 1;
}

// Movie_onFrame (407830)
bool FlsCues::onFrame(uint16 &message) {
	bool send = false;

	message = 0;

	if (_current >= 0 && _cues[_current]._frame == _frame) {
		if (_cues[_current]._message) {
			message = _cues[_current]._message;
			send = true;
		}

		if (_next < _cues.size()) {
			_current = _next;
			_next++;
		}
	}

	_frame++;

	return send;
}

} // End of namespace Newbarmalei

} // End of namespace NGI
