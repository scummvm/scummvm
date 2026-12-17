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

#ifndef GOB_PREGOB_ONCEUPON_READING_H
#define GOB_PREGOB_ONCEUPON_READING_H

#include "common/scummsys.h"


#include "gob/util.h"

namespace Gob {

namespace OnceUpon {

// Presses belong to the visible page until its successor is published.
class ReadingPage {
public:
	enum Mode { kPageUnchanged, kNoReading, kReadingSpace, kReadingControls, kReadingAny };

	ReadingPage();
	void reset();
	void prepare(Mode mode) { _prepared = mode; }
	bool hasPrepared() const { return _prepared != kPageUnchanged; }
	void publish();
	void finishReading() { _visible = kNoReading; }
	bool isReading() const { return _visible != kNoReading; }

	void mouseDown(MouseButtons button);
	void keyDown(int16 key);
	void clearPress() { _press = kNoPress; }
	void cancelRightPress() { if (_press == kRightPress) clearPress(); }
	void requestMenu() { _press = kPageMenu; }
	void requestAdvance();
	bool menuRequested() const { return _press == kRightPress || _press == kPageMenu; }
	bool advanceRequested() const { return _press == kAdvancePage; }
	bool takeAdvance();


private:
	enum Press { kNoPress, kAdvancePage, kRightPress, kPageMenu };
	Mode _visible, _prepared;
	Press _press;

};

} // End of namespace OnceUpon

} // End of namespace Gob

#endif // GOB_PREGOB_ONCEUPON_READING_H
