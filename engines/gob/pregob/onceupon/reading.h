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

#ifdef USE_TTS
#include "common/str.h"
#endif

#include "gob/util.h"

namespace Common {
class String;
}

namespace Gob {

namespace OnceUpon {

class OnceUponTTS;

// Presses belong to the visible page until its successor is published.
class ReadingPage {
public:
	enum Mode { kPageUnchanged, kNoReading, kReadingSpace, kReadingControls, kReadingAny, kActionCaption };

	ReadingPage();
	void reset();
	void prepare(Mode mode) { _prepared = mode; }
	bool hasPrepared() const { return _prepared != kPageUnchanged; }
	void publish();
	void finishReading() { _visible = kNoReading; }
	bool isReading() const { return _visible != kNoReading; }
	bool actionCaption() const { return _visible == kActionCaption; }
	bool blocksControls() const { return blocksControls(_visible); }
	bool preparedBlocksControls() const { return blocksControls(_prepared); }

	void mouseDown(MouseButtons button);
	void actions(uint32 presses);
	void keyDown(int16 key);
	void clearPress() { _press = kNoPress; }
	void cancelRightPress() { if (_press == kRightPress) clearPress(); }
	void requestMenu() { _press = kPageMenu; }
	void requestAdvance();
	bool menuRequested() const { return _press == kRightPress || _press == kPageMenu; }
	bool advanceRequested() const { return _press == kAdvancePage; }
	bool takeAdvance();

#ifdef USE_TTS
	Common::String *captionText() { return &_captionWords; }
	void prepareCaption(bool drawn) { _captionPending = drawn; }
	void cancelCaption();
	void publishCaption(OnceUponTTS &narration, uint language, uint32 now);
#else
	Common::String *captionText() { return nullptr; }
	void prepareCaption(bool) {}
#endif

private:
	enum Press { kNoPress, kAdvancePage, kRightPress, kPageMenu };
	Mode _visible, _prepared;
	Press _press;
#ifdef USE_TTS
	Common::String _captionWords;
	bool _captionPending;
#endif

	static bool blocksControls(Mode mode) {
		return mode == kReadingSpace || mode == kReadingControls || mode == kReadingAny;
	}
};

} // End of namespace OnceUpon

} // End of namespace Gob

#endif // GOB_PREGOB_ONCEUPON_READING_H
