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
#include "mm/mm2/data/messages.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/menu/transfer.h"

namespace MM {
namespace MM2 {
namespace Views {

static const byte kWalkImageOrder[] = { 0, 1, 0, 2 };
static const uint16 kWalkStepTicks = 0x96;
static const uint16 kBlinkTicks = 0x1e;

static const char *const kTransferText[] = {
	"To transfer a Might and Magic I",
	"roster from ScummVM, enter the",
	"target ID (e.g. mm1 or mm1_enh).",
	"",
	"For a DOS roster, copy ROSTER.DTA",
	"to the Might and Magic II folder",
	"and enter ROSTER.DTA."
};

static byte topColor() {
	return g_engine->renderMode() == Common::kRenderCGA ? 1 : 11;
}

static byte bottomColor() {
	return 2;
}

void Transfer::draw() {
	const byte color = textColor();
	const byte frameColor = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;

	g_engine->getScreen()->clear(0);
	g_engine->getScreen()->drawCharacterFrame(frameColor);
	g_engine->getScreen()->fillPixelRectInclusive(8, 8, 0x137, 0x4f, 0);
	g_engine->getScreen()->clearMenu2Cells(1, 11, 38, 22);
	g_engine->getScreen()->drawText(10, 0, "(Transfer Characters)", color, 0, false);
	for (uint i = 0; i < ARRAYSIZE(kTransferText); ++i)
		g_engine->getScreen()->drawText(2, 0x0c + i, kTransferText[i], color, false);
	g_engine->getScreen()->drawCenteredTextOpaque(0x17, Data::kEscapePrompt, color);
	g_engine->getScreen()->fillPixelRectInclusive(8, 8, 0x136, 0x36, topColor());
	g_engine->getScreen()->fillPixelRectInclusive(8, 0x37, 0x136, 0x4f, bottomColor());
	if (_image >= 0) {
		const Gfx::ImageFrame *frame = _xfer.find(_image);
		if (frame)
			g_engine->getScreen()->drawImageFrame(*frame, _imageX, 8);
	}
	if (_blinkWidth)
		g_engine->getScreen()->xorPixelRectInclusive(_imageX, 8, _imageX + _blinkWidth - 1, 0x4f, color);

	if (_state == kPath) {
		g_engine->getScreen()->drawText(2, 20, "From: ", color, true);
		drawTextLine();
	} else if (_state == kNotFound) {
		g_engine->getScreen()->drawText(4, 20, "Cannot read roster... press ENTER", color, true);
	} else if (_state == kSaveRoster) {
		g_engine->getScreen()->drawText(5, 20, "Replace current roster (y/n)?", color, true);
	}
}

bool Transfer::msgFocus(const Graphics::Views::FocusMessage &msg) {
	clearInput();
	if (_xfer.empty())
		g_engine->resources().loadImage("xfer", _xfer);
	_state = kWalk;
	_step = 0;
	_x = 0x18;
	stepAnimation();
	return true;
}

void Transfer::finishPath(const Common::String &typed) {
	if (typed.empty()) {
		close();
		return;
	}
	Common::String baseName = typed;
	for (uint i = 0; i < typed.size(); ++i) {
		if (typed[i] == '\\' || typed[i] == '/' || typed[i] == ':')
			baseName = typed.substr(i + 1);
	}
	if (!baseName.empty() && !baseName.contains('.'))
		baseName += "-roster.dta";
	_candidate = g_engine->roster();
	_state = baseName.hasSuffixIgnoreCase(".dta") && _candidate.importMM1Roster(Common::Path(baseName)) ? kSaveRoster : kNotFound;
	redraw();
}

void Transfer::saveKey(int key) {
	if (key == 'Y') {
		_candidate.resetImportedParty();
		if (saveRoster(_candidate))
			close();
		else
			redraw();
	} else if (key == 'N') {
		showPathPrompt();
	}
}

void Transfer::showPathPrompt() {
	startTextLine(8, 20, 0x22);
	_state = kPath;
	redraw();
}

void Transfer::stepAnimation() {
	if (_state == kWalk) {
		const uint i = _step % ARRAYSIZE(kWalkImageOrder);
		_imageX = _x;
		_image = kWalkImageOrder[i];
		_blinkWidth = 0;
		if (i == 1 || i == 3)
			_x += 0x10;
		startWait(kWalkStepTicks);
		if (++_step == 6 * ARRAYSIZE(kWalkImageOrder)) {
			_x -= 0x10;
			_state = kBlink;
			_step = 0;
		}
	} else if (_state == kBlink) {
		_image = -1;
		_imageX = _x;
		_blinkWidth = (_step % 2) ? 0 : 64;
		startWait(kBlinkTicks);
		if (++_step == 4) {
			_state = kGrowBlink;
			_step = 0;
		}
	} else if (_step < 6) {
		_imageX = _x - 8;
		_image = 3;
		_blinkWidth = (_step++ % 2) ? 0 : 88;
		startWait(kBlinkTicks);
	} else {
		showPathPrompt();
	}
	redraw();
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
