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

void MM2Engine::drawMainMenuStatic() {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const byte red = _renderMode == Common::kRenderCGA ? 2 : 4;

	g_engine->getScreen()->clear(0);
	drawFrame(red);
	drawTextHorizontalBorder(0, 0x27, 0x0a, red);

	drawCenteredText(2, "New World Computing", color, false);
	drawCenteredText(4, "Presents", color, false);
	drawCenteredText(6, "MIGHT and MAGIC", color, false);
	drawCenteredText(8, "Book Two", color, false);
	drawCenteredText(12, "OPTIONS", color, false);
	for (uint i = 0; i < 7; ++i)
		drawText(0x10 + i, 0x0d, glyphString(0x05), color, false);
	drawTextAt(0x0a * kTextCellWidth, 0x0f * kTextCellHeight,
		"S - Start Game", color, false);
	drawTextAt(0x0a * kTextCellWidth, 0x10 * kTextCellHeight + kTextCellHeight / 2,
		"C - Copy Player Disk", color, false);
	drawTextAt(0x0a * kTextCellWidth, 0x12 * kTextCellHeight,
		"A - About Book Two", color, false);
	drawCenteredText(0x15, "Copyright 1989 New World Computing,Inc", color, false);
	drawCenteredText(0x16, "All Rights Reserved", color, false);
}

void MM2Engine::drawMainMenuGlobe(const Formats::ImageResource &globe, uint frameIndex) {
	const Formats::ImageFrame *frame = globe.find(frameIndex);
	if (!frame)
		return;

	const int width = frame->_surface.w;
	const int height = frame->_surface.h;

	g_engine->getScreen()->fillRect(Common::Rect(0x10, 8, 0x10 + width, 8 + height), 0);
	g_engine->getScreen()->fillRect(Common::Rect(0xf8, 8, 0xf8 + width, 8 + height), 0);
	drawSurface(frame->_surface, 0x10, 8, nullptr, false);
	drawSurface(frame->_surface, 0xf8, 8, nullptr, false);
	g_engine->updateScreen();
}

void MM2Engine::showAboutBookTwo() {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const byte frameColor = _renderMode == Common::kRenderCGA ? 3 : 14;

	g_engine->getScreen()->clear(0);
	drawFrame(frameColor);

	for (uint i = 0; i < 20; ++i)
		drawCenteredTextOpaque(i, kAboutText[i],
			color);

	drawCenteredTextOpaque(0x15, "Version 1.01", color);
	drawCenteredTextOpaque(0x17, "('ESC' to go back)", color);
	g_engine->updateScreen();

	waitForEscape();
}

void MM2Engine::showCopyDisk(const Formats::ImageResource &disk) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const byte frameColor = _renderMode == Common::kRenderCGA ? 2 : 4;
	const byte topPanelColor = _renderMode == Common::kRenderCGA ? 2 : 1;

	g_engine->getScreen()->clear(0);
	drawFrame(frameColor);
	fillPixelRectInclusive(8, 8, 0x137, 0x4f, topPanelColor);
	drawTextHorizontalBorder(0, 0x27, 0x0a, frameColor);

	const Formats::ImageFrame *frame = disk.find(0);
	if (frame) {
		for (uint x = 8; x < 0xe8 && !shouldQuit(); x += 0x10) {
			drawSurface(frame->_surface, x, 0x0a, &frame->_mask);
			delayTimerTicks(0x32);
		}
	}

	for (uint i = 0; i < 11; ++i)
		drawCenteredText(i + 0x0b, kCopyDiskText[i],
			color, false);

	drawCenteredTextOpaque(0x17, "('ESC' to go back)", color);
	g_engine->updateScreen();

	waitForEscape();
}

bool MM2Engine::runMainMenu() {
	Formats::ImageResource globe;
	const bool hasGlobe = globe.loadFile(getImageResourceName("globe"));

	Formats::ImageResource disk;
	disk.loadFile(getImageResourceName("disk"));

	drawMainMenuStatic();
	g_engine->updateScreen();

	for (uint frameIndex = 0; !shouldQuit(); frameIndex = (frameIndex + 1) % 12) {
		if (hasGlobe)
			drawMainMenuGlobe(globe, frameIndex);

		const KeybindingAction action = waitMenuFrame(0x3c);
		if (action == KEYBIND_NONE)
			continue;

		if (action == KEYBIND_ABOUT) {
			showAboutBookTwo();
			drawMainMenuStatic();
			g_engine->updateScreen();
		} else if (action == KEYBIND_COPY_DISK) {
			showCopyDisk(disk);
			drawMainMenuStatic();
			g_engine->updateScreen();
		} else if (action == KEYBIND_START_GAME) {
			return true;
		} else if (action == KEYBIND_ESCAPE) {
			quitGame();
			return false;
		}
	}

	return false;
}

} // namespace MM2
} // namespace MM
