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
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/menu/character_menu.h"
#include "mm/mm2/views/menu/inn.h"

namespace MM {
namespace MM2 {
namespace Views {

static const uint16 kBookFrameTicks = 0x64;

void CharacterMenu::draw() {
	if (!_enterPlay) {
		drawStatic();
		drawBooks();
	}
}

bool CharacterMenu::msgFocus(const Graphics::Views::FocusMessage &msg) {
	MetaEngine::setKeybindingMode(KBMODE_MENU2);
	clearInput();
	if (_returning) {
		_returning = false;
		if (_townPending) {
			_townPending = false;
			if (static_cast<Inn *>(g_engine->findView("Inn"))->selectedParty()) {
				_enterPlay = true;
				return true;
			}
			MetaEngine::setKeybindingMode(KBMODE_MENU2);
		}
		nextFrame();
		return true;
	}
	g_engine->resources().loadImage("book", _book);
	_bookFrame = 0;
	g_engine->roster().load(g_engine->rosterSaveName());
	redraw();
	startWait(kBookFrameTicks);
	return true;
}

void CharacterMenu::drawBooks() {
	const byte color = textColor();
	g_engine->getScreen()->fillRect(Common::Rect(0x08, 0x08, 0x138, 0x4f), 0);
	g_engine->getScreen()->drawText(0x10, 0x01, "MIGHT", color, false);
	g_engine->getScreen()->drawText(0x12, 0x03, "and", color, false);
	g_engine->getScreen()->drawText(0x13, 0x05, "MAGIC", color, false);
	g_engine->getScreen()->drawText(0x10, 0x07, "Book Two", color, false);
	g_engine->getScreen()->drawText(0x0a, 0x09, "Gates To Another World!", color, false);
	const Gfx::ImageFrame *frame = _book.find(_bookFrame);
	if (frame) {
		g_engine->getScreen()->drawImageFrame(*frame, 0x08, 0x08);
		g_engine->getScreen()->drawImageFrame(*frame, 0xd8, 0x08);
	}
}

void CharacterMenu::drawStatic() {
	const byte color = textColor();
	const byte red = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;

	g_engine->getScreen()->clear(0);
	g_engine->getScreen()->drawCharacterFrame(red);
	g_engine->getScreen()->drawTextHorizontalBorder(0, 0x27, 0x0a, red);
	g_engine->getScreen()->drawText(0x0e, 0x0c, "Main Options", color, false);
	for (uint i = 0; i < 12; ++i)
		g_engine->getScreen()->drawText(0x0e + i, 0x0d, "\x05", color, false);
	g_engine->getScreen()->drawText(0x09, 0x0f, "C - Create New Characters", color, false);
	g_engine->getScreen()->drawText(0x09, 0x10, "V - View All Characters", color, false);
	g_engine->getScreen()->drawText(0x09, 0x11, "T - Transfer Characters", color, false);
	g_engine->getScreen()->drawText(0x09, 0x13, "G - GO TO TOWN", color, false);
	g_engine->getScreen()->drawCenteredText(0x15, "Copyright 1989 New World Computing,Inc", color, false);
	g_engine->getScreen()->drawCenteredText(0x16, "All Rights Reserved", color, false);
}

void CharacterMenu::goToTown() {
	static_cast<Inn *>(g_engine->findView("Inn"))->setup(false, 0);
	_townPending = true;
	openChild("Inn");
}

void CharacterMenu::nextFrame() {
	_bookFrame = (_bookFrame + 1) % 5;
	redraw();
	startWait(kBookFrameTicks);
}

void CharacterMenu::openChild(const char *name) {
	_returning = true;
	addView(name);
}

bool CharacterMenu::tick() {
	if (_enterPlay) {
		_enterPlay = false;
		replaceView("Play");
		return true;
	}
	if (isWaiting())
		return true;
	switch (takeAction()) {
	case KEYBIND_ESCAPE:
		MetaEngine::setKeybindingMode(KBMODE_MENUS);
		replaceView("MainMenu");
		return true;
	case KEYBIND_GOTO_TOWN:
		goToTown();
		return true;
	case KEYBIND_CREATE_CHARACTER:
		openChild("CharacterCreation");
		return true;
	case KEYBIND_VIEW_CHARACTERS:
		openChild("ViewCharacters");
		return true;
	case KEYBIND_TRANSFER_CHARACTERS:
		openChild("Transfer");
		return true;
	default:
		break;
	}
	nextFrame();
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
