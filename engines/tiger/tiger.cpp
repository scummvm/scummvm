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
#include "common/debug.h"
#include "common/events.h"
#include "common/fs.h"
#include "common/system.h"

#include "engines/advancedDetector.h"
#include "engines/util.h"

#include "graphics/cursorman.h"
#include "graphics/paletteman.h"

#include "tiger/tiger.h"

namespace Tiger {

TigerEngine::TigerEngine(OSystem *syst, const ADGameDescription *gameDesc) :
		Engine(syst), _gameDescription(gameDesc), _rnd("tiger"), _activeGadgets(nullptr), _cursor(nullptr) {
	// The game data lives in SCENE/ and UI/ below the game directory
	const Common::FSNode gameDataDir(ConfMan.getPath("path"));
	SearchMan.addSubDirectoryMatching(gameDataDir, "scene");
	SearchMan.addSubDirectoryMatching(gameDataDir, "ui");
}

TigerEngine::~TigerEngine() {
	delete _cursor;
}

bool TigerEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher;
}

Common::Error TigerEngine::run() {
	// The original runs in VGA mode X, 320x240x256
	initGraphics(320, 240);

	debugC(1, kDebugGeneral, "Tiger engine started for '%s'", getGameId());

	// Temporary test: show the title screen and report gadget clicks
	if (!_screen.load("UI0.DAT"))
		return Common::Error(Common::kReadingFailed, "UI/UI0.DAT");
	showScreen(_screen);

	_cursor = loadCursorFile("SMLCURS.CRS");
	if (_cursor)
		setCursor(*_cursor);
	CursorMan.showMouse(true);

	while (!shouldQuit()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			if (event.type == Common::EVENT_LBUTTONDOWN && _activeGadgets) {
				const uint16 id = _activeGadgets->hitTest(event.mouse);
				debugC(1, kDebugGeneral, "Click at (%d,%d): gadget %d", event.mouse.x, event.mouse.y, id);
			}
		}

		_system->updateScreen();
		_system->delayMillis(10);
	}

	return Common::kNoError;
}

void TigerEngine::showScreen(const ScreenResource &screen) {
	if (!screen._cluts.empty())
		setPalette(*screen._cluts[0]);
	if (!screen._cels.empty())
		drawCel(*screen._cels[0]);
	_activeGadgets = screen._gadgetLists.empty() ? nullptr : screen._gadgetLists[0];
}

void TigerEngine::setPalette(const Clut &clut) {
	g_system->getPaletteManager()->setPalette(clut._palette, 0, clut._count);
}

void TigerEngine::drawCel(const Cel &cel) {
	// Clip to the screen
	Common::Rect r(cel._pos.x, cel._pos.y, cel._pos.x + cel._surface.w, cel._pos.y + cel._surface.h);
	r.clip(Common::Rect(320, 240));
	if (r.isEmpty())
		return;

	_system->copyRectToScreen(cel._surface.getBasePtr(r.left - cel._pos.x, r.top - cel._pos.y),
							  cel._surface.pitch, r.left, r.top, r.width(), r.height());
}

void TigerEngine::setCursor(const Cursor &cursor) {
	// INT 33h semantics: screen = (screen AND andMask) XOR xorMask.
	// Indices: 0 = transparent, 1 = white, 2 = black.
	static const byte cursorPalette[] = {
		0x00, 0x00, 0x00,
		0xFF, 0xFF, 0xFF,
		0x00, 0x00, 0x00
	};

	byte pixels[Cursor::kSize * Cursor::kSize];
	for (int y = 0; y < Cursor::kSize; ++y) {
		for (int x = 0; x < Cursor::kSize; ++x) {
			const bool andBit = (cursor._andMask[y] >> (15 - x)) & 1;
			const bool xorBit = (cursor._xorMask[y] >> (15 - x)) & 1;
			byte color;
			if (andBit)
				color = xorBit ? 1 : 0;	// invert is approximated with white
			else
				color = xorBit ? 1 : 2;
			pixels[y * Cursor::kSize + x] = color;
		}
	}

	CursorMan.replaceCursorPalette(cursorPalette, 0, 3);
	CursorMan.disableCursorPalette(false);
	CursorMan.replaceCursor(pixels, Cursor::kSize, Cursor::kSize, cursor._hotX, cursor._hotY, 0);
}

} // End of namespace Tiger
