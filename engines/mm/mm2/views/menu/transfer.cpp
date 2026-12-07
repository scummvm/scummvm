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
#include "common/system.h"
#include "mm/mm2/internal.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/menu/transfer.h"

namespace MM {
namespace MM2 {
namespace Views {

static const byte kWalkImageOrder[] = { 0, 1, 0, 2 };
static const uint16 kWalkStepTicks = 0x96;
static const uint16 kBlinkTicks = 0x1e;

static const char *const kTransferText[] = {
	"To transfer an entire roster of Might",
	"and Magic I characters, type the FULL",
	"pathname of the ROSTER.DTA file from",
	"M&M1 disk 2.",
	"",
	"  Examples: C:\\MM\\ROSTER.DTA",
	"            A:\\ROSTER.DTA"
};

static byte topColor() {
	return g_engine->renderMode() == Common::kRenderCGA ? 1 : 11;
}

static byte bottomColor() {
	return 2;
}

bool Transfer::msgFocus(const Graphics::Views::FocusMessage &msg) {
	clearInput();
	if (_xfer.empty())
		_xfer.loadFile(g_engine->getImageResourceName("xfer"));
	const byte color = textColor();
	const byte frameColor = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;

	g_engine->getScreen()->clear(0);
	drawFrame(frameColor);
	g_engine->fillPixelRectInclusive(8, 8, 0x137, 0x4f, 0);
	g_engine->clearMenu2Cells(1, 11, 38, 22);
	g_engine->drawText(10, 0, "(Transfer Characters)", color, 0, false);
	for (uint i = 0; i < 7; ++i)
		g_engine->drawText(2, 0x0c + i, kTransferText[i], color, false);
	g_engine->drawCenteredTextOpaque(0x17, "('ESC' to go back)", color);
	for (uint page = 0; page < 2; ++page) {
		g_engine->fillPixelRectInclusive(8, 8, 0x136, 0x36, topColor());
		g_engine->fillPixelRectInclusive(8, 0x37, 0x136, 0x4f, bottomColor());
	}
	_state = kWalk;
	_step = 0;
	_x = 0x18;
	stepAnimation();
	return true;
}

void Transfer::stepAnimation() {
	const byte blinkColor = textColor();
	if (_state == kWalk) {
		const uint i = _step % ARRAYSIZE(kWalkImageOrder);
		const Formats::ImageFrame *frame = _xfer.find(kWalkImageOrder[i]);
		if (frame)
			g_engine->drawImageFrame(*frame, _x, 8);
		g_engine->updateScreen();
		g_engine->fillPixelRectInclusive(8, 8, 0x136, 0x36, topColor());
		g_engine->fillPixelRectInclusive(8, 0x37, 0x136, 0x4f, bottomColor());
		if (i == 1 || i == 3)
			_x += 0x10;
		startWait(kWalkStepTicks);
		if (++_step == 6 * ARRAYSIZE(kWalkImageOrder)) {
			_x -= 0x10;
			_state = kBlink;
			_step = 0;
		}
		return;
	}
	if (_state == kBlink) {
		g_engine->xorPixelRectInclusive(_x, 8, _x + 0x3f, 0x4f, blinkColor);
		g_engine->updateScreen();
		startWait(kBlinkTicks);
		if (++_step == 4) {
			_state = kGrowBlink;
			_step = 0;
		}
		return;
	}
	if (_step == 0) {
		_x -= 8;
		const Formats::ImageFrame *frame = _xfer.find(3);
		if (frame)
			g_engine->drawImageFrame(*frame, _x, 8);
	}
	if (_step < 6) {
		g_engine->xorPixelRectInclusive(_x, 8, _x + 0x57, 0x4f, blinkColor);
		g_engine->updateScreen();
		startWait(kBlinkTicks);
		++_step;
		return;
	}
	showPathPrompt();
}

void Transfer::showPathPrompt() {
	g_engine->clearMenu2Cells(1, 20, 38, 22);
	g_engine->drawText(2, 20, "Path: ", textColor(), true);
	g_engine->updateScreen();
	startTextLine(8, 20, 0x22);
	_state = kPath;
}

void Transfer::finishPath(const Common::String &typed) {
	const byte color = textColor();
	if (typed.empty()) {
		close();
		return;
	}
	Common::String baseName = typed;
	for (uint i = 0; i < typed.size(); ++i)
		if (typed[i] == '\\' || typed[i] == '/' || typed[i] == ':')
			baseName = typed.substr(i + 1);
	const Common::Path path(baseName);
	Common::File test;
	const bool found = !baseName.empty() && test.open(path);
	test.close();
	g_engine->clearMenu2Cells(1, 20, 38, 22);
	if (!found) {
		g_engine->drawText(6, 20, "File not found... press ENTER", color, true);
		g_engine->updateScreen();
		_state = kNotFound;
		return;
	}
	g_engine->roster().importMm1Roster(path);
	g_engine->drawText(9, 20, "Save new roster (y/n)? ", color, true);
	g_engine->updateScreen();
	_state = kSaveRoster;
}

void Transfer::saveKey(int key) {
	if (key != 'Y' && key != 'N')
		return;
	Roster &roster = g_engine->roster();
	if (key == 'Y') {
		roster.resetParty();
		Common::fill(roster._persistentState.begin() + kHirelingAvailabilityOffset,
			roster._persistentState.begin() + kHirelingAvailabilityOffset + 24, 0);
		Common::fill(roster._persistentState.begin() + kExploredMapOffset,
			roster._persistentState.begin() + kExploredMapOffset + 0x780, 0);
		roster._persistentState[kTownStateOffset] = 0;
		roster.save(g_engine->rosterSaveName());
	}
	roster.load(g_engine->rosterSaveName());
	if (key == 'Y')
		close();
	else
		showPathPrompt();
}

bool Transfer::tick() {
	if (isWaiting())
		return true;
	if (_state == kWalk || _state == kBlink || _state == kGrowBlink) {
		stepAnimation();
		return true;
	}
	if (_state == kPath) {
		Common::String typed;
		if (stepTextLine(typed))
			finishPath(typed);
		return true;
	}
	for (;;) {
		const int key = takeKey();
		if (key < 0)
			return true;
		if (_state == kNotFound) {
			if (key == 13)
				showPathPrompt();
		} else {
			saveKey(key);
		}
		if (_state == kPath || g_engine->focusedView() != this)
			return true;
	}
}

} // namespace Views
} // namespace MM2
} // namespace MM
