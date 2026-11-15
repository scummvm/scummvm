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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

namespace MM {
namespace MM2 {

void MM2Engine::drawMenu2Static() {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const byte red = _renderMode == Common::kRenderCGA ? 2 : 4;

	g_engine->getScreen()->clear(0);
	drawWindowRecordFrame(0, 0, 0x27, 0x17, red);
	drawTextHorizontalBorder(0, 0x27, 0x0a, red);

	drawText(0x0e, 0x0c, "Main Options", color, false);
	for (uint i = 0; i < 12; ++i)
		drawText(0x0e + i, 0x0d, "\x05", color, false);

	drawText(0x09, 0x0f, "C - Create New Characters", color, false);
	drawText(0x09, 0x10, "V - View All Characters", color, false);
	drawText(0x09, 0x11, "T - Transfer Characters", color, false);
	drawText(0x09, 0x13, "G - GO TO TOWN", color, false);
	drawCenteredText(0x15, "Copyright 1989 New World Computing,Inc", color, false);
	drawCenteredText(0x16, "All Rights Reserved", color, false);
}

void MM2Engine::drawMenu2Books(const Formats::ImageResource &book, uint frameIndex) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;

	g_engine->getScreen()->fillRect(Common::Rect(0x08, 0x08, 0x138, 0x4f), 0);

	drawText(0x10, 0x01, "MIGHT", color, false);
	drawText(0x12, 0x03, "and", color, false);
	drawText(0x13, 0x05, "MAGIC", color, false);
	drawText(0x10, 0x07, "Book Two", color, false);
	drawText(0x0a, 0x09, "Gates To Another World!", color, false);

	const Formats::ImageFrame *frame = book.find(frameIndex);
	if (frame) {
		drawSurface(frame->_surface, 0x08, 0x08, &frame->_mask, false);
		drawSurface(frame->_surface, 0xd8, 0x08, &frame->_mask, false);
	}

	g_engine->updateScreen();
}

bool MM2Engine::runMenu2() {
	Formats::ImageResource book;
	Formats::ImageResource xfer;

	book.loadFile(getImageResourceName("book"));
	MetaEngine::setKeybindingMode(KBMODE_MENU2);
	drawMenu2Static();
	g_engine->updateScreen();

	loadMenu2Roster();

	for (uint frameIndex = 0; !shouldQuit(); frameIndex = (frameIndex + 1) % 5) {
		drawMenu2Books(book, frameIndex);
		const KeybindingAction action = waitMenuFrame(0x64);

		switch (action) {
		case KEYBIND_ESCAPE:
			MetaEngine::setKeybindingMode(KBMODE_MENUS);
			return false;
		case KEYBIND_GOTO_TOWN:
			if (processMenu2TownHandoff())
				return true;
			MetaEngine::setKeybindingMode(KBMODE_MENU2);
			drawMenu2Static();
			break;
		case KEYBIND_CREATE_CHARACTER:
			showCharacterCreation();
			drawMenu2Static();
			break;
		case KEYBIND_VIEW_CHARACTERS:
			showMenu2ViewCharacters();
			drawMenu2Static();
			break;
		case KEYBIND_TRANSFER_CHARACTERS:
			if (xfer.empty())
				xfer.loadFile(getImageResourceName("xfer"));
			showCharacterTransfer(xfer);
			drawMenu2Static();
			break;
		default:
			break;
		}
	}

	MetaEngine::setKeybindingMode(KBMODE_MENUS);
	return false;
}

} // namespace MM2
} // namespace MM
