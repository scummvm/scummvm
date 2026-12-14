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

#include "backends/audiocd/audiocd.h"

#include "tiger/graphics.h"
#include "tiger/scene.h"
#include "tiger/tiger.h"

namespace Tiger {

TigerEngine::TigerEngine(OSystem *syst, const ADGameDescription *gameDesc) :
		Engine(syst), _gameDescription(gameDesc), _rnd("tiger"), _gfx(nullptr), _scene(nullptr),
		_gameCursor(kCursorNone), _activeGadgets(nullptr), _skipRequested(false), _lastClickTime(0) {
	// The game data lives in SCENE/ and UI/ below the game directory
	const Common::FSNode gameDataDir(ConfMan.getPath("path"));
	SearchMan.addSubDirectoryMatching(gameDataDir, "scene");
	SearchMan.addSubDirectoryMatching(gameDataDir, "ui");
}

TigerEngine::~TigerEngine() {
	delete _scene;
	delete _gfx;
}

bool TigerEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher;
}

Common::Error TigerEngine::run() {
	// The original runs in VGA mode X, 320x240x256
	initGraphics(320, 240);
	_gfx = new GfxManager(this);
	_scene = new ScenePlayer(this);

	// Music is CD audio (tracks or ripped files)
	g_system->getAudioCDManager()->open();

	debugC(1, kDebugGeneral, "Tiger engine started for '%s'", getGameId());

	// game_init: the three cursors come from a screen file
	if (!_cursorScreen.load("CURSORS.DAT") || _cursorScreen._cursors.size() < 3)
		warning("Tiger: can't load the cursors from UI/CURSORS.DAT");
	setGameCursor(kCursorDefault);

	// app_main: game_init (logo), then the scene list (INTRO), then the title screen
	CursorMan.showMouse(false);
	playLogo();
	if (!shouldQuit())
		playScene("INTRO.RTF");
	CursorMan.showMouse(true);

	// Temporary test: show the title screen and report gadget clicks
	if (!_screen.load("UI0.DAT"))
		return Common::Error(Common::kReadingFailed, "UI/UI0.DAT");
	showFullScreen(_screen);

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

	g_system->getAudioCDManager()->stop();
	return Common::kNoError;
}

bool TigerEngine::pollEvents() {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_KEYDOWN:
			if (event.kbd.keycode == Common::KEYCODE_ESCAPE)
				_skipRequested = true;
			break;
		case Common::EVENT_LBUTTONDOWN: {
			const uint32 now = g_system->getMillis();
			if (now - _lastClickTime < 500)
				_skipRequested = true;
			_lastClickTime = now;
			break;
		}
		default:
			break;
		}
	}
	g_system->getAudioCDManager()->update();
	return !shouldQuit();
}

bool TigerEngine::waitMillis(uint32 ms) {
	const uint32 end = g_system->getMillis() + ms;
	while (g_system->getMillis() < end) {
		if (!pollEvents() || _skipRequested)
			return false;
		g_system->updateScreen();
		g_system->delayMillis(10);
	}
	return true;
}

void TigerEngine::playLogo() {
	ScreenResource logo;
	if (!logo.load("LOGO.DAT"))
		return;

	g_system->getAudioCDManager()->play(2, 1, 0, 0);

	// show_screen (1,1)(2,1): palette and first picture, then a 9 second timer
	if (!logo._cluts.empty())
		_gfx->setPalette(*logo._cluts[0]);
	if (!logo._cels.empty())
		_gfx->drawCel(*logo._cels[0], kTransitionDraw);
	if (waitMillis(9000) && logo._cels.size() > 1) {
		// show_screen (2,2): second picture, 9 more seconds
		_gfx->drawCel(*logo._cels[1], kTransitionDraw);
		waitMillis(9000);
	}

	clearSkipRequest();
	g_system->getAudioCDManager()->stop();
}

void TigerEngine::playScene(const Common::Path &filename) {
	// TODO: game_playScene shows the TGRWORK splash around the scene (files not on this CD)
	_gfx->clearScreen();
	_scene->play(filename);
}

bool TigerEngine::showScreen(const ScreenResource &screen, const ShowAction *actions, uint count) {
	for (uint i = 0; i < count; ++i) {
		const uint16 op = actions[i]._op;
		const uint16 index = actions[i]._arg - 1;	// 1-based in the original requests

		switch (op) {
		case kShowClut:
			if (index >= screen._cluts.size())
				break;
			_gfx->setPalette(*screen._cluts[index]);
			break;

		case kShowCel:
		case kShowCelSave:
			// TODO: op 3 uses api_celShowSaveBg in the original; both keep the background here
			if (index >= screen._cels.size())
				break;
			_gfx->showCel(*screen._cels[index]);
			break;

		case kShowCelHide:
			if (index >= screen._cels.size())
				break;
			_gfx->hideCel(*screen._cels[index]);
			break;

		case kShowGadgets:
			if (index >= screen._gadgetLists.size())
				break;
			_activeGadgets = screen._gadgetLists[index];
			break;

		case kShowCursor:
			if (index >= screen._cursors.size())
				break;
			setCursor(*screen._cursors[index]);
			break;

		default:
			// show_screen reports "Invalid Action" and stops
			warning("Tiger: show_screen: invalid action %d", op);
			return false;
		}

		debugC(2, kDebugGraphics, "show_screen: op %d, arg %d", op, actions[i]._arg);
	}
	return true;
}

bool TigerEngine::showFullScreen(const ScreenResource &screen) {
	static const ShowAction kFullScreen[] = {
		{ kShowClut, 1 },
		{ kShowCel, 1 },
		{ kShowGadgets, 1 }
	};
	return showScreen(screen, kFullScreen, ARRAYSIZE(kFullScreen));
}

void TigerEngine::setGameCursor(GameCursor cursor) {
	// Only calls api_setCursor when the cursor actually changes
	if (cursor == _gameCursor || cursor == kCursorNone || (uint)cursor >= _cursorScreen._cursors.size())
		return;
	setCursor(*_cursorScreen._cursors[cursor]);
	_gameCursor = cursor;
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
