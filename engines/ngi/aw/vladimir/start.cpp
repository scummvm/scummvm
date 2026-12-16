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
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/aw/vladimir/framework.h"

namespace NGI {

namespace Vladimir {

using Lostpilots::CAwPicture;
using Lostpilots::CFader;
using Lostpilots::CInputController;
using Lostpilots::CLogo;
using Lostpilots::CMoviePlayer;

// splash_show (41C650): a picture that fades, shown for the time in a modal object
static void splash_show(const char *file, int timeMs) {
	CAwPicture *picture = new CAwPicture();

	picture->setFile(file);

	CFader *fader = new CFader(800, 600, 0xFE000000, 0, -2, 0);
	CLogo *logo = new CLogo();

	logo->setImages(picture, fader);
	logo->_timeMs = timeMs;
	getProject()->pushModal(logo, 0);
}

// project_enterMenu (41C750): the first scene is the background of the menu, the logos follow
static void project_enterMenu(int value, int sceneId) {
	CProject *project = getProject();

	project->_enterMenuValue = value;

	const int loaderPicture = project->_graphicIds._idLdrBgr;

	project->_graphicIds._idLdrBgr = 0;
	project->changeScene(sceneId);
	project->_graphicIds._idLdrBgr = loaderPicture;

	CScene *container = project->getCurrentContainer();
	Lostpilots::CRepository *repo = container ? project->getSceneById(container->getId()) : nullptr;

	if (repo && !repo->isLoaded())
		repo->load();

	project->hideCursor();

	if (value) {
		splash_show("pipe.tga", 0);
		project->pushModal(new CMoviePlayer("logo.avi", 1), 0);
	}
}

// the cheat word KILLALL (41BA80): the level on top is cleared
static void levelClearCheat() {
	CScene *scene = static_cast<CScene *>(getProject()->getCurrentSceneEntry());

	// guard: the original calls CVladimirScene_postLevelCleared with the entry as it is
	if (scene && Lostpilots::isKindOf(scene, "CVladimirScene"))
		static_cast<CVladimirScene *>(scene)->postLevelCleared();
}

// game_init (41C840); its stack objects (FpsIndicator, PathItem ...) are only made and freed
bool load(int boot) {
	NGIEngine *e = g_ngi;

	registerClasses();
	Lostpilots::g_levelClearCheat = levelClearCheat;

	CVladimirProject *project = new CVladimirProject();

	project->_screenBlock = 1;
	project->_sceneDebugFlag = 0;

	if (!project->loadFile("vladimir.axml"))
		return false;

	// createRegistryEntries, PlayerData_registryIO: the settings are in ConfMan
	project->_playerData.loadSettings();

	e->_sfxVolume = ConfMan.hasKey("sfx_volume") ? ConfMan.getInt("sfx_volume") * 3000 / 255 - 3000 : 0;
	Popovich::setMusicVolume(ConfMan.hasKey("music_volume") ? ConfMan.getInt("music_volume") : 255);

	// the key table of the registry, unk_52F4A0 keeps a copy of it, then the bindings 0..5 stay
	project->_inpCtl.loadSettings();
	Lostpilots::g_keySnapshot = new CInputController();
	Lostpilots::g_keySnapshot->copyFrom(project->_inpCtl);
	project->_inpCtl.setUpperBound(5);

	// --boot-param=N, 1 to 10: the level N at once, no logos and no menu (a debugging aid)
	const int level = ConfMan.hasKey("boot_param") ? ConfMan.getInt("boot_param") : 0;

	if (level >= 1 && level <= 10)
		project_enterMenu(0, 400 + level);
	else
		project_enterMenu(e->_flgPlayIntro ? 1 : 0, 401);

	return true;
}

} // End of namespace Vladimir

} // End of namespace NGI
