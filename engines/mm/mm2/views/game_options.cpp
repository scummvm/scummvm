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

#include "common/algorithm.h"
#include "common/endian.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/game_options.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

bool GameOptions::writeOption(uint16 offset, byte column, byte row, bool highlight) {
	const byte *resident = g_engine->playResidentState().data();
	const byte background = resident[0x342], color = resident[0x345];
	return g_engine->drawPlayWrappedText(reinterpret_cast<const char *>(resident + offset), 9, 3, 30, 20,
		column, row, 0, highlight ? background : color, highlight ? color : background);
}

bool GameOptions::open() {
	MM2Engine &engine = *g_engine;
	const byte *resident = engine.playResidentState().data();
	scripts().selectDisplayPage(0);
	Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
	if (!screen) return false;
	if (screen->format.bytesPerPixel != 1 || screen->w < 248 || screen->h < 168) {
		g_engine->getScreen()->markAllDirty(); return false;
	}
	_background.resize(176 * 144);
	for (uint row = 0; row < 144; ++row) {
		const byte *source = static_cast<const byte *>(screen->getBasePtr(72, 24 + row));
		Common::copy(source, source + 176, _background.begin() + row * 176);
	}
	g_engine->getScreen()->markAllDirty();
	const byte background = resident[0x342], color = resident[0x345];
	engine.fillPixelRectInclusive(72, 24, 247, 167, background);
	engine.drawText(9, 3, Gfx::glyphString(0x10), color, background, false); engine.drawText(30, 3, Gfx::glyphString(0x11), color, background, false);
	engine.drawText(9, 20, Gfx::glyphString(0x12), color, background, false); engine.drawText(30, 20, Gfx::glyphString(0x13), color, background, false);
	for (uint col = 10; col < 30; ++col) {
		engine.drawText(col, 3, Gfx::glyphString(0x0e), color, background, false); engine.drawText(col, 20, Gfx::glyphString(0x0f), color, background, false);
	}
	for (uint row = 4; row < 20; ++row) {
		engine.drawText(9, row, Gfx::glyphString(0x14), color, background, false); engine.drawText(30, row, Gfx::glyphString(0x15), color, background, false);
	}
	if (!writeOption(0x2b0f, 7, 1) || !writeOption(0x2b18, 1, 3) ||
			!writeOption(0x2b2a, 1, 4) || !writeOption(0x2b3c, 1, 6) ||
			!writeOption(0x2b4c, 1, 12) || !writeOption(0x2b55, 1, 14) ||
			!writeOption(READ_LE_UINT16(resident + 0x4a0), 2, 16))
		return false;
	for (byte key = '1'; key <= '4'; ++key)
		if (!drawSetting(key))
			return false;
	g_engine->updateScreen();
	addView();
	tick();
	return true;
}

bool GameOptions::drawSetting(byte key) {
	const byte *resident = g_engine->playResidentState().data();
	switch (key) {
	case '1':
		return writeOption(0x2b69, 15, 3, resident[0x3d0] != 0) &&
			writeOption(0x2b6c, 18, 3, (resident[0x3d0] ^ 1) != 0);
	case '2':
		return writeOption(0x2b70, 15, 4, resident[0x3d1] != 0) &&
			writeOption(0x2b73, 18, 4, (resident[0x3d1] ^ 1) != 0);
	case '3':
		for (uint i = 0; i < 4; ++i)
			if (!writeOption(READ_LE_UINT16(resident + 0x2b78 + i * 2), 6, byte(i + 7), i == resident[0x3d2]))
				return false;
		break;
	case '4':
		for (uint i = 0; i < 10; ++i) {
			const bool selected = i == resident[0x3d3];
			const byte bg = resident[0x342], fg = resident[0x345];
			g_engine->drawText(19 + i, 15, Gfx::glyphString('0' + i), selected ? bg : fg, selected ? fg : bg, false);
		}
		break;
	}
	return true;
}

bool GameOptions::tick() {
	byte *resident = g_engine->playResidentState().data();
	while (const byte key = byte(pollKey())) {
		switch (key) {
		case 0x1b:
			g_engine->getScreen()->copyRectToSurface(_background.data(), 176, 72, 24, 176, 144);
			g_engine->updateScreen();
			scripts().selectDisplayPage(1);
			_background.clear();
			returnToPlay();
			return true;
		case '1': resident[0x3d0] ^= 1; break;
		case '2': resident[0x3d1] ^= 1; break;
		case '3': if (++resident[0x3d2] > 3) resident[0x3d2] = 0; break;
		case '4': if (++resident[0x3d3] > 9) resident[0x3d3] = 0; break;
		default: continue;
		}
		if (!drawSetting(key))
			error("MM2: Could not draw game option %c", key);
		g_engine->updateScreen();
	}
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
