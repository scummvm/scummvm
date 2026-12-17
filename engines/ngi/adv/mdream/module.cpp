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

#include "common/events.h"

#include "ngi/ngi.h"
#include "ngi/adv/mdream/module.h"

namespace NGI {

namespace Mdream {

bool Module::doSetScene(const Entrance &entrance) {
	return true;
}

Common::Error Module::loadGameState(int slot) {
	return Common::kReadingFailed;
}

Common::Error Module::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	return Common::kWritingFailed;
}

bool Module::loadGameData(int scene) {
	warning("STUB/untested: the project of Magic Dream is not loaded");

	return true;
}

void Module::restartGame() {
}

void Module::restartFromLoop() {
}

void Module::freeGameLoader() {
}

bool Module::updateEvents() {
	Common::Event event;
	Common::EventManager *eventMan = _vm->_system->getEventManager();

	while (eventMan->pollEvent(event))
		;

	return false;
}

void Module::updateCursorCommon() {
}

void Module::closeModalObject() {
}

void Module::messageQueueCallback1(MessageQueue *queue, int par) {
}

bool Module::updateScreen(uint32 elapsed) {
	return true;
}

// the game screen has 256 colors with a palette; the engine converts it to the host format
Graphics::PixelFormat Module::screenFormat(const Graphics::PixelFormat &host) {
	return Graphics::PixelFormat::createFormatCLUT8();
}

bool Module::presentArea(const Common::Rect &area, const Graphics::PixelFormat &host) {
	const Graphics::ManagedSurface &screen = _vm->_backgroundSurface;
	const Palette &palette = *_vm->_globalPalette;
	Graphics::Surface converted;

	converted.create(area.width(), area.height(), host);

	for (int row = 0; row < area.height(); row++) {
		const byte *src = static_cast<const byte *>(screen.getBasePtr(area.left, area.top + row));
		byte *dest = static_cast<byte *>(converted.getBasePtr(0, row));

		for (int column = 0; column < area.width(); column++) {
			const uint32 color = palette.pal[src[column]];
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

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace Mdream

} // End of namespace NGI
