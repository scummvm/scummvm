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

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/module.h"

namespace NGI {

namespace Lostpilots {

void Module::messageQueueCallback1(MessageQueue *queue, int par) {
	Lostpilots::messageQueueCallback1(queue, par);
}

bool Module::doSetScene(const Entrance &entrance) {
	return Lostpilots::doSetScene(entrance);
}

bool Module::canSaveGameState() {
	return canSaveGame();
}

// the original has no saves
Common::Error Module::loadGameState(int slot) {
	return Common::kReadingFailed;
}

Common::Error Module::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	return Common::kWritingFailed;
}

bool Module::loadGameData(int scene) {
	return Lostpilots::load(scene);
}

void Module::restartGame() {
	Lostpilots::restartGame();
}

void Module::restartFromLoop() {
	Lostpilots::restartGame();
}

void Module::freeGameLoader() {
	Lostpilots::GameLoader_freeMem();
}

void Module::storeSettings() {
	Lostpilots::storeVolumeToRegistry();
}

bool Module::updateEvents() {
	return Lostpilots::updateEvents();
}

bool Module::updateDue(uint32 elapsed) {
	return Lostpilots::updateDue(elapsed);
}

uint32 Module::frameMs() {
	return g_frameMs;
}

// frame_tick: the loop of the original does not wait, a frame is due every 2 ms
uint32 Module::passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) {
	return 1;
}

void Module::updateCursorCommon() {
	Lostpilots::updateCursorCommon();
}

void Module::closeModalObject() {
	Lostpilots::modalClosed();
}

// the format of the blit code of ScummVM, the textures have it too
Graphics::PixelFormat Module::screenFormat(const Graphics::PixelFormat &host) {
	return Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0);
}

// the blit code blends against the alpha of the screen, it stays opaque
void Module::screenCreated() {
	_vm->_backgroundSurface.clear(_vm->_backgroundSurface.format.ARGBToColor(0xFF, 0, 0, 0));
}

// frame_tick (413DF0): the project updates and draws, there is no game loader
bool Module::updateScreen(uint32 elapsed) {
	Lostpilots::updateScreen(elapsed);
	return true;
}

bool Module::presentArea(const Common::Rect &area, const Graphics::PixelFormat &host) {
	const Graphics::PixelFormat &src8888 = _vm->_backgroundSurface.format;

	// the 32 bit screen of ArcadeWorks: the conversion of convertTo without its per pixel lookups
	if (src8888.bytesPerPixel == 4 && src8888.rBits() == 8 && src8888.gBits() == 8 &&
			src8888.bBits() == 8 && src8888.aBits() == 8 && (host.bytesPerPixel == 2 || host.bytesPerPixel == 4)) {
		Graphics::Surface converted;

		converted.create(area.width(), area.height(), host);

		for (int row = 0; row < area.height(); row++) {
			const uint32 *src = reinterpret_cast<const uint32 *>(_vm->_backgroundSurface.getBasePtr(area.left, area.top + row));
			byte *dest = static_cast<byte *>(converted.getBasePtr(0, row));

			for (int column = 0; column < area.width(); column++) {
				const uint32 pixel = src[column];
				const uint32 color = host.ARGBToColor((pixel >> src8888.aShift) & 0xFF, (pixel >> src8888.rShift) & 0xFF,
						(pixel >> src8888.gShift) & 0xFF, (pixel >> src8888.bShift) & 0xFF);

				if (host.bytesPerPixel == 2)
					reinterpret_cast<uint16 *>(dest)[column] = color;
				else
					reinterpret_cast<uint32 *>(dest)[column] = color;
			}
		}

		_vm->_system->copyRectToScreen(converted.getPixels(), converted.pitch, area.left, area.top, area.width(), area.height());
		converted.free();

		return true;
	}

	return false;
}

// genSoundFileName (421620): the names of the header of the project
Common::String Module::soundDirName(int sceneId) {
	return Lostpilots::soundDirName(sceneId);
}

// the titles are windows-1251, the files of the host have UTF-8 names
Common::String Module::waveFileName(const Common::String &path) {
	return Common::U32String(path, Common::kWindows1251).encode(Common::kUtf8);
}

Scene *Module::createScene(int sceneId) {
	return Lostpilots::createSceneObject(sceneId);
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace Lostpilots

} // End of namespace NGI
