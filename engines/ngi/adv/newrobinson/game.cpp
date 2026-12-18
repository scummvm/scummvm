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
#include "common/textconsole.h"

#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

enum {
	kScreenWidth = 640,
	kScreenHeight = 480
};

Game::Game() : _musicName("none") {
}

// timeGetTime
uint32 Game::timeNow() const {
	return g_system->getMillis();
}

// rand () of the C library
int Game::rand15() const {
	return g_ngi->_rnd.getRandomNumber(32767);
}

// ngiSetPalette (10001340 count -256): the table is replaced at once, nothing on the screen changes
void Game::setPalette(const Common::Array<byte> &bgr0) {
	if (bgr0.size() >= 1024)
		setPalette(bgr0.data());
}

void Game::setPalette(const byte *bgr0) {
	for (int i = 0; i < 256; i++) {
		_colors[i][0] = bgr0[4 * i + 2];
		_colors[i][1] = bgr0[4 * i + 1];
		_colors[i][2] = bgr0[4 * i];
	}
}

// app_init (409060): the config file, the memory and the disc tests of the original are not needed
bool Game::init() {
	_indexed.create(kScreenWidth, kScreenHeight, Graphics::PixelFormat::createFormatCLUT8());
	_indexed.clear(0);

	showLogo();

	if (!loadStartup("data", "startup.inf")) {
		warning("Game::init: STARTUP.INF does not load");

		return false;
	}

	_exeResources.reset(Common::WinResources::createFromEXE(Common::Path("Roby.exe")));

	if (_exeResources)
		_waitCursor.reset(Graphics::WinCursorGroup::createCursorGroup(_exeResources.get(), Common::WinResourceID(247)));
	else
		warning("Game::init: no resources in Roby.exe");

	CursorMan.showMouse(true);
	setWaitCursor();

	_bar.create(*this);

	if (!scene().start(*this, Common::String()))
		return false;

	scene()._scrollX = 0;
	scene()._scrollY = 0;
	scene()._targetX = 0;
	scene()._targetY = 0;
	_musicName = "none";
	_idleEnabled = true;

	return true;
}

// the part of the picture of the display goes to the screen in the colours that are set now
void Game::show(const Common::Rect &area) {
	const Common::Rect part = area.findIntersectingRect(_indexed.getBounds());

	if (part.isEmpty())
		return;

	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;
	const Graphics::PixelFormat &format = screen.format;

	for (int y = part.top; y < part.bottom; y++) {
		const byte *src = static_cast<const byte *>(_indexed.getBasePtr(part.left, y));
		byte *dest = static_cast<byte *>(screen.getBasePtr(part.left, y));

		for (int x = 0; x < part.width(); x++) {
			const byte *color = _colors[src[x]];
			const uint32 pixel = format.RGBToColor(color[0], color[1], color[2]);

			if (format.bytesPerPixel == 2)
				WRITE_UINT16(dest + x * 2, pixel);
			else
				WRITE_UINT32(dest + x * 4, pixel);
		}
	}

	g_ngi->presentRect(part.left, part.top, part.width(), part.height());
}

// vrtFlush
void Game::flush(Vrt &ctx) {
	show(ctx.flush(_indexed));
}

// vrtRedrawRect
void Game::redraw(Vrt &ctx, int x1, int y1, int x2, int y2) {
	show(ctx.redrawRect(x1, y1, x2, y2, _indexed));
}

void Game::pumpEvents() {
	Common::Event event;
	Common::EventManager *eventMan = g_system->getEventManager();

	while (eventMan->pollEvent(event))
		_events.push_back(event);
}

// the message loop of the window: one handler for every message
void Game::handleEvents() {
	pumpEvents();

	while (!_events.empty() && !g_ngi->shouldQuit()) {
		const Common::Event event = _events.front();

		_events.pop_front();

		switch (event.type) {
		case Common::EVENT_MOUSEMOVE:
			_cursorPos = event.mouse;
			_mouseMoved = 1;
			break;

		case Common::EVENT_LBUTTONDOWN:
			_cursorPos = event.mouse;
			onLButtonDown();
			break;

		case Common::EVENT_LBUTTONUP:
			_cursorPos = event.mouse;
			onLButtonUp();
			break;

		case Common::EVENT_RBUTTONDOWN:
			_cursorPos = event.mouse;
			onRButtonDown();
			break;

		case Common::EVENT_KEYDOWN:
			onKeyDown();
			break;

		case Common::EVENT_FOCUS_GAINED:
			onSetFocus();
			break;

		default:
			break;
		}
	}
}

// app_quit (408D70)
void Game::quit() {
	g_ngi->quitGame();
}

// App_OnIdle (421CA0)
void Game::onIdle() {
	if (!_idleEnabled)
		return;

	if (_menuActive == 1) {
		if (_menuPending)
			showMenu();

		return;
	}

	_now = timeNow();

	if (idleStep()) {
		updateMouse();
		present();
	}
}

// app_idleStep (408B60)
bool Game::idleStep() {
	if (_endGame) {
		quit();

		return false;
	}

	if (_sceneIndex >= 0 && scene()._started) {
		scene().scrollStep();
		scene().drawBackground();
		scene().update(*this);
	}

	return true;
}

// app_present (408BC0)
void Game::present() {
	if (_skipPresent) {
		_skipPresent = 0;

		return;
	}

	if (_windowFix < 100) {
		_windowFix++;
		_barRedrawFlag = 1;
	}

	if (_endGame) {
		quit();

		return;
	}

	if (_barRedrawFlag) {
		_barRedrawFlag = 0;

		if (_bar._drawBar && _bar._ctx) {
			setPalette(_bar._palette);
			flush(*_bar._ctx);
		}
	}

	setPalette(scene()._palette);
	flush(*scene()._ctx);
}

// CMainFrame_OnSetFocus (422020)
void Game::onSetFocus() {
	if (_idleEnabled && _sceneIndex >= 0 && scene()._started)
		setPalette(scene()._palette);

	_windowFix = 0;
	_barRedrawFlag = 1;
}

// Game_adjustScriptSoundDelays (419180)
void Game::adjustScriptSoundDelays() {
	for (uint i = 0; i < _scenes.size(); i++)
		_scenes[i].adjustObjectScripts(*this);
}

// Game_applySoundVolume (4191E0)
void Game::applySoundVolume() {
	for (uint i = 0; i < _scenes.size(); i++)
		_scenes[i].applySoundVolume(*this);
}

} // End of namespace Newrobinson

} // End of namespace NGI
