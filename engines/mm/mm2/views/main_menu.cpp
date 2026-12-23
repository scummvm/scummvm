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
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/main_menu.h"

namespace MM {
namespace MM2 {
namespace Views {

static const uint32 kGlobeFrameTicks = 0x3c;
static const uint32 kDiskStepTicks = 0x32;

static const char *const kAboutText[] = {
	" Might and Magic Book Two ",
	"",
	"IBM Version By",
	"Inside Out Software, Inc.",
	"John R. Fachini",
	"Douglas Wike",
	"Kurt Boutin",
	"",
	"Original Apple II Version Developed By",
	"New World Computing, Inc.",
	"Jon Van Caneghem",
	"Stephen L. Cox",
	"Mark Caldwell",
	"Avril Harisson",
	"Vince DeQuattro",
	"",
	"Music and sounds by Raoul Kraushaar",
	"",
	"Copyright (C) 1989",
	"New World Computing, Inc."
};

static const char *const kCopyDiskText[] = {
	"It is recommended that you make",
	"backup copies of all your Might",
	"and Magic II disks before starting",
	"game play.",
	"",
	"Disk 1 (in 5.25\" and 3.5\"",
	"formats), must be copied to a blank",
	"disk file by file with the COPY",
	"command.  Copy disks 2 and 3 in the",
	"5.25\" set using the DISKCOPY",
	"command."
};

static void drawMainMenuStatic() {
	const byte color = g_engine->renderMode() == Common::kRenderCGA ? 3 : 15;
	const byte red = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;

	g_engine->getScreen()->clear(0);
	g_engine->getScreen()->drawCharacterFrame(red);
	g_engine->getScreen()->drawTextHorizontalBorder(0, 0x27, 0x0a, red);

	g_engine->getScreen()->drawCenteredText(2, "New World Computing", color, false);
	g_engine->getScreen()->drawCenteredText(4, "Presents", color, false);
	g_engine->getScreen()->drawCenteredText(6, "MIGHT and MAGIC", color, false);
	g_engine->getScreen()->drawCenteredText(8, "Book Two", color, false);
	g_engine->getScreen()->drawCenteredText(12, "OPTIONS", color, false);
	for (uint i = 0; i < 7; ++i)
		g_engine->getScreen()->drawText(0x10 + i, 0x0d, Gfx::glyphString(0x05), color, false);
	g_engine->getScreen()->drawTextAt(0x0a * Gfx::kTextCellWidth, 0x0f * Gfx::kTextCellHeight,
		"S - Start Game", color, false);
	g_engine->getScreen()->drawTextAt(0x0a * Gfx::kTextCellWidth, 0x10 * Gfx::kTextCellHeight + Gfx::kTextCellHeight / 2,
		"C - Copy Player Disk", color, false);
	g_engine->getScreen()->drawTextAt(0x0a * Gfx::kTextCellWidth, 0x12 * Gfx::kTextCellHeight,
		"A - About Book Two", color, false);
	g_engine->getScreen()->drawCenteredText(0x15, "Copyright 1989 New World Computing,Inc", color, false);
	g_engine->getScreen()->drawCenteredText(0x16, "All Rights Reserved", color, false);
}

void MainMenu::draw() {
	drawMainMenuStatic();
	g_engine->updateScreen();
	drawGlobe();
}

bool MainMenu::msgFocus(const Graphics::Views::FocusMessage &msg) {
	MetaEngine::setKeybindingMode(KBMODE_MENUS);
	if (_returning) {
		_returning = false;
		_globeFrame = (_globeFrame + 1) % 12;
	} else {
		_hasGlobe = g_engine->resources().loadImage("globe", _globe);
		_globeFrame = 0;
	}
	_deadline = g_system->getMillis() + timerTicksToMillis(kGlobeFrameTicks);
	redraw();
	return true;
}

void MainMenu::drawGlobe() {
	const Gfx::ImageFrame *frame = _hasGlobe ? _globe.find(_globeFrame) : nullptr;
	if (!frame)
		return;
	const int width = frame->_surface.w;
	const int height = frame->_surface.h;
	g_engine->getScreen()->fillRect(Common::Rect(0x10, 8, 0x10 + width, 8 + height), 0);
	g_engine->getScreen()->fillRect(Common::Rect(0xf8, 8, 0xf8 + width, 8 + height), 0);
	g_engine->getScreen()->drawSurface(frame->_surface, 0x10, 8, nullptr, false);
	g_engine->getScreen()->drawSurface(frame->_surface, 0xf8, 8, nullptr, false);
	g_engine->updateScreen();
}

bool MainMenu::tick() {
	const uint32 now = g_system->getMillis();
	if (now >= _deadline) {
		_globeFrame = (_globeFrame + 1) % 12;
		drawGlobe();
		_deadline = now + timerTicksToMillis(kGlobeFrameTicks);
	}
	return true;
}

void MainMenu::openChild(const char *name) {
	_returning = true;
	addView(name);
}

bool MainMenu::msgAction(const Graphics::Views::ActionMessage &msg) {
	g_engine->noteActionConsumed(msg._action);
	switch (msg._action) {
	case KEYBIND_ABOUT:
		openChild("AboutBookTwo");
		break;
	case KEYBIND_COPY_DISK:
		openChild("CopyDisk");
		break;
	case KEYBIND_START_GAME:
		replaceView("CharacterMenu");
		break;
	case KEYBIND_ESCAPE:
		g_engine->quitGame();
		break;
	default:
		break;
	}
	return true;
}

bool MainMenu::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	g_engine->noteKeyConsumed(msg);
	return true;
}

void AboutBookTwo::draw() {
	const byte color = g_engine->renderMode() == Common::kRenderCGA ? 3 : 15;
	const byte frameColor = g_engine->renderMode() == Common::kRenderCGA ? 3 : 14;

	g_engine->getScreen()->clear(0);
	g_engine->getScreen()->drawCharacterFrame(frameColor);
	for (uint i = 0; i < ARRAYSIZE(kAboutText); ++i)
		g_engine->getScreen()->drawCenteredTextOpaque(i, kAboutText[i], color);
	g_engine->getScreen()->drawCenteredTextOpaque(0x15, "Version 1.01", color);
	g_engine->getScreen()->drawCenteredTextOpaque(0x17, Data::kEscapePrompt, color);
	g_engine->updateScreen();
}

bool AboutBookTwo::msgAction(const Graphics::Views::ActionMessage &msg) {
	g_engine->noteActionConsumed(msg._action);
	if (msg._action == KEYBIND_ESCAPE) {
		g_engine->mixResidentSeedWithClock();
		close();
	}
	return true;
}

bool AboutBookTwo::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	g_engine->noteKeyConsumed(msg);
	return true;
}

bool CopyDisk::msgFocus(const Graphics::Views::FocusMessage &msg) {
	g_engine->resources().loadImage("disk", _disk);
	_x = 8;
	_queuedActions.clear();
	_deadline = g_system->getMillis();
	redraw();
	return true;
}

bool CopyDisk::isAnimating() const {
	return _disk.find(0) && _x < 0xe8;
}

void CopyDisk::draw() {
	const byte frameColor = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;
	const byte topPanelColor = g_engine->renderMode() == Common::kRenderCGA ? 2 : 1;

	g_engine->getScreen()->clear(0);
	g_engine->getScreen()->drawCharacterFrame(frameColor);
	g_engine->getScreen()->fillPixelRectInclusive(8, 8, 0x137, 0x4f, topPanelColor);
	g_engine->getScreen()->drawTextHorizontalBorder(0, 0x27, 0x0a, frameColor);
	const Gfx::ImageFrame *frame = _disk.find(0);
	if (frame) {
		for (uint x = 8; x < _x; x += 0x10)
			g_engine->getScreen()->drawImageFrame(*frame, x, 0x0a, true, false);
	}
	if (!isAnimating())
		drawText();
	g_engine->updateScreen();
}

void CopyDisk::drawText() {
	const byte color = g_engine->renderMode() == Common::kRenderCGA ? 3 : 15;
	for (uint i = 0; i < ARRAYSIZE(kCopyDiskText); ++i)
		g_engine->getScreen()->drawCenteredText(i + 0x0b, kCopyDiskText[i], color, false);
	g_engine->getScreen()->drawCenteredTextOpaque(0x17, Data::kEscapePrompt, color);
}

bool CopyDisk::tick() {
	if (!isAnimating() || g_system->getMillis() < _deadline)
		return true;
	g_engine->getScreen()->drawImageFrame(*_disk.find(0), _x, 0x0a, true, true);
	_x += 0x10;
	_deadline = g_system->getMillis() + timerTicksToMillis(kDiskStepTicks);
	if (!isAnimating()) {
		drawText();
		g_engine->updateScreen();
		for (uint i = 0; i < _queuedActions.size(); ++i) {
			if (processAction(_queuedActions[i]))
				break;
		}
		_queuedActions.clear();
	}
	return true;
}

bool CopyDisk::processAction(int action) {
	if (action < 0) {
		Common::KeyState key;
		key.keycode = Common::KeyCode(-action);
		g_engine->noteKeyConsumed(key);
		return false;
	}
	g_engine->noteActionConsumed(action);
	if (action != KEYBIND_ESCAPE)
		return false;
	g_engine->mixResidentSeedWithClock();
	close();
	return true;
}

bool CopyDisk::msgAction(const Graphics::Views::ActionMessage &msg) {
	if (isAnimating())
		_queuedActions.push_back(msg._action);
	else
		processAction(msg._action);
	return true;
}

bool CopyDisk::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	if (isAnimating())
		_queuedActions.push_back(-(int)msg.keycode);
	else
		g_engine->noteKeyConsumed(msg);
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
