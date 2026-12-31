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

#include "gob/pregob/onceupon/input.h"
#include "gob/pregob/onceupon/reading.h"

#ifdef USE_TTS
#include "gob/pregob/onceupon/tts.h"
#endif

namespace Gob {

namespace OnceUpon {

ReadingPage::ReadingPage() : _visible(kNoReading), _prepared(kPageUnchanged), _press(kNoPress)
#ifdef USE_TTS
	, _captionPending(false)
#endif
{
}

void ReadingPage::reset() {
	_visible = kNoReading;
	_prepared = kPageUnchanged;
	_press = kNoPress;
}

void ReadingPage::publish() {
	_visible = _prepared;
	_prepared = kPageUnchanged;
	if (_press == kAdvancePage)
		_press = kNoPress;
}

void ReadingPage::requestAdvance() {
	if (_press == kNoPress)
		_press = kAdvancePage;
}

void ReadingPage::actions(uint32 presses) {
	if (presses & kActionMenu)
		requestMenu();
	else if ((_visible == kReadingAny && (presses & ~(kActionStop | kActionSkipLevel))) ||
			((_visible == kReadingSpace || _visible == kReadingControls) && (presses & (kActionContinue | kActionCast))) ||
			(_visible == kReadingControls && (presses & kActionConfirm)))
		requestAdvance();
}

void ReadingPage::keyDown(int16 key) {
	if (key == kKeyEscape)
		_press = kPageMenu;
	else if (_visible == kReadingAny)
		requestAdvance();
}

void ReadingPage::mouseDown(MouseButtons button) {
	if (button == kMouseButtonsLeft)
		requestAdvance();
	else if (_press != kPageMenu)
		_press = _press == kRightPress ? kPageMenu : kRightPress;
}

bool ReadingPage::takeAdvance() {
	if (_press != kAdvancePage)
		return false;
	_press = kNoPress;
	return true;
}

#ifdef USE_TTS
void ReadingPage::cancelCaption() {
	_captionWords.clear();
	_captionPending = false;
}

void ReadingPage::publishCaption(OnceUponTTS &narration, uint language, uint32 now) {
	if (!_captionPending)
		return;
	if (!advanceRequested())
		narration.publishPage(_captionWords, language, now);
	cancelCaption();
}
#endif

} // End of namespace OnceUpon

} // End of namespace Gob
