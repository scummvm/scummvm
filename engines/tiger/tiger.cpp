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

#include "backends/audiocd/audiocd.h"

#include "tiger/condor.h"
#include "tiger/graphics.h"
#include "tiger/murder.h"
#include "tiger/scene.h"
#include "tiger/tiger.h"

namespace Tiger {

TigerEngine::TigerEngine(OSystem *syst, const ADGameDescription *gameDesc) :
		Engine(syst), _rnd("tiger"), _gfx(nullptr), _scene(nullptr), _game(nullptr),
		_activeGadgets(nullptr), _lastGadget(0), _gameDescription(gameDesc), _cursorIndex(-1),
		_cursorColor{ 0xFF, 0xFF, 0xFF }, _skipRequested(false), _lastClickTime(0), _timerEnd(0) {
	// The game data lives in SCENE/ and UI/ below the game directory
	const Common::FSNode gameDataDir(ConfMan.getPath("path"));
	SearchMan.addSubDirectoryMatching(gameDataDir, "scene");
	SearchMan.addSubDirectoryMatching(gameDataDir, "ui");
}

TigerEngine::~TigerEngine() {
	delete _game;
	delete _scene;
	delete _gfx;
}

bool TigerEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher;
}

bool TigerEngine::isCondor() const {
	return !strcmp(getGameId(), "condor");
}

Common::Error TigerEngine::run() {
	// The original runs in VGA mode X, 320x240x256
	initGraphics(320, 240);
	_gfx = new GfxManager(this);
	_scene = new ScenePlayer(this);

	// Music is CD audio (tracks or ripped files)
	g_system->getAudioCDManager()->open();

	debugC(1, kDebugGeneral, "Tiger engine started for '%s'", getGameId());

	// game_init: the cursors come from a screen file
	if (!_cursorScreen.load("CURSORS.DAT") || _cursorScreen._cursors.empty())
		warning("Tiger: can't load the cursors from UI/CURSORS.DAT");

	if (isCondor())
		_game = new CondorGame(this);
	else
		_game = new MurderGame(this);
	_game->run();

	stopCd();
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

void TigerEngine::centerMouse() {
	g_system->warpMouse(320 / 2, 240 / 2);
}

void TigerEngine::playRtf(const Common::Path &filename) {
	// game_playScene draws the scene over the current screen: sound-only scenes
	// (Condor's time announcements) leave it as it is
	_scene->play(filename);
	_lastGadget = 0;
}

void TigerEngine::playCdTrack(int track) {
	debugC(1, kDebugSound, "CD play track %d", track);
	g_system->getAudioCDManager()->play(track, 1, 0, 0);
}

void TigerEngine::stopCd() {
	g_system->getAudioCDManager()->stop();
}

void TigerEngine::startTimer(uint32 ms) {
	_timerEnd = g_system->getMillis() + ms;
}

void TigerEngine::stopTimer() {
	_timerEnd = 0;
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
			// api_celShow
			if (index >= screen._cels.size())
				break;
			_gfx->drawCel(*screen._cels[index], kTransitionDraw);
			break;

		case kShowCelSave:
			// api_celShowSaveBg: keeps what is under the cel for a later kShowCelHide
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
			setCursor(*screen._cursors[index], _cursorColor);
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

void TigerEngine::setCursor(int index, const CursorColor &color) {
	// The game only calls api_setCursor when the cursor actually changes
	if (index < 0 || (uint)index >= _cursorScreen._cursors.size())
		return;
	if (index == _cursorIndex && color == _cursorColor)
		return;
	setCursor(*_cursorScreen._cursors[index], color);
	_cursorIndex = index;
}

void TigerEngine::setCursor(const Cursor &cursor, const CursorColor &color) {
	// INT 33h semantics: screen = (screen AND andMask) XOR xorMask.
	// Indices: 0 = transparent, 1 = the cursor colour, 2 = black.
	const byte cursorPalette[] = {
		0x00, 0x00, 0x00,
		color._r, color._g, color._b,
		0x00, 0x00, 0x00
	};

	byte pixels[Cursor::kSize * Cursor::kSize];
	for (int y = 0; y < Cursor::kSize; ++y) {
		for (int x = 0; x < Cursor::kSize; ++x) {
			const bool andBit = (cursor._andMask[y] >> (15 - x)) & 1;
			const bool xorBit = (cursor._xorMask[y] >> (15 - x)) & 1;
			byte c;
			if (andBit)
				c = xorBit ? 1 : 0;	// invert is approximated with the cursor colour
			else
				c = xorBit ? 1 : 2;
			pixels[y * Cursor::kSize + x] = c;
		}
	}

	CursorMan.replaceCursorPalette(cursorPalette, 0, 3);
	CursorMan.disableCursorPalette(false);
	CursorMan.replaceCursor(pixels, Cursor::kSize, Cursor::kSize, cursor._hotX, cursor._hotY, 0);
	_cursorColor = color;
}

void TigerEngine::mainLoop() {
	while (_game->isRunning() && !shouldQuit()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			switch (event.type) {
			case Common::EVENT_MOUSEMOVE: {
				// The runtime sends event 0x80 when the gadget under the pointer changes,
				// including when it leaves every gadget (id 0)
				const uint16 id = _activeGadgets ? _activeGadgets->hitTest(event.mouse) : 0;
				if (id != _lastGadget) {
					_lastGadget = id;
					_game->onGadgetEnter(id);
				}
				break;
			}

			case Common::EVENT_LBUTTONDOWN: {
				// Event 0x10
				const uint16 id = _activeGadgets ? _activeGadgets->hitTest(event.mouse) : 0;
				debugC(1, kDebugGeneral, "Click at (%d,%d): gadget %d", event.mouse.x, event.mouse.y, id);
				if (id)
					_game->onGadgetClick(id);
				break;
			}

			default:
				break;
			}
		}

		// Event 8
		if (_timerEnd && g_system->getMillis() >= _timerEnd) {
			_timerEnd = 0;
			_game->onTimerExpired();
		}

		g_system->getAudioCDManager()->update();
		_system->updateScreen();
		_system->delayMillis(10);
	}
}

} // End of namespace Tiger
