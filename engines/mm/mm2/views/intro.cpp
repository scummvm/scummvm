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
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/intro.h"

namespace MM {
namespace MM2 {
namespace Views {

static const uint32 kLogoMillis = 900;
static const uint32 kTitleStepTicks = (0x46 * 2 + 1) * 5;

static const byte kTitleDrawOrder[] = {
	14, 0, 1, 0, 2, 5, 1, 3, 6, 0, 5, 1, 7, 0, 1, 0, 2, 8, 1, 7, 0,
	3, 1, 0, 9, 1, 7, 0, 2, 1, 0, 3, 10, 1, 11, 0, 7, 1, 0, 2, 12,
	1, 0, 3, 13, 1, 4
};
static const uint16 kTitleX[] = {
	160, 160, 16, 16, 160, 256, 256, 232, 240, 240, 232, 232, 96, 96, 0
};
static const uint16 kTitleY[] = {
	161, 161, 126, 126, 154, 74, 74, 62, 113, 61, 125, 125, 95, 95, 0
};

bool Intro::msgFocus(const Graphics::Views::FocusMessage &msg) {
	_logo.loadFile(g_engine->getImageResourceName("nwcp"));
	_hasMaster = _master.loadFile(g_engine->getImageResourceName("master"));
	_phase = kLogo;
	_skip = false;
	_step = 0;
	_deadline = g_system->getMillis() + kLogoMillis;
	redraw();
	return true;
}

void Intro::draw() {
	const Formats::ImageFrame *frame = _logo.find(0);
	if (frame)
		g_engine->drawSurface(frame->_surface, 0, 0x3c, nullptr, false);
	if (_phase == kTitle) {
		for (uint step = 0; step < _step; ++step)
			drawTitleStep(step, false);
	}
}

void Intro::drawTitleStep(uint step, bool updateScreen) {
	const uint imageIndex = kTitleDrawOrder[step];
	const Formats::ImageFrame *frame = _master.find(imageIndex);
	if (frame)
		g_engine->drawSurface(frame->_surface, kTitleX[imageIndex], kTitleY[imageIndex],
			imageIndex == 14 ? nullptr : &frame->_mask, updateScreen);
}

bool Intro::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	if (_phase == kDone || _skip)
		return true;
	_skip = true;
	_skipKey = msg;
	_skipAction = -1;
	if (_phase == kTitle)
		g_engine->noteKeyConsumed(msg);
	return true;
}

bool Intro::msgAction(const Graphics::Views::ActionMessage &msg) {
	if (_phase == kDone || _skip)
		return true;
	_skip = true;
	_skipAction = msg._action;
	if (_phase == kTitle)
		g_engine->noteActionConsumed(msg._action);
	return true;
}

bool Intro::msgMouseDown(const Graphics::Views::MouseDownMessage &msg) {
	if (_phase == kTitle)
		_skip = true;
	return true;
}

bool Intro::tick() {
	const uint32 now = g_system->getMillis();
	if (_phase == kLogo) {
		if (now < _deadline)
			return true;
		if (_skip) {
			if (_skipAction >= 0)
				g_engine->noteActionConsumed(_skipAction);
			else
				g_engine->noteKeyConsumed(_skipKey);
		}
		if (_skip || !_hasMaster) {
			finish();
			return true;
		}
		_phase = kTitle;
		drawTitleStep(0, true);
		if (g_engine->_sound)
			g_engine->_sound->playTimerDriverMelody("timer.drv");
		g_engine->updateScreen();
		drawTitleStep(1, true);
		_step = 2;
		_deadline = now + timerTicksToMillis(kTitleStepTicks);
	} else if (_phase == kTitle) {
		if (_skip) {
			finish();
		} else if (now >= _deadline) {
			if (_step < ARRAYSIZE(kTitleDrawOrder)) {
				drawTitleStep(_step++, true);
				_deadline += timerTicksToMillis(kTitleStepTicks);
			} else {
				finish();
			}
		}
	}
	return true;
}

void Intro::finish() {
	if (_phase == kTitle && g_engine->_sound)
		g_engine->_sound->stop();
	_phase = kDone;
	g_engine->loadSpellMetadata();
	replaceView("MainMenu");
}

} // namespace Views
} // namespace MM2
} // namespace MM
