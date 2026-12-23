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
#include "mm/mm2/data/messages.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/encounter_rules.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/game_options.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

static const char *const kDispositions[Game::kDispositionCount] = {
	" Inconspicuous ", " Average ", " Aggressive ", " Thrill Seeker "
};
static const byte kCombatDelaySteps = 10;

bool GameOptions::writeOption(const char *text, byte column, byte row, bool highlight) {
	const byte *resident = g_engine->playResidentState().data();
	const byte background = resident[Data::kBackgroundColor], color = resident[Data::kMenuTextColor];
	return g_engine->getScreen()->drawPlayWrappedText(text, 9, 3, 30, 20,
		column, row, 0, highlight ? background : color, highlight ? color : background);
}

void GameOptions::draw() {
	MM2Engine &engine = *g_engine;
	const byte *resident = engine.playResidentState().data();
	const byte background = resident[Data::kBackgroundColor], color = resident[Data::kMenuTextColor];
	engine.getScreen()->fillPixelRectInclusive(72, 24, 247, 167, background);
	engine.getScreen()->drawText(9, 3, Gfx::glyphString(Gfx::kBorderTopLeft), color, background, false);
	engine.getScreen()->drawText(30, 3, Gfx::glyphString(Gfx::kBorderTopRight), color, background, false);
	engine.getScreen()->drawText(9, 20, Gfx::glyphString(Gfx::kBorderBottomLeft), color, background, false);
	engine.getScreen()->drawText(30, 20, Gfx::glyphString(Gfx::kBorderBottomRight), color, background, false);
	for (uint col = 10; col < 30; ++col) {
		engine.getScreen()->drawText(col, 3, Gfx::glyphString(Gfx::kBorderTop), color, background, false);
		engine.getScreen()->drawText(col, 20, Gfx::glyphString(Gfx::kBorderBottom), color, background, false);
	}
	for (uint row = 4; row < 20; ++row) {
		engine.getScreen()->drawText(9, row, Gfx::glyphString(Gfx::kBorderLeft), color, background, false);
		engine.getScreen()->drawText(30, row, Gfx::glyphString(Gfx::kBorderRight), color, background, false);
	}
	if (!writeOption("Controls", 7, 1) || !writeOption("1) Sounds       /", 1, 3) ||
			!writeOption("2) Walk Beep    /", 1, 4) || !writeOption("3) Disposition:", 1, 6) ||
			!writeOption("4) Delay", 1, 12) || !writeOption("Press 1-4 to toggle", 1, 14) ||
			!writeOption(Data::kEscapePrompt, 2, 16))
		error("MM2: Could not draw game controls");
	for (byte key = '1'; key <= '4'; ++key) {
		if (!drawSetting(key))
			error("MM2: Could not draw setting %c", key);
	}
	g_engine->updateScreen();
}

bool GameOptions::msgFocus(const Graphics::Views::FocusMessage &msg) {
	g_engine->getScreen()->selectPage(0);
	if (!g_engine->getScreen()->captureRegion(Common::Rect(72, 24, 248, 168), _background, true))
		error("MM2: Could not capture the controls background");
	g_engine->drawElements();
	return tick();
}

bool GameOptions::drawSetting(byte key) {
	const byte *resident = g_engine->playResidentState().data();
	switch (key) {
	case '1':
		return writeOption("ON", 15, 3, resident[Data::kSoundEnabled] != 0) &&
			writeOption("OFF", 18, 3, (resident[Data::kSoundEnabled] ^ 1) != 0);
	case '2':
		return writeOption("ON", 15, 4, resident[Data::kWalkBeepEnabled] != 0) &&
			writeOption("OFF", 18, 4, (resident[Data::kWalkBeepEnabled] ^ 1) != 0);
	case '3': {
		for (uint i = 0; i < ARRAYSIZE(kDispositions); ++i) {
			if (!writeOption(kDispositions[i], 6, (byte)(i + 7), i == resident[Data::kDisposition]))
				return false;
		}
		break;
	}
	case '4':
		for (uint i = 0; i < kCombatDelaySteps; ++i) {
			const bool selected = i == resident[Data::kCombatDelay];
			const byte bg = resident[Data::kBackgroundColor], fg = resident[Data::kMenuTextColor];
			g_engine->getScreen()->drawText(19 + i, 15, Gfx::glyphString('0' + i), selected ? bg : fg, selected ? fg : bg, false);
		}
		break;
	}
	return true;
}

bool GameOptions::tick() {
	byte *resident = g_engine->playResidentState().data();
	while (const byte key = (byte)(pollKey())) {
		switch (key) {
		case 0x1b:
			g_engine->getScreen()->copyRectToSurface(_background.data(), 176, 72, 24, 176, 144);
			g_engine->updateScreen();
			g_engine->getScreen()->selectPage(1);
			_background.clear();
			returnToPlay();
			return true;
		case '1':
			resident[Data::kSoundEnabled] ^= 1;
			break;
		case '2':
			resident[Data::kWalkBeepEnabled] ^= 1;
			break;
		case '3':
			Game::cycleDisposition(resident);
			break;
		case '4':
			if (++resident[Data::kCombatDelay] >= kCombatDelaySteps)
				resident[Data::kCombatDelay] = 0;
			break;
		default:
			continue;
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
