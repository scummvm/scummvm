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
#include "common/tokenizer.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/ngi32.h"
#include "ngi/ngiarchive.h"
#include "ngi/statics.h"
#include "ngi/adv/mdream/loose.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/module.h"
#include "ngi/adv/mdream/runtime.h"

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

// project_load (4017C0) and game_start (42D600); --boot-param=N is an aid: the scene N % 1000 is
// shown with the view at 100 * (N / 1000)
bool Module::loadGameData(int scene) {
	_vm->_gameLoader.reset(createGameLoader());

	if (!_vm->_gameLoader->loadFile(_vm->getGameFile()))
		return false;

	_runtime.reset(new Runtime(_vm));
	_vm->_currentScene = _vm->_gameLoader->_gameProject->_sceneTagList->front()._scene;

	// App_InitInstance (4302F0): the switches of the command line, then the start
	if (ConfMan.hasKey("mdream_switches"))
		_runtime->parseSwitches(ConfMan.get("mdream_switches"));

	// --start-movie=NAME;NAME... are aids of the tests
	Common::StringTokenizer actions(ConfMan.hasKey("start_movie") ? ConfMan.get("start_movie") : Common::String(), ";");
	Common::Array<Common::String> tests;

	while (!actions.empty()) {
		const Common::String action = actions.nextToken();

		if (action.hasPrefix("switches="))
			_runtime->parseSwitches(action.substr(9));
		else
			tests.push_back(action);
	}

	if (!_runtime->gameStart())
		return false;

	const int boot = ConfMan.hasKey("boot_param") ? ConfMan.getInt("boot_param") : 0;

	if (boot % 1000) {
		SceneTag *tag = nullptr;

		if (_vm->_gameLoader->getSceneTagBySceneId(boot % 1000, &tag) < 0) {
			warning("Module::loadGameData: no scene %d", boot % 1000);
			return false;
		}

		// the game started in the forest: another scene is entered as the stage changes do
		if (tag->_scene != _vm->_currentScene) {
			_runtime->resetScene(tag->_scene);
			_runtime->makeSceneCurrent(tag->_scene);
		}
	}

	if (boot >= 1000)
		static_cast<Scene *>(_vm->_currentScene)->setView(100 * (boot / 1000), 0);

	// stage=N restores a stage after the start, solved=N sets the solved games, timertest=N and
	// movetest=N count loops and end, movieshot=NAME:F1,F2 saves the screen after frames of a movie,
	// playmovie=PLAYER runs one player, escat=N presses Esc
	for (uint i = 0; i < tests.size(); i++) {
		const Common::String &action = tests[i];

		if (action.hasPrefix("timertest=")) {
			_runtime->setSelfTest(atoi(action.c_str() + 10));
		} else if (action == "chaintest") {
			_runtime->runChainTest();
		} else if (action == "hovertest") {
			hoverObjectSlot() = doorObject();
		} else if (action.hasPrefix("movetest=")) {
			_runtime->setMoveTest(atoi(action.c_str() + 9));
		} else if (action.hasPrefix("movieshot=")) {
			const Common::String spec = action.substr(10);
			const uint colon = spec.findFirstOf(':');

			if (colon != Common::String::npos)
				_runtime->setMovieShots(spec.substr(0, colon), spec.substr(colon + 1));
		} else if (action == "composetest") {
			debug("COMPOSETEST %s", composeSelfTest() ? "ok" : "FAILED");
		} else if (action.hasPrefix("stage=")) {
			_runtime->setStartStage(atoi(action.c_str() + 6));
		} else if (action.hasPrefix("solved=")) {
			_runtime->setStartSolved(atoi(action.c_str() + 7));
		} else if (action.hasPrefix("escat=")) {
			_runtime->setEscAt(atoi(action.c_str() + 6));
		} else if (action.hasPrefix("playmovie=")) {
			_runtime->setMovieTest(action.substr(10));
		}
	}

	_runtime->start();

	return true;
}

void Module::restartGame() {
}

void Module::restartFromLoop() {
}

void Module::freeGameLoader() {
	if (_runtime)
		_runtime->closeDialogs();

	_vm->_gameLoader.reset();
}

bool Module::updateEvents() {
	if (_runtime)
		_runtime->handleEvents();

	return false;
}

void Module::updateCursorCommon() {
}

void Module::closeModalObject() {
}

void Module::messageQueueCallback1(MessageQueue *queue, int par) {
}

bool Module::updateScreen(uint32 elapsed) {
	if (!_runtime || !_vm->_currentScene)
		return true;

	_runtime->updateFrame();

	return true;
}

// App_OnIdle (4307F0)
bool Module::updateDue(uint32 elapsed) {
	return _runtime && _runtime->frameDue(elapsed);
}

uint32 Module::frameMs() {
	return _runtime ? _runtime->frameMs() : 84;
}

// Queue_execCommand (401A20)
void Module::executeQueueCommand(MessageQueue *queue, Command *cmd) {
	execQueueCommand(queue, cmd);
}

// rsOpenLib: the 2004 build has no NL files of scenes and waves, the game folder is the library
Common::Archive *Module::createLibrary(const Common::Path &name) {
	if (!looseTree())
		return GameModule::createLibrary(name);

	return new LooseArchive(looseIndex());
}

const Common::SharedPtr<LooseIndex> &Module::looseIndex() {
	if (!_looseIndex)
		_looseIndex.reset(new LooseIndex(Common::FSNode(ConfMan.getPath("path"))));

	return _looseIndex;
}

// the debug tools read a picture of a scene without a library of it
Common::SeekableReadStream *Module::openLooseFile(const Common::Path &name) {
	if (!looseTree())
		return nullptr;

	LooseArchive archive(looseIndex());
	Common::Archive *current = _vm->_currArchive;
	Common::SeekableReadStream *stream = archive.createReadStreamForMember(name);

	_vm->_currArchive = current;

	return stream;
}

// MemoryObject (42C670): a name without a folder is looked for in the folder of the animation
Common::String Module::memberName(const Common::String &name) {
	if (!looseTree())
		return GameModule::memberName(name);

	const uint16 owner = _vm->_loadOwnerId;

	if (!owner || name.contains('\\'))
		return name;

	Common::String result = Common::String::format("%4d\\%s", owner, name.c_str());

	for (uint i = 0; i < 4; i++) {
		if (result[i] == ' ')
			result.setChar('0', i);
	}

	return result;
}

Module::Module(NGIEngine *vm) : GameModule(vm) {
}

Module::~Module() {
}

// 256 colors with a palette, converted to the host format when shown
Graphics::PixelFormat Module::screenFormat(const Graphics::PixelFormat &host) {
	return Graphics::PixelFormat::createFormatCLUT8();
}

bool Module::presentArea(const Common::Rect &area, const Graphics::PixelFormat &host) {
	const Graphics::ManagedSurface &screen = _vm->_backgroundSurface;
	const Palette &palette = _runtime->screenPalette();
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
