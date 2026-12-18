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

#include "ngi/ngi.h"
#include "ngi/detection.h"
#include "ngi/adv/newrobinson/module.h"
#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

Module::Module(NGIEngine *vm) : GameModule(vm) {
}

Module::~Module() {
}

bool Module::doSetScene(const Entrance &entrance) {
	return true;
}

Common::Error Module::loadGameState(int slot) {
	return Common::kReadingFailed;
}

Common::Error Module::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	return Common::kWritingFailed;
}

// App_InitInstance (409100): the game is loaded from STARTUP.INF of the data folder
bool Module::loadGameData(int scene) {
	_state.reset(new Game());

	if (!_state->loadStartup("data", "startup.inf")) {
		warning("Module::loadGameData: STARTUP.INF does not load");

		return false;
	}

	return true;
}

void Module::restartGame() {
}

void Module::restartFromLoop() {
}

void Module::freeGameLoader() {
	_state.reset();
}

bool Module::updateEvents() {
	return false;
}

void Module::updateCursorCommon() {
}

void Module::closeModalObject() {
}

void Module::messageQueueCallback1(MessageQueue *queue, int par) {
}

// the screen is black until a scene is shown
bool Module::updateScreen(uint32 elapsed) {
	if (!_shown) {
		_shown = true;
		_vm->presentRect(0, 0, _vm->_backgroundSurface.w, _vm->_backgroundSurface.h);
	}

	return true;
}

// App_OnIdle (4307F0) spins: there is no frame limiter, the script delays set the pace
bool Module::updateDue(uint32 elapsed) {
	return true;
}

uint32 Module::frameMs() {
	return 1;
}

uint32 Module::passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) {
	return 1;
}

// a 256 color screen with a palette, converted to the host format when shown
Graphics::PixelFormat Module::screenFormat(const Graphics::PixelFormat &host) {
	return Graphics::PixelFormat::createFormatCLUT8();
}

bool Module::presentArea(const Common::Rect &area, const Graphics::PixelFormat &host) {
	const Graphics::ManagedSurface &screen = _vm->_backgroundSurface;
	Graphics::Surface converted;

	converted.create(area.width(), area.height(), host);

	for (int row = 0; row < area.height(); row++) {
		const byte *src = static_cast<const byte *>(screen.getBasePtr(area.left, area.top + row));
		byte *dest = static_cast<byte *>(converted.getBasePtr(0, row));

		for (int column = 0; column < area.width(); column++) {
			const uint32 color = _palette.pal[src[column]];
			const uint32 pixel = host.RGBToColor((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);

			if (host.bytesPerPixel == 2)
				WRITE_UINT16(dest + column * 2, pixel);
			else
				WRITE_UINT32(dest + column * 4, pixel);
		}
	}

	_vm->_system->copyRectToScreen(converted.getPixels(), converted.pitch, area.left, area.top, area.width(), area.height());
	converted.free();

	return true;
}

// the files of the game are NL files: .dan, .dat, .mv in the folders, .wdt and .sdt of MiniGame.dll
bool Module::isArchiveName(const Common::String &lowerName) {
	return lowerName.hasSuffix(".dan") || lowerName.hasSuffix(".dat") || lowerName.hasSuffix(".mv") || lowerName.hasSuffix(".wdt") ||
		lowerName.hasSuffix(".sdt");
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

Game *activeGame() {
	Module *module = g_ngi ? dynamic_cast<Module *>(g_ngi->_game.get()) : nullptr;

	return module ? module->game() : nullptr;
}

} // End of namespace Newrobinson

} // End of namespace NGI
