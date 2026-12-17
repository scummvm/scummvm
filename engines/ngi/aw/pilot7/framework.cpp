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
#include "ngi/behavior.h"
#include "ngi/determinism.h"
#include "ngi/gameloader.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/sound.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

GameVar *g_gameVarRoot = nullptr;
GameVar *g_sceneVars = nullptr;
int g_gameState = 0;
int g_gameSubState = 0;
int g_frameMs = 20;
bool g_frameThrottle = true;
bool g_cheatPicker = false;
void (*g_sceneLoadSettingsCallback)(Scene *sc, GameVar *var) = nullptr;
void (*g_sceneOverlayCallback)() = nullptr;

// 402710: the period of a frame in ms, 1000 / fps (the original keeps it in clocks)
static double g_framePeriod = 1000.0 / 48.0;

// 3578 is the start scene with the intro, 321 the first locker room
enum {
	kSceneCloak01 = 321,
	kSceneIntro = 3578,
	kSceneMap = 3518,
	kSceneLoader = 3530,
	kSceneCommon = 379,
	kAniProgress = 3531,
	kStaticProgress = 3591,
	kMovementProgress = 3532
};

// A case of doSetScene (406DF0)
struct SceneEntry {
	int _id;
	const char *_name;
	void (*_loadSettings)(Scene *sc, GameVar *var);
	void (*_initScene)(Scene *sc, int entrance);
	int (*_handler)(Command *cmd);
	int (*_updateCursor)();
	void (*_overlay)();
};

static const SceneEntry kScenes[] = {
	{ 301, "SC_01", scene01_loadSettings, scene01_initScene, sceneHandler01, scene01_updateCursor, nullptr },
	{ 302, "SC_02", scene02_loadSettings, scene02_initScene, sceneHandler02, defaultUpdateCursor, scene02_drawProgress },
	{ 303, "SC_03", scene03_loadSettings, scene03_initScene, sceneHandler03, defaultUpdateCursor, nullptr },
	{ 304, "SC_04", scene04_loadSettings, scene04_initScene, sceneHandler04, scene04_updateCursor, nullptr },
	{ 305, "SC_05", scene05_loadSettings, scene05_initScene, sceneHandler05, scene05_updateCursor, nullptr },
	{ 306, "SC_06", scene06_loadSettings, scene06_initScene, sceneHandler06, defaultUpdateCursor, nullptr },
	{ 307, "SC_07", scene07_loadSettings, scene07_initScene, sceneHandler07, scene07_updateCursor, nullptr },
	{ 308, "SC_08", scene08_loadSettings, scene08_initScene, sceneHandler08, defaultUpdateCursor, nullptr },
	{ 309, "SC_09", scene09_loadSettings, scene09_initScene, sceneHandler09, defaultUpdateCursor, nullptr },
	{ 310, "SC_10", scene10_loadSettings, scene10_initScene, sceneHandler10, defaultUpdateCursor, nullptr },
	{ 311, "SC_11", scene11_loadSettings, scene11_initScene, sceneHandler11, scene11_updateCursor, nullptr },
	{ 312, "SC_12", scene12_loadSettings, scene12_initScene, sceneHandler12, defaultUpdateCursor, scene12_drawProgress },
	{ 313, "SC_13", scene13_loadSettings, scene13_initScene, sceneHandler13, defaultUpdateCursor, nullptr },
	{ 314, "SC_14", scene14_loadSettings, scene14_initScene, sceneHandler14, scene14_updateCursor, nullptr },
	{ 315, "SC_15", scene15_loadSettings, scene15_initScene, sceneHandler15, scene15_updateCursor, nullptr },
	{ 316, "SC_16", scene16_loadSettings, scene16_initScene, sceneHandler16, defaultUpdateCursor, nullptr },
	{ 317, "SC_17", scene17_loadSettings, scene17_initScene, sceneHandler17, scene17_updateCursor, nullptr },
	{ 318, "SC_18", scene18_loadSettings, scene18_initScene, sceneHandler18, defaultUpdateCursor, scene18_drawProgress },
	{ 319, "SC_19", scene19_loadSettings, scene19_initScene, sceneHandler19, scene19_updateCursor, nullptr },
	{ 320, "SC_20", scene20_loadSettings, scene20_initScene, sceneHandler20, scene20_updateCursor, nullptr },
	{ 321, "SC_CLOAK01", sceneCloak01_loadSettings, sceneCloak01_initScene, sceneHandlerCloak01, defaultUpdateCursor, nullptr },
	{ 322, "SC_CLOAK02", sceneCloak02_loadSettings, sceneCloak02_initScene, sceneHandlerCloak02, defaultUpdateCursor, nullptr },
	{ 323, "SC_CLOAK03", sceneCloak03_loadSettings, sceneCloak03_initScene, sceneHandlerCloak03, defaultUpdateCursor, nullptr },
	{ 324, "SC_CLOAK04", sceneCloak04_loadSettings, sceneCloak04_initScene, sceneHandlerCloak04, defaultUpdateCursor, nullptr },
	{ 325, "SC_CLOAK05", sceneCloak05_loadSettings, sceneCloak05_initScene, sceneHandlerCloak05, defaultUpdateCursor, nullptr },
	{ 326, "SC_CLOAK06", sceneCloak06_loadSettings, sceneCloak06_initScene, sceneHandlerCloak06, defaultUpdateCursor, nullptr },
	{ 327, "SC_CLOAK07", sceneCloak07_loadSettings, sceneCloak07_initScene, sceneHandlerCloak07, defaultUpdateCursor, nullptr },
	{ 3518, "SC_MAP", scene_noSettings, sceneMap_initScene, sceneHandlerMap, defaultUpdateCursor, nullptr },
	{ 3578, "SC_INTRO", scene_noSettings, sceneIntro_initScene, sceneHandlerIntro, sceneIntro_updateCursor, nullptr }
};

// the lookups of GameVar_getSubVarByName (44CA00) accept a null node
static GameVar *subVar(GameVar *var, const char *name) {
	return var ? var->getSubVarByName(name) : nullptr;
}

// scene_preloadAllMovements (406230): without a PRELOAD node all movements are loaded
static void preloadAllMovements(GameVar *var, Scene *scene) {
	if (subVar(var, "PRELOAD"))
		return;

	for (uint i = 0; i < scene->_aniObjects.size(); i++)
		scene->_aniObjects[i]->loadMovements();
}

// 4032C0: the game runs when a frame period has passed, or always with the throttle off (FASTER)
bool updateDue(uint32 elapsedMs) {
	return !g_frameThrottle || elapsedMs >= g_framePeriod;
}

// WinMain 403380 does not sleep: the pause of a pass is the time left in the frame
uint32 passDelay(uint32 elapsedMs) {
	const double left = g_framePeriod - elapsedMs;

	if (!g_frameThrottle || left >= 5)
		return 5;

	return left > 1 ? static_cast<uint32>(left + 0.999) : 1;
}

// 402710
void setFrameRate(int fps) {
	// guard: the original divides by the fps without a test
	if (fps <= 0)
		return;

	g_framePeriod = 1000.0 / fps;
	g_frameMs = static_cast<int>(1000.0 / fps + 0.5);
}

// 406110
int game_setState(int state, int subState) {
	g_gameState = state;
	g_gameSubState = subState;
	return 1;
}

// 406130
int game_getState() {
	return g_gameState;
}

// 406140; the development path (-v: pilot7.xml and gameobj.h) is not ported
GameVar *loadProjectVars() {
	return loadVarsFromVarFile(Common::Path("pilot7.var"));
}

// 406180
bool project_reloadVars() {
	delete g_gameVarRoot;
	g_gameVarRoot = loadProjectVars();

	if (!g_gameVarRoot)
		return false;

	profile_relink(g_profile, g_gameVarRoot->_subVars);
	return true;
}

// 406DD0
GameVar *project_getSceneVar(int sceneId) {
	return GameVar_getChildByAttrInt(g_gameVarRoot->_subVars, "id", sceneId);
}

// 406070
bool scene_applyDifficultyOverrides(GameVar *sceneVar) {
	GameVar *overrides = subVar(subVar(sceneVar, "DIFFICULTY"), scoring_getDifficulty());

	if (!overrides)
		return true;

	for (GameVar *item = overrides->_subVars; item; item = item->_nextVarObj) {
		GameVar *target = GameVar_getChildByAttrString(sceneVar, "name", GameVar_getAttrAsString(item, "name"));
		GameVar *value = GameVar_getAttr(target, "value");

		if (value && value->_varType <= 1)
			value->_value.intValue = GameVar_getAttr(item, "value")->_value.intValue;
	}

	return true;
}

// 4061C0
bool scene_loadVarsAndSettings(Scene *sc) {
	g_sceneVars = project_getSceneVar(sc->_sceneId);
	scene_applyDifficultyOverrides(g_sceneVars);

	if (GameVar_getAttr(g_sceneVars, "fps"))
		setFrameRate(GameVar_getAttrAsInt(g_sceneVars, "fps"));

	if (g_sceneLoadSettingsCallback)
		g_sceneLoadSettingsCallback(sc, g_sceneVars);

	return true;
}

// 42C3B0
void scene_noSettings(Scene *sc, GameVar *var) {
}

// 406980
void initCursors() {
	Cursor crs;

	g_ngi->addCursor(&crs, g_ngi->findSceneEnsureLoaded(kSceneCommon), 380, 0, 0, 10, 10);
	g_ngi->addCursor(&crs, g_ngi->findSceneEnsureLoaded(kSceneCommon), 381, 1, 1, 10, 10);

	g_ngi->getGameLoaderInputController()->setCursorMode(0);
}

// 406A60; boot: the scene of --boot-param (debugging aid), -1 for a save
bool load(int boot) {
	NGIEngine *e = g_ngi;

	loadVolumeFromRegistry();
	initSound();

	e->_gameLoader.reset(e->_game->createGameLoader());

	if (!e->_gameLoader->loadFile(e->getGameFile()))
		return false;

	g_gameVarRoot = loadProjectVars();

	if (!g_gameVarRoot)
		return false;

	e->_currSoundListCount = 0;
	project_reloadVars();
	addMessageHandlerByIndex(framework_messageHandler, 0, 4);

	e->_gameLoader->_preloadCallback = Pilot7::preloadCallback;

	g_sceneLoadSettingsCallback = nullptr;
	g_sceneOverlayCallback = nullptr;
	e->_updateCursorCallback = nullptr;

	// 4854E0 (createSceneObjectByClass, the scene factory) is called by the module

	initCursors();

	g_infoPanel = InfoPanel_ctor();
	profile_init(g_profile, g_gameVarRoot->_subVars);
	getGameLoaderInventory()->recalcItemPos();

	if (boot == -1)
		return true;

	const int start = boot > 0 ? boot : (e->_flgPlayIntro ? kSceneIntro : kSceneCloak01);

	// --boot-param=3582 starts the end of the game: the intro scene entered at the entrance 3582
	const int scene = start == 3582 ? kSceneIntro : start;

	e->_gameLoader->loadScene(scene);
	e->_gameLoader->setScene(scene, start);

	return true;
}

// 406DF0
bool doSetScene(const Entrance &entrance) {
	NGIEngine *e = g_ngi;
	Scene *scene = e->findScene(entrance._sceneId);

	if (!scene)
		return false;

	if (!scene->_pictureObjects.empty()) {
		const Common::Point size = scene->_pictureObjects.front()->getFullSize();

		e->_sceneWidth = size.x;
		e->_sceneHeight = size.y;
	}

	e->_sceneRect.top = 0;
	e->_sceneRect.left = 0;
	e->_sceneRect.right = 799;
	e->_sceneRect.bottom = 599;

	scene->_x = 0;
	scene->_y = 0;

	if (e->_soundEnabled) {
		Scene *common = e->findSceneEnsureLoaded(kSceneCommon);

		if (scene->_soundList) {
			e->_currSoundListCount = 2;
			e->_currSoundList1[0] = common->_soundList.get();
			e->_currSoundList1[1] = scene->_soundList.get();

			for (int i = 0; i < scene->_soundList->getCount(); i++)
				scene->_soundList->getSoundByIndex(i).updateVolume();
		} else {
			e->_currSoundListCount = 1;
			e->_currSoundList1[0] = common->_soundList.get();
		}
	}

	getGameLoaderInteractionController()->sortInteractions(scene->_sceneId);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(scene->_sceneId);

	// guard: the original calls the controller without a test
	if (compound)
		compound->deactivate();

	scene->setPictureObjectsFlag4(true);

	for (uint i = 0; i < scene->_aniObjects.size(); i++)
		scene->_aniObjects[i]->_flags &= 0xFE7F;

	removeMessageHandler(2, -1);
	e->_updateScreenCallback = overlay_drawHudAndScene;

	g_sceneVars = project_getSceneVar(scene->_sceneId);
	scene_applyDifficultyOverrides(g_sceneVars);
	InfoPanel_init(g_infoPanel, entrance._sceneId);
	preloadAllMovements(g_sceneVars, scene);
	profile_enterScene(g_profile, scene->_sceneId);

	const SceneEntry *entry = nullptr;

	for (uint i = 0; i < ARRAYSIZE(kScenes); i++) {
		if (kScenes[i]._id == entrance._sceneId) {
			entry = &kScenes[i];
			break;
		}
	}

	if (entry) {
		entry->_loadSettings(scene, g_sceneVars);
		entry->_initScene(scene, entrance._id);
		scene->initObjectCursors(entry->_name);
		addMessageHandler(entry->_handler, 2);
		e->_updateCursorCallback = entry->_updateCursor;
		g_sceneLoadSettingsCallback = entry->_loadSettings;
		g_sceneOverlayCallback = entry->_overlay;
	} else {
		e->_behaviorManager->initBehavior(nullptr, nullptr);
	}

	if (GameVar_getAttr(g_sceneVars, "fps"))
		setFrameRate(GameVar_getAttrAsInt(g_sceneVars, "fps"));

	scene_loadVarsAndSettings(scene);

	if (g_sceneVars) {
		e->_behaviorManager->initBehavior(scene, g_sceneVars);
		music_load(g_sceneVars);
	}

	return true;
}

// 407A20: the loading screen, flag is the percent (0 starts, 50 unloaded, 100 loaded)
bool preloadCallback(WinPreloadItem &pre, int flag) {
	NGIEngine *e = g_ngi;

	if (flag) {
		AniObject *progress = e->_loaderScene ? e->_loaderScene->findAniObjectByCopy(kAniProgress) : nullptr;

		if (progress && progress->currMovement()) {
			Movement *mov = progress->currMovement();
			const uint frames = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();

			mov->setCurFrame(flag * (frames - 1) / 100);
		}

		e->_currentScene = e->_loaderScene;
		e->_loaderScene->render();
		e->_system->updateScreen();

		return true;
	}

	if (!e->_loaderScene) {
		e->_gameLoader->loadScene(kSceneLoader);
		e->_loaderScene = e->findScene(kSceneLoader);
	}

	AniObject *progress = e->_loaderScene->findAniObjectByCopy(kAniProgress);

	if (progress) {
		Scene *old = e->_currentScene;

		e->_currentScene = e->_loaderScene;
		progress->setStatic(kStaticProgress);
		e->_currentScene = old;
		progress->startMovement(kMovementProgress, 0, -1);
	}

	g_sceneLoadSettingsCallback = nullptr;
	g_sceneVars = nullptr;
	e->_sceneRect.translate(-e->_sceneRect.left, -e->_sceneRect.top);

	e->_system->delayMillis(10);

	Scene *old = e->_currentScene;

	e->_currentScene = e->_loaderScene;
	e->_loaderScene->render();
	e->_system->updateScreen();
	e->_currentScene = old;

	e->_updateCursorCallback = nullptr;
	e->_updateScreenCallback = nullptr;

	// guard: the original writes the panel without a test
	if (g_infoPanel)
		g_infoPanel->enabled = 0;

	game_setState(0, 0);

	if (e->_currentScene && e->_currentScene->_sceneId != pre.preloadId1) {
		e->_gameLoader->unloadScene(e->_currentScene->_sceneId);
		e->_currentScene = nullptr;
	}

	e->_currSoundList1[1] = nullptr;
	e->_currSoundListCount = 1;

	return true;
}

// 406370
void switchSceneWithLoading(int sceneId) {
	NGIEngine *e = g_ngi;
	WinPreloadItem item;

	item.preloadId1 = e->_currentScene ? e->_currentScene->_sceneId : 0;
	item.preloadId2 = 0;
	item.sceneId = sceneId;
	item.param = sceneId;

	if (!Pilot7::preloadCallback(item, 0))
		return;

	clearGlobalMessageQueueList();

	if (e->_currentScene)
		e->_gameLoader->unloadScene(e->_currentScene->_sceneId);

	e->_currentScene = nullptr;
	Pilot7::preloadCallback(item, 50);

	e->_gameLoader->loadScene(sceneId);

	Command *cmd = new Command(sceneId, kCmdMessage, kMsgSetScene, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags = 2;
	cmd->_param = sceneId;

	Pilot7::preloadCallback(item, 100);
	cmd->postMessage();
}

// The Estonian build of 2007 (pilot7-et, exe link 2007-04) is the 2004 engine with a few changes
bool usesEstonianExe() {
	return g_ngi->getGameGID() == GID_PILOT7 && g_ngi->getLanguage() == Common::ET_EST;
}

// the body of restartGame: the variables are read again, the profile is made new
static bool restartVars() {
	GameVar *scoring = subVar(g_gameVarRoot->_subVars, "SCORING");
	const char *difficulty = GameVar_getAttrAsString(scoring, "difficulty");
	Common::String saved(difficulty ? difficulty : "");

	g_ngi->_updateCursorCallback = nullptr;
	g_sceneLoadSettingsCallback = nullptr;
	g_sceneOverlayCallback = nullptr;

	delete g_gameVarRoot;
	g_gameVarRoot = loadProjectVars();

	if (!g_gameVarRoot)
		return false;

	GameVar_setAttrAsString(subVar(g_gameVarRoot->_subVars, "SCORING"), "difficulty", saved.c_str());
	profile_init(g_profile, g_gameVarRoot->_subVars);

	// pilot7-et (405840, 405950): the game is not finished any more
	if (usesEstonianExe())
		profile_setFinished(g_profile, 0);

	return true;
}

// 406C60 (405840 in pilot7-et)
bool restartGame() {
	if (!restartVars())
		return false;

	switchSceneWithLoading(kSceneCloak01);

	return true;
}

// pilot7-et 405950: restartGame without the scene change, for the menu that follows the credits
bool restartGameKeepScene() {
	return restartVars();
}

// 406D60
void GameLoader_freeMem() {
	NGIEngine *e = g_ngi;

	e->setCursor(0);
	e->_gameLoader.reset();
	e->_currentScene = nullptr;

	// the panel is the static g_infoPanelObject of infopanel.cpp
	g_infoPanel = nullptr;

	delete g_gameVarRoot;
	g_gameVarRoot = nullptr;
	e->_loaderScene = nullptr;
}

// the typed letters of the cheat words: 7 bytes each (471740)
static const char kCheatWords[8][7] = {
	"HELP", "STUFF", "FASTER", "OHWAIT", "EASY", "NORM", "HARD", "GUBED"
};

static int g_cheatWord = -1; // 47173C
static int g_cheatPos = 0; // 4765E4

// 406640
void cheatCodeInput(int key) {
	const char letter = static_cast<char>(key);
	int word = g_cheatWord;
	int pos = g_cheatPos;

	while (true) {
		if (word == -1) {
			int i;

			for (i = 0; i < 8; i++) {
				if (kCheatWords[i][0] == letter)
					break;
			}

			if (i == 8)
				return;

			word = i;
			pos = 0;
			g_cheatWord = i;
			g_cheatPos = 0;
		}

		if (kCheatWords[word][pos] == letter) {
			g_cheatPos = pos + 1;

			if (!kCheatWords[word][pos + 1]) {
				switch (word) {
				case 0:
					profile_setRoomBest(g_profile, 0, 100);
					profile_setRoomBest(g_profile, 1, 50);
					break;
				case 2:
					g_frameThrottle = !g_frameThrottle;
					break;
				case 3:
					g_ngi->_gamePaused = true;
					g_ngi->_flgGameIsRunning = false;
					break;
				case 4:
					scoring_setDifficulty("EASY");
					break;
				case 5:
					scoring_setDifficulty("NORMAL");
					break;
				case 6:
					scoring_setDifficulty("HARD");
					break;
				case 7:
					g_cheatPicker = !g_cheatPicker;
					break;
				default:
					break;
				}

				g_cheatPos = 0;
				g_cheatWord = -1;
			}

			return;
		}

		pos = 0;
		word = -1;
		g_cheatPos = 0;
		g_cheatWord = -1;
	}
}

// 406790
int framework_messageHandler(Command *cmd) {
	NGIEngine *e = g_ngi;

	// guard: the original calls the panel without a test
	if (g_infoPanel && InfoPanel_handleMessage(g_infoPanel, cmd))
		return 1;

	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case 453:
		game_setState(1, 0);
		return 0;
	case 454:
		game_setState(2, 0);
		return 0;
	case 513:
		game_setState(4, 0);
		return 0;
	case 684:
		game_setState(8, 0);
		return 0;
	case kMsgUpdate:
		music_tick();

		if (e->_updateCursorCallback)
			e->_updateCursorCallback();

		// the word 4765D0 is cleared here and never read
		if (g_infoPanel)
			InfoPanel_update(g_infoPanel);

		e->setCursor(e->_cursorId);
		return 0;
	case kMsgKeyDown:
		break;
	default:
		return 0;
	}

	switch (cmd->_param) {
	case kVkEscape:
		if (e->_currentScene && !e->_modalObject) {
			getGameLoaderInventory()->unselectItem(0);

			const int sceneId = e->_currentScene->_sceneId;

			if (sceneId == profile_getRoomOf(g_profile, sceneId))
				openOptionsMenu();
			else
				openLevelQuitMenu();

			cmd->_cmd = kCmdNone;
		}
		break;
	case kVkSpace:
		if (!getGameLoaderInventory()->getIsLocked()) {
			getGameLoaderInventory()->slideOut();
			getGameLoaderInventory()->setIsLocked(true);
		} else if (getGameLoaderInventory()->getIsInventoryOut()) {
			getGameLoaderInventory()->setIsLocked(false);
		}
		break;
	case kVkF12:
		g_system->saveScreenshot();
		cmd->_cmd = kCmdNone;
		break;
	default:
		cheatCodeInput(cmd->_param);
		break;
	}

	return 0;
}

// 403C50
void updateCursorCommon() {
	NGIEngine *e = g_ngi;
	VisibleObject *ani = e->_currentScene->findAniObjectAtPos(e->_mouseVirtX, e->_mouseVirtY);
	PictureObject *pic = e->_currentScene->findPictureObjectAtPos(e->_mouseVirtX, e->_mouseVirtY);

	if (!ani || (pic && pic->_z < ani->_z))
		ani = pic;

	const uint16 selected = getGameLoaderInventory()->getSelectedItemId();
	const bool nearRight = e->_sceneRect.right - e->_mouseVirtX < 50 && e->_sceneRect.right < e->_sceneWidth - 1;
	const bool nearLeft = e->_mouseVirtX - e->_sceneRect.left < 50 && e->_sceneRect.left > 0;

	e->_objectAtCursor = ani;

	if (ani) {
		const uint id = static_cast<uint16>(ani->_id);

		e->_objectIdAtCursor = id;

		if (selected) {
			e->_cursorId = 0;
			return;
		}

		if (id >= static_cast<uint>(e->_minCursorId) && id <= static_cast<uint>(e->_maxCursorId)) {
			const uint index = id - e->_minCursorId;

			// guard: the table is as long as the range
			if (index < e->_objectIdCursors.size() && e->_objectIdCursors[index]) {
				e->_cursorId = e->_objectIdCursors[index];
				return;
			}
		}
	} else {
		e->_objectIdAtCursor = 0;

		if (selected) {
			e->_cursorId = 0;
			return;
		}
	}

	if (nearRight || nearLeft)
		e->_cursorId = 0;
	else
		e->_cursorId = 380;
}

// 401950: the window messages of the game as events
static int virtualKey(Common::KeyCode key) {
	if (key >= Common::KEYCODE_a && key <= Common::KEYCODE_z)
		return 'A' + (key - Common::KEYCODE_a);

	if (key >= Common::KEYCODE_F1 && key <= Common::KEYCODE_F12)
		return kVkF1 + (key - Common::KEYCODE_F1);

	switch (key) {
	case Common::KEYCODE_BACKSPACE:
		return 8;
	case Common::KEYCODE_TAB:
		return 9;
	case Common::KEYCODE_RETURN:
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
	case Common::KEYCODE_PAGEUP:
		return 33;
	case Common::KEYCODE_PAGEDOWN:
		return 34;
	case Common::KEYCODE_END:
		return 35;
	case Common::KEYCODE_HOME:
		return 36;
	case Common::KEYCODE_LEFT:
		return 37;
	case Common::KEYCODE_UP:
		return 38;
	case Common::KEYCODE_RIGHT:
		return 39;
	case Common::KEYCODE_DOWN:
		return 40;
	case Common::KEYCODE_INSERT:
		return 45;
	case Common::KEYCODE_DELETE:
		return 46;
	default:
		return key;
	}
}

static void postKey(int messageNum, int vk) {
	Command *cmd = new Command(0, kCmdMessage, messageNum, 0, 0, 0, 1, 0, 0, 0);

	cmd->_param = vk;
	cmd->_excFlags |= 3;
	cmd->handle();
}

static void postMouse(int messageNum, const Common::Point &pos) {
	Command *cmd = new Command(0, kCmdMessage, messageNum, pos.x, pos.y, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 3;
	g_ngi->_lastInputTicks = g_ngi->_updateTicks;
	cmd->handle();
}

// Space in the pause mode (cheat OHWAIT): one frame
static void stepFrame() {
	NGIEngine *e = g_ngi;

	if (e->_modalObject) {
		if (e->_modalObject->init(g_frameMs)) {
			e->_modalObject->update();
		} else {
			e->_modalObject->saveload();

			BaseModalObject *parent = e->_modalObject->_parentObj;

			delete e->_modalObject;
			e->_modalObject = parent;
		}

		return;
	}

	e->_gameLoader->updateContent(g_frameMs);

	if (e->_currentScene) {
		e->_currentScene->render();

		if (e->_updateScreenCallback)
			e->_updateScreenCallback();
	} else {
		e->_backgroundSurface.fillRect(Common::Rect(0, 0, 800, 600), e->_backgroundSurface.format.RGBToColor(0, 0, 0));
	}
}

bool updateEvents() {
	NGIEngine *e = g_ngi;
	Common::Event event;
	Common::EventManager *eventMan = e->_system->getEventManager();
	bool redraw = false;

	while (eventMan->pollEvent(event)) {
		if (event.type == Common::EVENT_QUIT || event.type == Common::EVENT_RETURN_TO_LAUNCHER)
			e->autosaveOnQuit();

		event.mouse.x -= e->_wideOfs;

		switch (event.type) {
		case Common::EVENT_KEYDOWN: {
			const int vk = virtualKey(event.kbd.keycode);

			if (e->_inputArFlag)
				break;

			if (vk == kVkSpace) {
				if (e->_gamePaused)
					stepFrame();
				else if (!event.kbdRepeat)
					postKey(kMsgKeyDown, kVkSpace);
			} else if (vk == kVkS) {
				if (e->_gamePaused) {
					e->_gamePaused = false;
					e->_flgGameIsRunning = true;
				} else if (!event.kbdRepeat) {
					postKey(kMsgKeyDown, kVkS);
				}
			} else if (vk != kVkF1 && !event.kbdRepeat) {
				postKey(kMsgKeyDown, vk);
			}
			break;
		}
		case Common::EVENT_KEYUP:
			if (!e->_inputArFlag)
				postKey(kMsgKeyUp, virtualKey(event.kbd.keycode));
			break;
		case Common::EVENT_MOUSEMOVE:
			// --debugflags=noRandom: the pointer over the window does not count
			if (determinismActive())
				break;

			if (e->_recordEvents) {
				Command *cmd = new Command(0, kCmdMessage, kMsgMouseMove, event.mouse.x, event.mouse.y, 0, 1, 0, 0, 0);

				cmd->_excFlags |= 3;
				cmd->handle();
			}

			e->_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_QUIT:
			return redraw;
		case Common::EVENT_RBUTTONDOWN:
			if (!e->_inputArFlag && static_cast<uint32>(e->_updateTicks - e->_lastInputTicks) >= 2)
				postMouse(kMsgRButtonDown2004, event.mouse);

			e->_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_LBUTTONDOWN:
			if (!e->_inputArFlag && static_cast<uint32>(e->_updateTicks - e->_lastInputTicks) >= 2) {
				Command *cmd = new Command(0, kCmdMessage, kMsgLButtonDown, event.mouse.x, event.mouse.y, 0, 1, 0, 0, 0);

				cmd->_sceneClickX = e->_sceneRect.left + cmd->_x;
				cmd->_sceneClickY = e->_sceneRect.top + cmd->_y;
				cmd->_param = static_cast<uint16>(getGameLoaderInventory()->getSelectedItemId());
				cmd->_excFlags |= 3;
				e->_lastInputTicks = e->_updateTicks;
				cmd->handle();
			}

			e->_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_LBUTTONUP:
			if (!e->_inputArFlag && static_cast<uint32>(e->_updateTicks - e->_lastButtonUpTicks) >= 2) {
				Command *cmd = new Command(0, kCmdMessage, kMsgLButtonUp, 0, 0, 0, 1, 0, 0, 0);

				cmd->_excFlags |= 3;
				e->_lastButtonUpTicks = e->_updateTicks;
				cmd->handle();
			}

			e->_mouseScreenPos = event.mouse;
			break;
		default:
			break;
		}
	}

	return redraw;
}

} // End of namespace Pilot7

} // End of namespace NGI
