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
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/adv/anigames/module.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/scene.h"
#include "ngi/adv/barmalei/data.h"
#include "ngi/debugger/dt-sounds-data.h"

namespace NGI {

namespace AniGames {

Module::Module(NGIEngine *vm) : GameModule(vm) {
}

Module::~Module() {
}

Common::Error Module::loadGameState(int slot) {
	return Common::kReadingFailed;
}

Common::Error Module::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	return Common::kWritingFailed;
}

GameLoader *Module::createGameLoader() {
	return new Barmalei::Loader();
}

NGI::Scene *Module::createScene(int sceneId) {
	return new Scene();
}

// ExCommand_handle (1002CAC0)
void Module::executeQueueCommand(MessageQueue *queue, Command *cmd) {
	if (_core)
		_core->handleCommand(cmd, queue);
}

// the scene that was started last
NGI::Scene *Module::runningScene() {
	return _core ? _core->_scene : nullptr;
}

// the scenes are AniGames/NNNN.nl, the libraries of pictures, fonts and sounds the .pak of data/
bool Module::isArchiveName(const Common::String &lowerName) {
	return lowerName.hasSuffix(".nl") || lowerName.hasSuffix(".pak");
}

bool Module::describeArchive(const Common::String &lowerPath, Common::String &group, int &sceneId) {
	const Common::String file = lowerPath.substr(lowerPath.findLastOf('/') + 1);

	if (lowerPath.hasPrefix("anigames/") && file.size() == 7 && file.hasSuffix(".nl")) {
		group = "Scene archives (AniGames/NNNN.nl)";
		sceneId = atoi(file.c_str());
	} else if (lowerPath.hasPrefix("data/") && file.hasSuffix(".pak")) {
		group = "Libraries (data/*.pak)";
	} else {
		return false;
	}

	return true;
}

// the .pal of a picture of gfx.pak (image table 46C2B0; five groups by file name)
struct PicturePalette {
	const char *_prefix;
	const char *_palette;
};

static const PicturePalette kPicturePalettes[] = {
	{ "lpan", "lpan.pal" }, { "yearx", "lpan.pal" }, { "rpan", "rpan.pal" }, { "tsb", "tsbtn.pal" },
	{ "lpbtn", "lpbtn.pal" }, { "rpbtn", "rpbtn.pal" }, { "dlg", "dlg.pal" }, { "sld", "dlg.pal" },
	{ "scrl", "dlg.pal" }, { "tab_", "dlg.pal" }, { "leg_sc", "dlg.pal" }, { "msg", "msg.pal" },
	{ "rsvstat", "msg.pal" }, { "funstat", "msg.pal" }, { "apt", "apt.pal" }, { "acc_mon", "apt.pal" },
	{ "acc_stp", "apt.pal" }, { "x1_", "xx_tiles.pal" }, { "x3_", "xx_tiles.pal" }, { "e_", "equip.pal" },
	{ "title", "title.pal" }, { "pan0", "panda.pal" }, { "wlogo", "wlogo.pal" }, { "nlogo", "nlogo.pal" }
};

// a picture of a scene archive has the .col of its animation (AniObject_loadPalette 1002F500)
Common::String Module::picturePalette(const Common::String &member) {
	Common::String name = member;

	name.toLowercase();

	if (name.size() > 9 && name[8] == '.') {
		bool digits = true;

		for (uint i = 0; i < 8; i++)
			digits = digits && name[i] >= '0' && name[i] <= '9';

		if (digits)
			return Palettes::fileName(atoi(name.substr(0, 4).c_str()));
	}

	for (uint i = 0; i < ARRAYSIZE(kPicturePalettes); i++) {
		if (name.hasPrefix(kPicturePalettes[i]._prefix))
			return kPicturePalettes[i]._palette;
	}

	return Common::String();
}

// the sound table of Leo.exe (46C960): the id of a sound, its wave in snd.pak, looped or not
bool Module::collectSceneSounds(Common::Array<DT::SceneSound> &rows) {
	for (uint i = 0; i < kSoundTableSize; i++) {
		DT::SceneSound row;

		row._id = kSoundTable[i]._id;
		row._name = kSoundTable[i]._name;
		row._file = kSoundTable[i]._name;
		row._inLibrary = true;
		row._type = "wave";
		row._looped = kSoundTable[i]._loop;

		rows.push_back(row);
	}

	return true;
}

// ngiTuneDirectDraw 0x2004 of Leo.exe: the virtual screen is RGB565 whatever the host has
Graphics::PixelFormat Module::screenFormat(const Graphics::PixelFormat &host) {
	return Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0);
}

bool Module::loadGameData(int scene) {
	_vm->_gameLoader.reset(createGameLoader());

	// view_reset (1002D900)
	_vm->_sceneRect = Common::Rect(0, 0, 1023, 767);
	_core.reset(new Core());

	if (!_vm->_gameLoader->loadFile(_vm->getGameFile()))
		return false;

	// -sc N (boot_param): the scene that the debug tools show, the id is the one of the project
	if (ConfMan.hasKey("boot_param") && ConfMan.getInt("boot_param"))
		_core->_scene = _core->sceneById(ConfMan.getInt("boot_param"));

	return true;
}

void Module::freeGameLoader() {
	_core.reset();
	_vm->_gameLoader.reset();
}

// the events are read so that the window can be closed
bool Module::updateEvents() {
	Common::Event event;

	while (g_system->getEventManager()->pollEvent(event)) {
	}

	return false;
}

// the cleared screen of the first frame
bool Module::updateScreen(uint32 elapsed) {
	if (!_shown) {
		_shown = true;
		_vm->_backgroundSurface.clear();
		_vm->presentRect(0, 0, _vm->_backgroundSurface.w, _vm->_backgroundSurface.h);
		g_system->updateScreen();
	}

	return true;
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace AniGames

} // End of namespace NGI
