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
#include "common/system.h"
#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// the application project (vtable 4F5AB8): player data goes to the settings, no scene shows loading
class CGameProject : public CProject {
public:
	// playerData_save (413FE0)
	void saveProgress() override {
		_playerData.saveSettings();
	}

	// splash_create (414020)
	int drawNoScene() override {
		CAwPicture *picture = new CAwPicture();
		WinPoint offset;

		picture->setFile("zastavka.tga");

		offset.x = 0;
		offset.y = 0;

		picture->draw(&_screenBlock, &offset);

		delete picture;

		return 0;
	}
};

// dword_514968: the frames rendered, dword_514970: the frame of the last mouse message
static int g_frameCounter = 0;
static int g_lastMouseFrame = 0;

// the milliseconds of a frame: timer_setFps (413240) with the fps 480 of timer_calibrate (4132B0)
static const uint32 kTickMs = 2;

// the measured frame time that frame_tick hands to the update
int g_frameMs = 2;

// dword_5161C0: the step mode, the space makes one step
int g_stepMode = 0;

// ---- the start ----

// splash_show (413370): a picture that fades, shown for the time in a modal object
static void splash_show(const char *file, int timeMs) {
	CAwPicture *picture = new CAwPicture();

	picture->setFile(file);

	CFader *fader = new CFader(800, 600, 0xFE000000, 0, -2, 0);
	CLogo *logo = new CLogo();

	logo->setImages(picture, fader);
	logo->_timeMs = timeMs;
	getProject()->pushModal(logo, 0);
}

// project_enterMenu (413470)
static void project_enterMenu(int value) {
	CProject *project = getProject();

	project->_enterMenuValue = value;

	const int loaderPicture = project->_graphicIds._idLdrBgr;

	project->_graphicIds._idLdrBgr = 0;
	project->changeScene(401);
	project->_graphicIds._idLdrBgr = loaderPicture;
	project->hideCursor();

	if (value) {
		splash_show("zastavka.tga", 3000);
		splash_show("pipe.tga", 0);
		project->pushModal(new CMoviePlayer("logo.avi", 1), 0);
	}
}

// unk_514978: the key table at the start, swapped with the live one by the cheat word
CInputController *g_keySnapshot = nullptr;

// input_swapKeyTables (412850)
static void input_swapKeyTables() {
	CInputController temp;

	// guard: the snapshot is made by game_init
	if (!g_keySnapshot)
		return;

	temp.copyFrom(getProject()->_inpCtl);
	getProject()->_inpCtl.copyFrom(*g_keySnapshot);
	g_keySnapshot->copyFrom(temp);
}

// the cheat words (the table at 50CFE4, one word of 8 bytes; vladimir 527540 has KILLALL as well)
static const char kCheatWords[2][8] = { { 'P', 'L', 'E', 'H', 0, 0, 0, 0 }, { 'K', 'I', 'L', 'L', 'A', 'L', 'L', 0 } };
static int g_cheatWord = -1;
static int g_cheatPos = 0;
static int g_cheatSwapped = 0;

void (*g_levelClearCheat)() = nullptr;

// cheat_typeChar (4128D0): the typed letters make a cheat word, PLEH swaps the key tables
static void cheat_typeChar(char c) {
	const int wordCount = g_ngi->_gameVersion >= 200605 ? 2 : 1;

	for (;;) {
		if (g_cheatWord == -1) {
			int word = 0;

			while (word < wordCount && kCheatWords[word][0] != c)
				word++;

			if (word == wordCount)
				return;

			g_cheatWord = word;
			g_cheatPos = 0;
		}

		if (kCheatWords[g_cheatWord][g_cheatPos] == c) {
			const char next = kCheatWords[g_cheatWord][g_cheatPos + 1];

			g_cheatPos++;

			if (!next) {
				if (g_cheatWord == 1) {
					// vladimir (41BA80): KILLALL clears the level
					if (g_levelClearCheat)
						g_levelClearCheat();
				} else if (g_cheatWord == 0) {
					if (g_ngi->_gameVersion >= 200605) {
						// vladimir (41BA80): PLEH first sends 17/103 with the damage 100
						Command *cmd = new Command();

						cmd->_excFlags = 2;
						cmd->_cmd = 17;
						cmd->_messageNum = 103;
						cmd->_auxParam = 100;
						cmd->_invId = 1;
						cmd->postMessage();
					}

					input_swapKeyTables();
					g_cheatSwapped = g_cheatSwapped == 0;
				}

				g_cheatPos = 0;
				g_cheatWord = -1;
			}

			return;
		}

		g_cheatPos = 0;
		g_cheatWord = -1;
	}
}

// game_init (413550); its stack objects (FpsIndicator, PathItem ...) are only made and freed
bool load(int boot) {
	NGIEngine *e = g_ngi;

	CProject *project = new CGameProject();

	// the screen of the project
	project->_screenBlock = 1;

	if (!project->loadFile("lostpilots.axml"))
		return false;

	// createRegistryEntries, PlayerData_registryIO: the settings are in ConfMan
	project->_playerData.loadSettings();

	e->_sfxVolume = ConfMan.hasKey("sfx_volume") ? ConfMan.getInt("sfx_volume") * 3000 / 255 - 3000 : 0;
	Popovich::setMusicVolume(ConfMan.hasKey("music_volume") ? ConfMan.getInt("music_volume") : 255);

	// the key table of the registry (CInputController_registryIO 45CBF0); unk_514978 keeps a copy
	// of it, then the bindings 0..12 stay
	project->_inpCtl.loadSettings();
	g_keySnapshot = new CInputController();
	g_keySnapshot->copyFrom(project->_inpCtl);
	project->_inpCtl.setUpperBound(12);

	project_enterMenu(e->_flgPlayIntro ? 1 : 0);

	return true;
}

// the original has no GameLoader: only the Full Pipe code asks the module for a scene change
bool doSetScene(const Entrance &entrance) {
	warning("Lostpilots::doSetScene: the original has no scene change of the loader");
	return false;
}

// the loop asks for a restart only after the Full Pipe scenes set the flag
bool restartGame() {
	warning("Lostpilots::restartGame: the original has no restart of the loader");
	return false;
}

// game_shutdown/app_shutdown (413BA0): the project is released
void GameLoader_freeMem() {
	delete g_keySnapshot;
	g_keySnapshot = nullptr;
	delete getProject();
}

// settings_save (413960): the values of the registry are in ConfMan
void storeVolumeToRegistry() {
	CProject *project = getProject();

	if (!project)
		return;

	project->_playerData.saveSettings();

	// the bindings 0..11 are stored, vladimir has 0..4 (CInputController_registryIO 45CBF0)
	project->_inpCtl.setUpperBound(g_ngi->_gameVersion >= 200605 ? 4 : 11);
	project->_inpCtl.saveSettings();

	ConfMan.setInt("sfx_volume", CLIP((g_ngi->_sfxVolume + 3000) * 255 / 3000, 0, 255));
	ConfMan.setInt("music_volume", Popovich::getMusicVolume());
}

// Scene_ctorDefault (424CF0): the scene of a repository is an NGI scene
Scene *createSceneObject(int sceneId) {
	return new Popovich::PopScene();
}

// the cursor is drawn by the project, no cursor callback is set
void updateCursorCommon() {
}

// MessageQueue_next (417AE0): the callback pointer (dword_515708) is never set, nothing is called
void messageQueueCallback1(MessageQueue *queue, int par) {
}

// the modals are in the project (CProject::_modals), the engine has none
void modalClosed() {
}

bool canSaveGame() {
	return false;
}

// ---- the frame ----

// frame_tick (413DF0): a frame is due when the frame time (2 ms) has passed
bool updateDue(uint32 elapsedMs) {
	if (elapsedMs < kTickMs)
		return false;

	g_frameMs = elapsedMs;

	return true;
}

// frame_render (413D00)
static void frame_render() {
	CProject *project = getProject();

	if (project) {
		project->runModalChain();
	} else {
		// the text "Hello World!" of the original needs the font of the project
		vrtRectangle(3289750, 300, 100, 500, 150);
	}

	g_frameCounter++;
	g_ngi->presentRect(0, 0, g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);
}

// frame_tick (413DF0) and project_update (413DD0): the update with the measured ms, then the render
void updateScreen(uint32 elapsedMs) {
	CProject *project = getProject();

	Popovich::soundClockAdvance(elapsedMs);

	if (project)
		project->update(elapsedMs);

	frame_render();
}

// ---- the window procedure (412970) ----

// the Windows virtual key code of a key; 0 for the keys that the game does not know
static int vkCode(const Common::KeyState &key) {
	const Common::KeyCode code = key.keycode;

	if (code >= Common::KEYCODE_a && code <= Common::KEYCODE_z)
		return 'A' + (code - Common::KEYCODE_a);

	if (code >= Common::KEYCODE_0 && code <= Common::KEYCODE_9)
		return '0' + (code - Common::KEYCODE_0);

	if (code >= Common::KEYCODE_F1 && code <= Common::KEYCODE_F12)
		return 112 + (code - Common::KEYCODE_F1);

	switch (code) {
	case Common::KEYCODE_BACKSPACE:
		return 8;
	case Common::KEYCODE_TAB:
		return 9;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		return 13;
	case Common::KEYCODE_LSHIFT:
	case Common::KEYCODE_RSHIFT:
		return 16;
	case Common::KEYCODE_LCTRL:
	case Common::KEYCODE_RCTRL:
		return 17;
	case Common::KEYCODE_LALT:
	case Common::KEYCODE_RALT:
		return 18;
	case Common::KEYCODE_ESCAPE:
		return 27;
	case Common::KEYCODE_SPACE:
		return 32;
	case Common::KEYCODE_LEFT:
		return 37;
	case Common::KEYCODE_UP:
		return 38;
	case Common::KEYCODE_RIGHT:
		return 39;
	case Common::KEYCODE_DOWN:
		return 40;
	default:
		return 0;
	}
}

// menu_openDialog01 (413CE0), vladimir 41CFA0: Dialog01 without the modal flag
static void menu_openDialog01() {
	if (g_ngi->_gameVersion >= 200605)
		getProject()->enterScene(421, 0);
	else
		getProject()->enterScene(10100);
}

// menu_openHelpDialog (vladimir 41CFC0): DialogHelp1
static void menu_openHelpDialog() {
	getProject()->enterScene(7008, 1);
}

// WM_KEYDOWN (256) and WM_SYSKEYDOWN (260)
static void onKeyDown(int vk, bool repeat, bool sys) {
	CProject *project = getProject();

	if (sys) {
		if (!repeat) {
			project->_inpCtl.onKey(256, vk, repeat ? 0x40000000 : 0);

			if (vk == 83) {
				project->_sceneDebugFlag = project->_sceneDebugFlag == 0;

				CAwModalObject *scene = project->getCurrentSceneEntry();

				if (scene)
					static_cast<CScene *>(scene)->toggleDebug();
			}
		}

		return;
	}

	if (repeat && vk != 32)
		return;

	const int lParam = repeat ? 0x40000000 : 0;

	if (vk == 27) {
		if (project->isMenuScene())
			menu_openDialog01();
		else
			project->_inpCtl.onKey(256, 27, lParam);
	} else if (vk == 112 && g_ngi->_gameVersion >= 200605) {
		// vladimir (41BBC0): F1 opens the help in the menu scenes, nothing else sees the key
		if (project->isMenuScene())
			menu_openHelpDialog();
	} else if (vk == 32) {
		// dword_5161C0: the step mode stops the time, the space makes one step
		if (g_stepMode)
			project->update(kTickMs);
		else if (!repeat)
			project->_inpCtl.onKey(256, 32, lParam);
	} else {
		cheat_typeChar((char)vk);
		project->_inpCtl.onKey(256, vk, lParam);
	}
}

// the mouse messages of WM_LBUTTONDOWN (513), WM_LBUTTONUP (514) and WM_RBUTTONDOWN (516)
static void onMouse(int messageNum, const Common::Point &pos, bool down) {
	if (g_frameCounter - g_lastMouseFrame < 1)
		return;

	WinPoint scroll;

	scroll.x = 0;
	scroll.y = 0;

	CAwModalObject *scene = getCurrentSceneEntry();

	if (scene)
		scene->getScrollPos(&scroll);

	Command *cmd = new Command(0, 17, messageNum, 0, 0, 0, 1, 0, 0, 0);

	cmd->_x = pos.x;
	cmd->_y = pos.y;
	cmd->_sceneClickX = scroll.x + pos.x;
	cmd->_sceneClickY = scroll.y + pos.y;
	cmd->_excFlags |= 2;
	cmd->sendMessage();

	g_lastMouseFrame = g_frameCounter;
}

// WM_ACTIVATEAPP (41BBC0): dword_52F504 the window is active, dword_52F4FC the sounds are paused
static bool g_active = true;
static bool g_soundsPaused = false;

static void onActivate(bool active) {
	if (active) {
		if (g_active)
			return;

		g_active = true;

		if (g_soundsPaused) {
			g_soundsPaused = false;
			Popovich::soundLists_resumeAll();
		}

		CProject *project = getProject();

		if (project && project->getCurrentSceneEntry())
			project->loadSceneMusic(project->getCurrentSceneEntry()->getId());
	} else if (g_active) {
		g_active = false;
		g_soundsPaused = true;
		Popovich::soundLists_pauseAll();
		Popovich::stopAllSoundStreams();
	}
}

// the events of the window; false: no redraw is asked for
bool updateEvents() {
	Common::Event event;
	Common::EventManager *eventMan = g_system->getEventManager();

	while (eventMan->pollEvent(event)) {
		if (!getProject())
			continue;

		switch (event.type) {
		case Common::EVENT_KEYDOWN: {
			const int vk = vkCode(event.kbd);

			if (vk)
				onKeyDown(vk, event.kbdRepeat, vk == 18);

			break;
		}

		case Common::EVENT_KEYUP: {
			const int vk = vkCode(event.kbd);

			if (vk)
				getProject()->_inpCtl.onKey(257, vk, 0);

			break;
		}

		case Common::EVENT_FOCUS_GAINED:
			if (g_ngi->_gameVersion >= 200605)
				onActivate(true);

			break;

		case Common::EVENT_FOCUS_LOST:
			if (g_ngi->_gameVersion >= 200605)
				onActivate(false);

			break;

		case Common::EVENT_LBUTTONDOWN:
			onMouse(29, event.mouse, true);
			break;

		case Common::EVENT_LBUTTONUP:
			onMouse(30, event.mouse, false);
			break;

		case Common::EVENT_RBUTTONDOWN:
			onMouse(38, event.mouse, true);
			break;

		default:
			break;
		}
	}

	return false;
}

} // End of namespace Lostpilots

} // End of namespace NGI
