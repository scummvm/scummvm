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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/ngi32.h"
#include "ngi/ngiarchive.h"
#include "ngi/statics.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/module.h"

namespace NGI {

namespace Mdream {

// NEW.GAM: the name of the game, then the project and its scenes (project_load, 4017C0)
bool Loader::load(MfcArchive &file) {
	_gameName = file.readPascalString();

	_gameProject.reset(new GameProject());

	if (!_gameProject->load(file))
		error("Cannot load project");

	g_ngi->_gameProject = _gameProject.get();

	for (SceneTagList::const_iterator it = _gameProject->_sceneTagList->begin(); it != _gameProject->_sceneTagList->end(); ++it) {
		if (!loadScene(it->_sceneId))
			error("Cannot load the scene %d", it->_sceneId);
	}

	// rsLoadFadeTable: the shades of FADE.NL
	{
		NGIArchive fade(Common::Path("fade.nl"));
		Common::ScopedPtr<Common::SeekableReadStream> stream(fade.createReadStreamForMember(Common::Path("LOGOVO.FAD")));
		Common::Array<byte> tables;

		if (stream) {
			tables.resize(stream->size());
			stream->read(tables.data(), tables.size());
		}

		ngiSetFadeTables(tables.data(), tables.size());
	}

	// door.dib lies in the library of the cottage
	SceneTag *cottage = nullptr;

	if (getSceneTagBySceneId(288, &cottage) >= 0 && cottage->_scene) {
		g_ngi->_currArchive = cottage->_scene->_libHandle.get();
		_doorObject.reset(new Texture(Common::Path("door.dib"), false));
		g_ngi->_currArchive = nullptr;
		_doorObject->_x = 211;
		_doorObject->_y = 67;
	}

	// the picture of the front layer of the forest lies in its library
	SceneTag *forest = &_gameProject->_sceneTagList->front();

	if (forest->_scene) {
		g_ngi->_currArchive = forest->_scene->_libHandle.get();
		_backLayer.reset(new BigPicture(Common::Path("nikita2.dib")));
		g_ngi->_currArchive = nullptr;
		_backLayer->_x = 3948;
		_backLayer->_y = 380;
	}

	return true;
}

Texture *&hoverObjectSlot() {
	static Texture *unused = nullptr;
	Loader *loader = static_cast<Loader *>(g_ngi->_gameLoader.get());

	return loader ? loader->hoverObject() : unused;
}

Texture *doorObject() {
	Loader *loader = static_cast<Loader *>(g_ngi->_gameLoader.get());

	return loader ? loader->doorObject() : nullptr;
}

bool Loader::loadScene(int sceneId) {
	SceneTag *tag;

	if (getSceneTagBySceneId(sceneId, &tag) < 0)
		return false;

	if (!tag->_scene)
		tag->loadScene();

	if (!tag->_scene)
		return false;

	tag->_scene->init();

	return true;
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

GameLoader *Module::createGameLoader() {
	return new Loader();
}

NGI::Scene *Module::createScene(int sceneId) {
	return new Scene();
}

// Queue_execCommand (401A20): the commands that need no dispatcher
void Module::runQueue(NGI::Scene *scene, MessageQueue *queue) {
	for (uint i = 0; i < queue->getCount(); i++) {
		const Command *command = queue->getCommandByIndex(i);
		AniObject *ani = scene->findAniObjectByCopy(command->_parentId);
		const int speed = _vm->_scrollSpeed;

		switch (command->_cmd) {
		case kCmdSetSceneY:
			scene->_y = command->_messageNum - command->_messageNum % speed;
			break;

		case kCmdSetSceneX:
			scene->_x = command->_messageNum - command->_messageNum % speed;
			break;

		case kCmdShow:
			if (ani) {
				ani->_z = command->_z;
				ani->show2(command->_x, command->_y, command->_messageNum, 0);
			}
			break;

		case kCmdHide:
			if (ani)
				ani->hide();
			break;

		case kCmdScrollScene:
			if (!scene->_pictureObjects.empty()) {
				const int left = speed * (command->_x / speed);
				const int top = speed * (command->_y / speed);

				if (command->_messageNum) {
					scene->_x = left - _vm->_sceneRect.left;
					scene->_y = top - _vm->_sceneRect.top;

					if (command->_wait)
						scene->_messageQueueId = queue->_id;
				} else {
					static_cast<Scene *>(scene)->setView(left, top);
				}
			}
			break;

		default:
			warning("STUB/untested: Module::runQueue: the command %d of the queue %d needs the message dispatcher", command->_cmd, queue->_id);
			break;
		}
	}
}

// project_load (4017C0) and the start of the dream: the forest with the objects of the queue 23
// a debugging aid: --boot-param=N starts in the scene N % 1000 with the view at 100 * (N / 1000)
bool Module::loadGameData(int scene) {
	_vm->_gameLoader.reset(createGameLoader());

	if (!_vm->_gameLoader->loadFile(_vm->getGameFile()))
		return false;

	const int boot = ConfMan.hasKey("boot_param") ? ConfMan.getInt("boot_param") : 0;
	SceneTag *tag = nullptr;

	if (_vm->_gameLoader->getSceneTagBySceneId(boot % 1000 ? boot % 1000 : _vm->_gameLoader->_gameProject->_sceneTagList->front()._sceneId, &tag) < 0) {
		warning("Module::loadGameData: no scene %d", boot % 1000);
		return false;
	}

	_vm->_currentScene = tag->_scene;
	tag->_scene->init();

	MessageQueue *start = tag->_scene->findMessageQueue(23);

	if (start)
		runQueue(tag->_scene, start);

	if (boot >= 1000)
		static_cast<Scene *>(tag->_scene)->setView(100 * (boot / 1000), 0);

	return true;
}

void Module::restartGame() {
}

void Module::restartFromLoop() {
}

void Module::freeGameLoader() {
	_vm->_gameLoader.reset();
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
	if (!_vm->_currentScene)
		return true;

	_vm->_currentScene->render(false);
	_vm->presentRect(0, 0, kScreenWidth, kScreenHeight);

	return true;
}

// 256 colors with a palette, converted to the host format when shown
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
