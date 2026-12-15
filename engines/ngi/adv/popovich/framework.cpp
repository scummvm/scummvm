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
#include "common/memstream.h"
#include "common/savefile.h"
#include "common/system.h"

#include "ngi/ngi.h"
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
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/sound.h"
#include "ngi/adv/popovich/ui.h"

namespace NGI {

namespace Popovich {

int g_frameMs = 42;
AniObject *g_alesha = nullptr;
AniObject *g_tihonAni = nullptr;
AniObject *g_heroAni = nullptr;
Scene *g_inventoryScene = nullptr;
Scene *g_loadingScene = nullptr;
int g_scrollSpeed = 4;
MotionController *g_sceneMctl = nullptr;
bool g_autosaveArmed = true; // 47AA84 is 1 in the data section
bool g_frameThrottle = true;
bool g_debugMenu = false;
int (*g_sceneCursorCallback)(int *cursor, int objectId, CObject *arg3) = nullptr;
bool (*g_sceneEnterCallback)(Scene *scene, GameVar *var) = nullptr;
void (*g_sceneFrameCallback)() = nullptr;

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_COMMON = 310,
	SC_INV = 1065,
	SC_11 = 6087,
	SC_LDR = 10000,
	SC_MAINMENU = 10002,
	SC_31 = 696,
	ANI_ALESHA = 317,
	ANI_TIHON = 400,
	ANI_HORSE = 1676,
	ANI_LDR_PROGRESS = 7508,
	MV_LDR_PROGRESS = 7509,
	ST_LDR_PROGRESS = 7510,
	QU_SC11_BEGIN = 5356,
	MSG_RBUTTONUP = 108,
	MSG_HELP = 109,
	MSG_SAVETEMP_WRITE = 110,
	MSG_SAVETEMP_ARM = 111,
	SND_CMN_ITEM_HOVER = 7563,
	SND_SC31_ITEM = 7566,
	CURSOR_HAND = 312
};

enum {
	kVkEscape = 27,
	kVkSpace = 32,
	kVkS = 83,
	kVkI = 73,
	kVkF1 = 112,
	kVkF11 = 122,
	kVkF12 = 123,
	kVkOemSemicolon = 186,
	kVkOemOpenBracket = 219,
	kVkOemCloseBracket = 221,
	kVkOemQuote = 222
};

// The lookups of the originals accept a null node
GameVar *subVar(GameVar *var, const char *name) {
	return var ? var->getSubVarByName(name) : nullptr;
}

GameVar *getAttr(GameVar *var, const char *name) {
	return var ? var->getAttr(name) : nullptr;
}

int getAttrAsInt(GameVar *var, const char *name) {
	return var ? var->getAttrAsInt(name) : 0;
}

// 47E820: the period of a frame, the clocks of the original are ms here
double g_framePeriod = 1000.0 / 24.0;

// 47A1A0 and 47D1DC: the cheat word that is typed and the position in it
int g_cheatWord = -1;
int g_cheatPos = 0;

// 47D0E0, 47D100, 47D0C0: the kept movements, the loaded ones, the kept sounds
struct PreloadLists {
	Common::Array<Movement *> _keptMovements;
	Common::Array<Movement *> _loadedMovements;
	Common::Array<PSound *> _keptSounds;
};

PreloadLists *g_preload = nullptr;

PreloadLists &preloadLists() {
	if (!g_preload)
		g_preload = new PreloadLists();

	return *g_preload;
}

// 47D1F4: F11, a screenshot every frame
bool g_autoScreenshot = false;

// 47A1F0, 47A1F4: the detail level and the subtitles
int g_detailLevel = 2;
int g_showSubtitles = 1;

// 47A1EC: the cursor of an item of the inventory under the pointer
bool g_cursorHover = true;
// 47D1C8: the item under the pointer the last time
int g_lastHoverItem = 0;

bool contains(const Common::Array<Movement *> &list, Movement *movement) {
	for (uint i = 0; i < list.size(); i++) {
		if (list[i] == movement)
			return true;
	}

	return false;
}

// 411ED0 and 411EE0: the handler of the scenes without one, the enter callback
int returnFalse(Command *cmd) {
	return 0;
}

bool returnTrue(Scene *scene, GameVar *var) {
	return true;
}

} // End of anonymous namespace

// ---- Settings (4015C0 to 4015F0) ----

void settings_setDetailLevel(int level) {
	g_detailLevel = level;
}

int settings_getDetailLevel() {
	return g_detailLevel;
}

int settings_getShowSubtitles() {
	return g_showSubtitles;
}

void settings_setShowSubtitles(int value) {
	g_showSubtitles = value;
}

// ---- Frame rate (409FD0, 40A090, 40A790) ----

// setFrameRate (409FD0): the period of a frame in ms, and 1000 / fps for the dt of the update
void setFrameRate(int fps) {
	// guard: the original divides by the fps without a test
	if (fps <= 0)
		return;

	g_framePeriod = 1000.0 / fps;
	g_frameMs = static_cast<int>(1000.0 / fps + 0.5);
}

// initTiming (40A090): the clock of the original is measured, the rate is 24
void initTiming() {
	setFrameRate(24);
}

// updateGame (40A790): a frame runs when a frame period has passed, or always with the throttle off
bool updateDue(uint32 elapsedMs) {
	return !g_frameThrottle || elapsedMs >= g_framePeriod;
}

// the original has no sleep: the pause of a pass is cut to the time left in the frame
uint32 passDelay(uint32 elapsedMs) {
	const double left = g_framePeriod - elapsedMs;

	if (!g_frameThrottle || left >= 5)
		return 5;

	return left > 1 ? static_cast<uint32>(left + 0.999) : 1;
}

// ---- The game: cursor, menu, cheats, message handler (401370 to 401910) ----

// game_cursorCallback (401370)
int game_cursorCallback(int *cursor, int objectId, CObject *arg3) {
	const int item = g_cursorHover ? getGameLoaderInventory()->onMouseMove(g_ngi->_mouseScreenPos) : 0;

	if (item) {
		*cursor = CURSOR_HAND;

		if (g_lastHoverItem != item) {
			sound_playById(SND_CMN_ITEM_HOVER, 0, 0, -1);
			g_lastHoverItem = item;
		}

		return 1;
	}

	int result = 0;

	if (g_sceneCursorCallback)
		result = g_sceneCursorCallback(cursor, objectId, arg3);

	g_lastHoverItem = 0;

	return result;
}

// game_openMenu (401550)
void game_openMenu() {
	g_ngi->_modalObject = new Menu();
}

// savetemp_arm (403B00, named ___setargv by IDA): message 111
void savetemp_arm() {
	g_autosaveArmed = true;
}

namespace {

// SAVEGAMES\savetemp.sav is the slot 10 (the menus use 0 to 8)
Common::String savetempName() {
	return g_ngi->getSaveStateName(10);
}

// a queue with the flag 1 that runs, other than the one given
bool otherFlaggedQueueRuns(const MessageQueue *except) {
	Common::Array<MessageQueue *> &list = *g_ngi->_globalMessageQueueList;

	for (uint i = 0; i < list.size(); i++) {
		MessageQueue *queue = list[i];

		if ((queue->getFlags() & 1) && queue != except && !queue->_isFinished)
			return true;
	}

	return false;
}

} // End of anonymous namespace

// messageQueueCallback1 (401450): the game is saved when no other queue with the flag 1 runs
void messageQueueCallback1(MessageQueue *queue, int par) {
	if (!g_autosaveArmed || par != 16)
		return;

	if (otherFlaggedQueueRuns(queue))
		return;

	if (g_ngi->_currentScene)
		g_ngi->_gameLoader->writeSavegame(g_ngi->_currentScene, savetempName().c_str(), "");
}

// savetemp_write (403B10): message 110
void savetemp_write(Command *cmd) {
	if (!g_autosaveArmed)
		return;

	g_autosaveArmed = false;

	// the queue of the message is the one that has a queue id (+16) equal to +68 of the command
	Common::Array<MessageQueue *> &list = *g_ngi->_globalMessageQueueList;

	for (uint i = 0; i < list.size(); i++) {
		MessageQueue *queue = list[i];

		if ((queue->getFlags() & 1) && queue->_listId != cmd->_parId && !queue->_isFinished)
			return;
	}

	if (g_ngi->_currentScene)
		g_ngi->_gameLoader->writeSavegame(g_ngi->_currentScene, savetempName().c_str(), "");
}

// cheat_typeKey (401600): the nine words, STUFF FASTER OHWAIT HELP GUBED KIL ILTER PERF DESTUFF
void cheat_typeKey(char key) {
	// 47A1A4: nine words of eight bytes
	static const char *const kCheatWords[] = {
		"STUFF", "FASTER", "OHWAIT", "HELP", "GUBED", "KIL", "ILTER", "PERF", "DESTUFF"
	};
	const int kCheatWordCount = ARRAYSIZE(kCheatWords);

	int word = g_cheatWord;
	int pos = g_cheatPos;

	for (;;) {
		if (word == -1) {
			int i = 0;

			while (i < kCheatWordCount && kCheatWords[i][0] != key)
				i++;

			if (i == kCheatWordCount)
				return;

			word = i;
			pos = 0;
			g_cheatWord = i;
			g_cheatPos = 0;
		}

		if (kCheatWords[word][pos] == key) {
			g_cheatPos = pos + 1;

			if (kCheatWords[word][pos + 1])
				return;

			break;
		}

		word = -1;
		pos = 0;
		g_cheatPos = 0;
		g_cheatWord = -1;
	}

	Inventory2 *inventory = getGameLoaderInventory();

	switch (word) {
	case 0: // STUFF: every item of the pool
		for (uint i = 0; i < inventory->getItemsPoolCount(); i++) {
			const int id = inventory->getInventoryPoolItemIdAtIndex(i);

			if (!inventory->getCountItemsWithId(id)) {
				inventory->addItem(id, 1);
				inventory->setItemExtra(id, 1);
			}
		}

		inventory->recalcItemPos();
		break;
	case 1: // FASTER
		g_frameThrottle = !g_frameThrottle;
		break;
	case 2: // OHWAIT: the game stands, the key SPACE makes a step
		g_ngi->_gamePaused = true;
		g_ngi->_flgGameIsRunning = false;
		break;
	case 3: { // HELP
		Command *cmd = new Command(0, kCmdMessage, MSG_HELP, 0, 0, 0, 1, 0, 0, 0);

		cmd->_excFlags |= 3;
		cmd->handle();
		break;
	}
	case 4: // GUBED
		g_debugMenu = !g_debugMenu;
		break;
	case 5: { // KIL: the item under the pointer goes
		const int item = inventory->onMouseMove(g_ngi->_mouseScreenPos);

		if (item) {
			inventory->removeItem(item, 1);
			inventory->recalcItemPos();
		}

		break;
	}
	case 6: // ILTER
		dbgFilter_setEnabled(&g_dbgFilter, !dbgFilter_isEnabled(&g_dbgFilter));
		break;
	case 7: { // PERF: the benchmark of the authors becomes the modal object on top
		PerfTest *perf = new PerfTest();

		perf->_parentObj = g_ngi->_modalObject;
		g_ngi->_modalObject = perf;
		break;
	}
	case 8: // DESTUFF: the items of STUFF go
		for (uint i = 0; i < inventory->getItemsPoolCount(); i++) {
			const int id = inventory->getInventoryPoolItemIdAtIndex(i);

			if (inventory->getItemExtra(id) & 1) {
				inventory->removeItem(id, 1);
				inventory->setItemExtra(id, 0);
			}
		}

		inventory->recalcItemPos();
		break;
	default:
		break;
	}

	g_cheatPos = 0;
	g_cheatWord = -1;
}

// game_messageHandler (401910): the message handler 4 of the game
int game_messageHandler(Command *cmd) {
	NGIEngine *e = g_ngi;
	Inventory2 *inventory = getGameLoaderInventory();
	bool process = true;

	// 4809D0: the input is off, clicks and keys are swallowed
	if (e->_inputDisabled) {
		if (cmd->_cmd != kCmdMessage) {
			process = false;
		} else {
			switch (cmd->_messageNum) {
			case kMsgLButtonDown:
			case kMsgLButtonUp:
			case kMsgKeyDown:
			case 106:
				cmd->_cmd = kCmdNone;
				break;
			default:
				break;
			}
		}
	}

	if (process && cmd->_cmd == kCmdMessage) {
		switch (cmd->_messageNum) {
		case kMsgLButtonDown:
			if (g_inventoryScene) {
				if (inventory->onMouseLKeyDown(cmd))
					cmd->_cmd = kCmdNone;
			}

			break;
		case kMsgUpdate:
			music_tick();

			if (g_autoScreenshot)
				g_system->saveScreenshot();

			break;
		case kMsgKeyDown:
			cheat_typeKey(static_cast<char>(cmd->_param));

			switch (cmd->_param) {
			case kVkEscape:
				if (e->_currentScene && !e->_modalObject && g_loadingScene != e->_currentScene) {
					inventory->unselectItem(false);
					game_openMenu();
					cmd->_cmd = kCmdNone;
				}

				break;
			case kVkSpace:
				if (e->_currentScene) {
					DialogController *dialog = e->_currentScene->_dialogs;

					if (dialog)
						dialog->stopTalk(0);
				}

				break;
			case kVkI:
				if (inventory->getIsInventoryOut()) {
					inventory->setIsLocked(false);
					inventory->slideIn(); // Inventory_slideOut (442490): the IDB names are crossed
				} else if (!inventory->getIsLocked()) {
					inventory->slideOut(); // Inventory_slideIn (442530)
					inventory->setIsLocked(true);
				}

				break;
			case kVkF11:
				g_autoScreenshot = !g_autoScreenshot;
				cmd->_cmd = kCmdNone;
				break;
			case kVkF12:
				g_system->saveScreenshot();
				cmd->_cmd = kCmdNone;
				break;
			case kVkOemSemicolon:
				if (dbgFilter_isEnabled(&g_dbgFilter))
					dbgFilter_setBackgroundSounds(&g_dbgFilter, !dbgFilter_getBackgroundSounds(&g_dbgFilter));

				break;
			case kVkOemOpenBracket:
				if (dbgFilter_isEnabled(&g_dbgFilter))
					dbgFilter_selectPrev(&g_dbgFilter);

				break;
			case kVkOemCloseBracket:
				if (dbgFilter_isEnabled(&g_dbgFilter))
					dbgFilter_selectNext(&g_dbgFilter);

				break;
			case kVkOemQuote:
				if (dbgFilter_isEnabled(&g_dbgFilter))
					dbgFilter_selectObject(&g_dbgFilter, e->_currentScene->findAniObjectAtPos(e->_mouseVirtX, e->_mouseVirtY));

				break;
			default:
				break;
			}

			break;
		case kMsgRButtonDown2004:
			if (inventory->getSelectedItemId()) {
				inventory->unselectItem(false);
				cmd->_cmd = kCmdNone;
			}

			break;
		case MSG_SAVETEMP_WRITE:
			savetemp_write(cmd);
			break;
		case MSG_SAVETEMP_ARM:
			savetemp_arm();
			break;
		default:
			break;
		}
	}

	if (cmd->_cmd == 56 || cmd->_cmd == 57) {
		inventory->recalcItemPos();
		return 1;
	}

	// the sound of an object in the sc_31 in a band of Tihon is another one
	if (e->_currentScene && e->_currentScene->_sceneId == SC_31 && cmd->_cmd == kCmdSound && g_tihonAni
			&& g_tihonAni->pivotY() >= 291 && g_tihonAni->pivotY() <= 459)
		cmd->_messageNum = SND_SC31_ITEM;

	return 0;
}

// ---- Preload (401DE0 to 402520) ----

// gameVars_resetTopValues (401DE0): the value of every top level child of the game var is 0
void gameVars_resetTopValues() {
	GameVar *var = g_ngi->_gameLoader->_gameVar;

	for (GameVar *child = var ? var->_subVars : nullptr; child; child = child->_nextVarObj)
		child->_value.intValue = 0;
}

// preload_init (401E00): the movements and the sounds that the PRELOAD var keeps loaded
void preload_init() {
	GameLoader *loader = g_ngi->_gameLoader.get();
	GameVar *preload = subVar(GameLoader_getUserDataVar(), "PRELOAD");

	// guard: the original reads the children of a node that may not exist
	if (!preload)
		return;

	for (GameVar *item = preload->_subVars; item; item = item->_nextVarObj) {
		if (!strcmp(item->_varName.c_str(), "ANI")) {
			AniObject *ani = GameLoader_findGlobalAniById(loader, getAttrAsInt(item, "id"));

			if (!ani)
				continue;

			for (GameVar *child = item->_subVars; child; child = child->_nextVarObj) {
				Movement *movement = ani->getMovement(static_cast<int16>(getAttrAsInt(child, "id")));

				if (movement) {
					movement->load();
					preloadLists()._keptMovements.push_back(movement);
				}
			}
		} else if (!strcmp(item->_varName.c_str(), "SOUND")) {
			PSound *sound = sound_findById(getAttrAsInt(item, "id"));

			// guard: the original calls the sound without a test
			if (sound) {
				sound->updateVolume();
				preloadLists()._keptSounds.push_back(sound);
			}
		}
	}
}

// preload_unloadAniMovements (402410): the movements of the animation that are not kept
void preload_unloadAniMovements(AniObject *ani) {
	// guard: the animation may not exist
	if (!ani)
		return;

	for (uint i = 0; i < ani->_movements.size(); i++) {
		if (!contains(preloadLists()._keptMovements, ani->_movements[i]))
			ani->_movements[i]->unload();
	}
}

// preload_unloadUnused (402490)
void preload_unloadUnused() {
	for (uint i = 0; i < preloadLists()._loadedMovements.size(); i++)
		preloadLists()._loadedMovements[i]->unload();

	preloadLists()._loadedMovements.clear();

	preload_unloadAniMovements(g_alesha);
	preload_unloadAniMovements(g_tihonAni);
	preload_unloadAniMovements(GameLoader_findGlobalAniById(g_ngi->_gameLoader.get(), ANI_HORSE));

	// preload_unloadSounds (402450) for every list: the sounds that are not kept are freed
	soundLists_freeExcept(preloadLists()._keptSounds);
}

// movement_loadTracked (404BC0): loaded now, unloaded by preload_unloadUnused
void movement_loadTracked(AniObject *ani, int movementId) {
	if (!ani)
		return;

	Movement *movement = ani->getMovement(static_cast<int16>(movementId));

	if (!movement)
		return;

	if (!contains(preloadLists()._loadedMovements, movement) && !contains(preloadLists()._keptMovements, movement)) {
		movement->load();
		preloadLists()._loadedMovements.push_back(movement);
	}
}

// scene_preloadMovements (402520): the movements of the interactions and dialogs of the scene
void scene_preloadMovements(int sceneId) {
	InteractionController::InteractionList &interacts = getGameLoaderInteractionController()->interactions();

	// the leading run of the list that belongs to the scene
	for (InteractionController::InteractionList::iterator it = interacts.begin(); it != interacts.end() && (*it)->_sceneId == sceneId; ++it) {
		MessageQueue *queue = (*it)->_messageQueue;

		if (!queue)
			continue;

		for (uint j = 0; j < queue->getCount(); j++) {
			Command *cmd = queue->getCommandByIndex(j);

			if (cmd->_cmd != kCmdStartMovement)
				continue;

			AniObject *ani = nullptr;

			if (static_cast<int16>(cmd->_parentId) == ANI_ALESHA)
				ani = g_alesha;
			else if (static_cast<int16>(cmd->_parentId) == ANI_TIHON)
				ani = g_tihonAni;

			movement_loadTracked(ani, static_cast<int16>(cmd->_messageNum));
		}
	}

	Scene *scene = g_ngi->findSceneEnsureLoaded(sceneId);
	DialogController *dialog = scene ? scene->_dialogs : nullptr;

	if (dialog) {
		for (uint i = 0; i < dialog->getPartList().size(); i++) {
			DialogPart *part = dialog->getPartList()[i];
			AniObject *ani = nullptr;

			if (part->_aniId == ANI_ALESHA)
				ani = g_alesha;
			else if (part->_aniId == ANI_TIHON)
				ani = g_tihonAni;
			else if (part->_aniId == ANI_HORSE && g_horse)
				ani = g_horse->_ani;

			if (!ani)
				continue;

			movement_loadTracked(ani, part->_movementId);

			if (ani->_id == ANI_HORSE && g_horse) {
				int16 appear;
				int16 fade;

				if (g_horse->getAppearFadeIds(part->_movementId, appear, fade)) {
					movement_loadTracked(ani, appear);
					movement_loadTracked(ani, fade);
				}
			}
		}
	}

	// guard: the scene may have no sounds
	if (scene && static_cast<PopScene *>(scene)->_sounds)
		SoundList_updateVolume(static_cast<PopScene *>(scene)->_sounds);
}

// ---- Start, new game, end (401FE0, 402260, 402370) ----

namespace {

// updateScreen (408FC0): the frame callback of the scene, then the overlay of the debug filter
int updateScreenCallback() {
	if (g_sceneFrameCallback)
		g_sceneFrameCallback();

	dbgFilter_draw(&g_dbgFilter);

	return 1;
}

} // End of anonymous namespace

// loadGam (401FE0) and the start of WinMain; boot: --boot-param scene, -1 for a save
bool load(int boot) {
	NGIEngine *e = g_ngi;

	loadVolumeFromRegistry();
	debugFont_load();
	initSound();
	initTiming();

	e->_gameLoader.reset(e->_game->createGameLoader());

	if (!GameLoader_loadXml(e->_gameLoader.get(), e->getGameFile()))
		return false;

	gameVars_resetTopValues();
	addMessageHandlerByIndex(game_messageHandler, 0, 4);
	e->_inventory2 = getGameLoaderInventory();
	e->_inventory2->recalcItemPos();

	e->_gameLoader->_preloadCallback = Popovich::preloadCallback;
	e->_updateScreenCallback = updateScreenCallback;

	GameLoader_addGlobalAni(e->_gameLoader.get(), SC_COMMON, ANI_ALESHA, 1);
	GameLoader_addGlobalAni(e->_gameLoader.get(), SC_COMMON, ANI_TIHON, 1);
	GameLoader_addGlobalAni(e->_gameLoader.get(), SC_COMMON, ANI_HORSE, 1);

	Scene *common = e->findScene(SC_COMMON);

	g_alesha = common->findAniObjectByCopy(ANI_ALESHA, -1);
	g_tihonAni = common->findAniObjectByCopy(ANI_TIHON, -1);

	g_tihon = new Tihon();
	tihon_ctor(g_tihon);
	g_hintButton = new HintButton();
	hintButton_ctor(g_hintButton);

	CursorController_setCursorCallback(inputController(e->_gameLoader.get()), game_cursorCallback);
	e->getGameLoaderInputController()->setCursorMode(false);
	preload_init();

	if (boot == -1)
		return true;

	// --boot-param=N starts in the scene N with the entrance N (a debugging aid of the engine)
	const int scene = boot > 0 ? boot : (e->_flgPlayIntro ? SC_MAINMENU : SC_11);
	const int entrance = boot > 0 ? boot : (e->_flgPlayIntro ? SC_MAINMENU : QU_SC11_BEGIN);

	e->_gameLoader->loadScene(scene);
	e->_gameLoader->setScene(scene, entrance);

	return true;
}

// game_newGame (402260): the state of a new game, then SC_11 at the start
bool game_newGame() {
	NGIEngine *e = g_ngi;
	GameLoader *loader = e->_gameLoader.get();

	clearGlobalMessageQueueList();
	clearMessages();
	gameVars_resetTopValues();

	if (e->_currentScene) {
		GameLoader_detachGlobalAnis(loader);
		loader->unloadScene(e->_currentScene->_sceneId);
		e->_currentScene = nullptr;
	}

	loader->restoreDefPicAniInfos();
	GameLoader_freeSc2Extra(loader);
	getGameLoaderInventory()->removeAllItems();
	getGameLoaderInventory()->recalcItemPos();
	loader->loadScene(SC_11);
	loader->setScene(SC_11, QU_SC11_BEGIN);

	return e->_currentScene != nullptr;
}

bool restartGame() {
	return game_newGame();
}

// game_free (402370): the engine deletes the modal object before
void GameLoader_freeMem() {
	NGIEngine *e = g_ngi;

	e->setCursor(0);

	// the loader's own state is freed before its destructor (443F90)
	if (e->_gameLoader)
		GameLoader_dtor_(e->_gameLoader.get());

	e->_gameLoader.reset();

	if (g_tihon) {
		tihon_dtor(g_tihon);
		delete g_tihon;
		g_tihon = nullptr;
	}

	delete g_horse;
	g_horse = nullptr;

	delete g_preload;
	g_preload = nullptr;

	if (g_hintButton) {
		hintButton_dtor(g_hintButton);
		delete g_hintButton;
		g_hintButton = nullptr;
	}

	e->_currentScene = nullptr;
}

// 4013F0: the factory of the scenes; Scene_ctorFromArchive (42CE00) is the loader's
Scene *createSceneObject(int sceneId) {
	return new PopScene();
}

// the cursor is updated by CursorController, which calls game_cursorCallback
void updateCursorCommon() {
}

// ---- doSetScene (402690) ----

namespace {

// A case of doSetScene: the functions of the scene, initScene takes the entrance for four scenes
// the scene functions of credits_create (422C50) and intro_playIntro1 (423440) take no arguments
void creditsInit(Scene *scene) {
	credits_create();
}

void introInit(Scene *scene) {
	intro_playIntro1();
}

struct SceneCase {
	int _id;
	const char *_name;
	void (*_initScene)(Scene *scene);
	void (*_initSceneEntrance)(Scene *scene, const Entrance &entrance);
	int (*_handler)(Command *cmd);
	int (*_cursor)(int *cursor, int objectId, CObject *arg3);
	void (*_frame)();
	bool _enter; // the enter callback 411EE0 is set
};

const SceneCase kSceneCases[] = {
	{ 313, "SC_37", scene37_initScene, nullptr, scene37_handler, nullptr, scene37_update, true },
	{ 383, "SC_21", nullptr, scene21_initScene, sceneHandler21, scene21_cursorCallback, scene21_flickerLights, true },
	{ 503, "SC_22", scene22_initScene, nullptr, sceneHandler22, nullptr, scene22_flickerLights, true },
	{ 565, "SC_23", scene23_initScene, nullptr, sceneHandler23, scene23_updateCursor, scene23_update, true },
	{ 613, "SC_24", nullptr, nullptr, returnFalse, nullptr, nullptr, true },
	{ 630, "SC_25", nullptr, scene25_initScene, scene25_handler, nullptr, scene25_update, true },
	{ 696, "SC_31", scene31_initScene, nullptr, scene31_handler, scene31_updateCursor, scene31_updateScreen, true },
	{ 818, "SC_32", scene32_initScene, nullptr, scene32_handler, nullptr, nullptr, true },
	{ 846, "SC_35", scene35_initScene, nullptr, scene35_handler, nullptr, scene35_update, true },
	{ 915, "SC_33", scene33_initScene, nullptr, scene33_handler, scene33_updateCursor, nullptr, true },
	{ 941, "SC_34", scene34_initScene, nullptr, scene34_handler, scene34_updateCursor, nullptr, true },
	{ 1244, "SC_36", scene36_initScene, nullptr, scene36_handler, nullptr, scene36_flickerLight, true },
	{ 1292, "SC_51", scene51_initScene, nullptr, scene51_handler, scene51_updateCursor, scene51_flickerLights, true },
	{ 1299, "SC_52", scene52_initScene, nullptr, scene52_handler, nullptr, scene52_flickerLights, true },
	{ 1379, "SC_53", scene53_initScene, nullptr, scene53_handler, nullptr, scene53_flickerLights, true },
	{ 1456, "SC_61", nullptr, scene61_initScene, scene61_handler, nullptr, nullptr, false },
	{ 1489, "SC_62", scene62_initScene, nullptr, scene62_handler, nullptr, nullptr, false },
	{ 1586, "SC_63", scene63_initScene, nullptr, scene63_handler, nullptr, nullptr, false },
	{ 1607, "SC_64", scene64_initScene, nullptr, sceneHandler64, nullptr, nullptr, false },
	{ 1662, "SC_65", nullptr, scene65_initScene, scene65_handler, scene65_updateCursor, nullptr, false },
	{ 2463, "SC_CREDITS", creditsInit, nullptr, returnFalse, nullptr, nullptr, false },
	{ 5093, "SC_41", nullptr, scene41_initScene, scene41_handler, nullptr, nullptr, true },
	{ 5125, "SC_15", scene15_initScene, nullptr, sceneHandler15, nullptr, nullptr, true },
	{ 5181, "SC_16", scene16_initScene, nullptr, sceneHandler16, nullptr, nullptr, true },
	{ 5183, "SC_12", scene12_initScene, nullptr, sceneHandler12, nullptr, scene12_update, true },
	{ 5260, "SC_17", scene17_initScene, nullptr, sceneHandler17, nullptr, scene17_update, true },
	{ 5292, "SC_45", scene45_initScene, nullptr, scene45_handler, keg_updateCursor, nullptr, true },
	{ 5293, "SC_46", scene46_initScene, nullptr, scene46_handler, scene46_updateCursor, scene46_updateArrows, true },
	{ 5299, "SC_13", scene13_initScene, nullptr, sceneHandler13, scene13_cursorCallback, scene13_update, true },
	{ 5381, "SC_42", scene42_initScene, nullptr, scene42_handler, nullptr, nullptr, true },
	{ 5457, "SC_43", scene43_initScene, nullptr, scene43_handler, keg_updateCursor, nullptr, true },
	{ 5496, "SC_44", scene44_initScene, nullptr, scene44_handler, keg_updateCursor, scene44_fadeBearSmoke, true },
	{ 5517, "SC_47", scene47_initScene, nullptr, sceneHandler47, keg_updateCursor, scene47_update, true },
	{ 5815, "SC_48", scene48_initScene, nullptr, sceneHandler48, scene48_saveCursor, nullptr, true },
	{ 5882, "SC_68", scene68_initScene, nullptr, scene68_handleMessage, scene68_updateCursor, scene68_tick, false },
	{ 5913, "SC_67", scene67_initScene, nullptr, scene67_handler, scene67_updateCursor, nullptr, false },
	{ 6087, "SC_11", scene11_initScene, nullptr, sceneHandler11, nullptr, nullptr, true },
	{ 6699, "SC_14", scene14_initScene, nullptr, sceneHandler14, nullptr, nullptr, true },
	{ 10002, "SC_MAINMENU", introInit, nullptr, intro_messageHandler, uiScreen_initRuntimeStruct, nullptr, false }
};

} // End of anonymous namespace

// doSetScene (402690); 301 (SC_TEST, the test scene of the authors) has no case here
bool doSetScene(const Entrance &entrance) {
	NGIEngine *e = g_ngi;
	Scene *scene = e->findScene(entrance._sceneId);

	if (!scene)
		return false;

	scene_preloadMovements(entrance._sceneId);

	// guard: the original writes into the dialog controller of the scene without a test
	DialogController *dialog = scene->_dialogs;

	if (dialog)
		dialog->setRender(settings_getShowSubtitles());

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

	g_scrollSpeed = 6;
	e->_gameLoader->loadScene(SC_INV);
	getGameLoaderInventory()->recalcItemPos();

	g_inventoryScene = getGameLoaderInventory()->getScene();
	e->_inventoryScene = g_inventoryScene;

	Scene *previous = e->_currentScene;

	e->_currentScene = scene;

	if (g_alesha) {
		g_heroAni = g_alesha;
		e->_gameLoader->_heroId = g_alesha->_id;
		CursorController_setScene(inputController(e->_gameLoader.get()), scene->_sceneId);

		MctlCompound *compound = getSc2MctlCompoundBySceneId(entrance._sceneId);

		// guard: the original calls the controller without a test
		if (compound) {
			compound->initMctlGraph();
			compound->attachObject(g_alesha);
			compound->activate();
		}

		getGameLoaderInteractionController()->enable();
		setInputDisabled(false);
	} else {
		g_heroAni = nullptr;
	}

	e->_currentScene = previous;

	scene_showPictures(scene, true);
	scene_setDetailLevel(scene, settings_getDetailLevel());

	for (uint i = 0; i < scene->_aniObjects.size(); i++)
		scene->_aniObjects[i]->setFlags(scene->_aniObjects[i]->_flags & 0xFE7F);

	// guard: the original sets the scale of Alesha and Tihon and the flags of Tihon without a test
	if (g_alesha)
		g_alesha->_scale = 1.0;

	if (g_tihonAni) {
		g_tihonAni->_scale = 1.0;
		g_tihonAni->_objectFlags |= 0x100;
	}

	removeMessageHandler(2, -1);
	g_sceneFrameCallback = nullptr;

	// 47D1D8 (the var of the scene) is always 0 here: common_returnFalse
	GameVar *sceneVar = nullptr;

	GameVar *musicVar = subVar(GameLoader_getUserDataVar(), "MUSIC");

	music_load(musicVar ? musicVar->getChildByAttrInt("nIdScene", scene->_sceneId) : nullptr);

	for (uint i = 0; i < ARRAYSIZE(kSceneCases); i++) {
		const SceneCase &item = kSceneCases[i];

		if (item._id != entrance._sceneId)
			continue;

		if (item._initScene)
			item._initScene(scene);
		else if (item._initSceneEntrance)
			item._initSceneEntrance(scene, entrance);

		scene->initObjectCursors(item._name);
		addMessageHandler(item._handler, 2);
		g_sceneCursorCallback = item._cursor;

		if (item._enter)
			g_sceneEnterCallback = returnTrue;

		g_sceneFrameCallback = item._frame;
		break;
	}

	if (getAttr(sceneVar, "fps"))
		setFrameRate(getAttrAsInt(sceneVar, "fps"));

	if (g_sceneEnterCallback)
		g_sceneEnterCallback(scene, sceneVar);

	dbgFilter_setScene(&g_dbgFilter, scene);

	return true;
}

// preloadCallback (403870): the loading screen; percent 0 starts it, 50 is the middle, 100 the end
bool preloadCallback(WinPreloadItem &pre, int percent) {
	NGIEngine *e = g_ngi;

	if (percent) {
		if (e->_currentScene && g_loadingScene != e->_currentScene && e->_currentScene->_sceneId != pre.preloadId1) {
			e->_gameLoader->unloadScene(e->_currentScene->_sceneId);
			e->_currentScene = nullptr;
		}

		if (percent == 50)
			preload_unloadUnused();

		// guard: the loading scene is made by the call with 0
		if (!g_loadingScene)
			return true;

		AniObject *progress = g_loadingScene ? g_loadingScene->findAniObjectByCopy(ANI_LDR_PROGRESS, -1) : nullptr;

		if (progress && progress->currMovement()) {
			Movement *mov = progress->currMovement();
			const uint frames = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();

			mov->setCurFrame(percent * (frames - 1) / 100);
		}

		e->_currentScene = g_loadingScene;
		g_loadingScene->render();
		e->_system->updateScreen();

		return true;
	}

	if (!g_loadingScene)
		g_loadingScene = e->findSceneEnsureLoaded(SC_LDR);

	AniObject *progress = g_loadingScene->findAniObjectByCopy(ANI_LDR_PROGRESS, -1);

	if (progress) {
		Scene *old = e->_currentScene;

		e->_currentScene = g_loadingScene;
		progress->setStatic(ST_LDR_PROGRESS);
		e->_currentScene = old;
		progress->startMovement(MV_LDR_PROGRESS, 0, -1);
	}

	Scene *old = e->_currentScene;

	e->_currentScene = g_loadingScene;
	g_loadingScene->render();
	e->_system->updateScreen();
	e->_currentScene = old;

	soundLists_fadeOutAndStop(0xAA);

	g_sceneCursorCallback = nullptr;
	g_sceneEnterCallback = nullptr;
	g_sceneFrameCallback = nullptr;
	e->_sceneRect.translate(-e->_sceneRect.left, -e->_sceneRect.top);

	return true;
}

// ---- Scenes: pictures, detail level, backdrops (404380 to 404C10) ----

// scene_showPictures (404380): the pictures but the first (the background) are shown or hidden
void scene_showPictures(Scene *scene, bool show) {
	for (uint i = 1; i < scene->_pictureObjects.size(); i++) {
		PictureObject *picture = scene->_pictureObjects[i];

		if (show)
			picture->setFlags(picture->_flags | 4);
		else
			picture->setFlags(picture->_flags & 0xFFFB);
	}
}

// AniObject_hitTestAlpha (4044A0): the alpha of the texture of the animation at the point
bool AniObject_hitTestAlpha(AniObject *ani, int x, int y) {
	Texture *texture = ani->currMovement() ? ani->currMovement()->_curPhase->getTexture() : ani->currStatics()->getTexture();
	const Common::Point pos = ani->getPos();
	const Common::Point someXY = ani->getSomeXY();

	return texture->isPixelOpaqueAtPos(x + texture->_x - pos.x + someXY.x, texture->_y - pos.y + someXY.y + y);
}

// scene_setDetailLevel (404650): the objects of the group of the level are shown, the others hidden
void scene_setDetailLevel(Scene *scene, int level) {
	for (uint i = 0; i < scene->_pictureObjects.size(); i++) {
		PictureObject *picture = scene->_pictureObjects[i];
		const uint flags = picture->_objectFlags;

		if ((flags & 0xF00000) == 0 || level == static_cast<int>((flags >> 20) & 0xF)) {
			if (level == static_cast<int>((flags >> 20) & 0xF) && !(picture->_flags & 4))
				picture->setFlags(picture->_flags | 4);
		} else {
			picture->_flags &= ~4;
		}
	}

	for (uint i = 0; i < scene->_aniObjects.size(); i++) {
		AniObject *ani = scene->_aniObjects[i];
		const uint flags = ani->_objectFlags;

		if ((flags & 0xF00000) == 0 || level == static_cast<int>((flags >> 20) & 0xF)) {
			if (level == static_cast<int>((flags >> 20) & 0xF) && !(ani->_flags & 4))
				ani->setFlags(ani->_flags | 4);
		} else {
			ani->hide();
		}
	}

	const int lowSceneId = static_cast<PopScene *>(scene)->_lowDetailId;

	if (lowSceneId) {
		if (level == 1)
			scene_loadBackgroundTiles(scene->_sceneId, lowSceneId);
		else if (level == 2)
			scene_loadBackgroundTiles(scene->_sceneId, scene->_sceneId);
	}
}

// scene_loadBackgroundTiles (404740): the tiles of the low detail scene, or of the scene
void scene_loadBackgroundTiles(int sceneId, int lowSceneId) {
	Scene *scene = g_ngi->findSceneEnsureLoaded(sceneId);

	if (sceneId != lowSceneId) {
		scene->adoptGrid(g_ngi->findSceneEnsureLoaded(lowSceneId));
		g_ngi->_gameLoader->unloadScene(lowSceneId);
		return;
	}

	static_cast<PopScene *>(scene)->restoreLibHandle();

	const Dims grid = scene->getGridSize();

	for (int x = 0; x < grid.x; x++) {
		int tile = x;

		for (int y = 0; y < grid.y; y++) {
			scene->setBigPicture(new BigPicture(Common::Path(genSceneAssetPath(scene->_sceneId, tile))), x, y);
			tile += grid.x;
		}
	}
}

// pixel_average (4048C0): per channel average of two 0RGB pixels
uint32 pixel_average(uint32 a, uint32 b) {
	const uint32 blue = ((b & 0xFF) + (a & 0xFF)) >> 1;
	const uint32 green = (((b >> 8) & 0xFF) + ((a >> 8) & 0xFF)) >> 1;
	const uint32 red = (((b >> 16) & 0xFF) + ((a >> 16) & 0xFF)) >> 1;

	return ((green | (red << 8)) << 8) | blue;
}

// image_scaleDown (404910): a 2x2 box average of the source pixels
void image_scaleDown(DibImage &dst, const DibImage &src, double factor) {
	const int width = src._width;
	const int height = src._height;
	const int dstWidth = static_cast<int>(width * factor);
	const int dstHeight = static_cast<int>(height * factor);

	dst._width = dstWidth;
	dst._height = dstHeight;
	dst._pixels.resize(MAX(0, dstWidth) * MAX(0, dstHeight));

	// guard: the original reads one pixel past the last row and column
	auto pixel = [&src](int index) -> uint32 {
		return index >= 0 && index < static_cast<int>(src._pixels.size()) ? src._pixels[index] : 0;
	};

	uint index = 0;

	for (int y = 0; y < dstHeight; y++) {
		const int row = static_cast<int>(y / factor);
		const int top = width * row;
		const int bottom = width * (row + 1);

		for (int x = 0; x < dstWidth; x++) {
			const int column = static_cast<int>(x / factor);
			const uint32 upper = pixel_average(pixel(top + column), pixel(top + column + 1));
			const uint32 lower = pixel_average(pixel(column + bottom), pixel(column + bottom + 1));

			dst._pixels[index++] = pixel_average(upper, lower);
		}
	}
}

// dib_scale (404A30): false for an image that is no DIB
bool dib_scale(DibImage &dst, const DibImage &src, double factor) {
	if (src._pixels.empty())
		return false;

	image_scaleDown(dst, src, factor);
	return true;
}

// The screen as a 32 bit image 0xAARRGGBB, whatever the format of the screen is
static void screen_toDib(DibImage &image) {
	const Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;

	image._width = surface.w;
	image._height = surface.h;
	image._pixels.resize(surface.w * surface.h);

	for (int y = 0; y < surface.h; y++) {
		for (int x = 0; x < surface.w; x++) {
			uint32 pixel;

			if (surface.format.bytesPerPixel == 4)
				pixel = *reinterpret_cast<const uint32 *>(surface.getBasePtr(x, y));
			else
				pixel = *reinterpret_cast<const uint16 *>(surface.getBasePtr(x, y));

			byte a, r, g, b;

			surface.format.colorToARGB(pixel, a, r, g, b);
			image._pixels[y * surface.w + x] = b | (g << 8) | (r << 16) | (static_cast<uint32>(a) << 24);
		}
	}
}

// the rows of an image in the other order
static void image_flipRows(DibImage &image) {
	for (int y = 0; y < image._height / 2; y++) {
		for (int x = 0; x < image._width; x++)
			SWAP(image._pixels[y * image._width + x], image._pixels[(image._height - 1 - y) * image._width + x]);
	}
}

// screen_makeThumbnail (404B00): the frame scaled by 0.14, 112x84 of 800x600
void screen_makeThumbnail(DibImage &result) {
	DibImage frame;

	// the frame is a 32 bit image; the channels of a pixel are averaged one by one
	screen_toDib(frame);

	// the DIB of vrtGetCmp has the bottom row first and dib_scale takes the rows in that order
	image_flipRows(frame);
	dib_scale(result, frame, static_cast<float>(0.14));
	image_flipRows(result);
}

// Texture_ctorFromBitmap (42A270): the pixels of an image as a 32 bit bitmap
static Bitmap *bitmapFromDib(const DibImage &image) {
	Bitmap *bitmap = new Bitmap();

	bitmap->_x = 0;
	bitmap->_y = 0;
	bitmap->_width = image._width;
	bitmap->_height = image._height;
	bitmap->_type = kBitmapTypeARGB32;
	bitmap->_dataSize = 4 * image._width * image._height;
	bitmap->_surface = new Graphics::ManagedSurface();
	bitmap->_surface->create(image._width, image._height, Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24));

	for (int y = 0; y < image._height; y++)
		memcpy(bitmap->_surface->getBasePtr(0, y), &image._pixels[y * image._width], 4 * image._width);

	return bitmap;
}

// menu_makeBackdrop (404C10): the scene darkened to half, with the picture, as background
void menu_makeBackdrop(Scene *scene, const DibImage *picture) {
	DibImage screen;

	g_ngi->_currentScene->render();
	screen_toDib(screen);

	for (uint i = 0; i < screen._pixels.size(); i++) {
		const uint32 pixel = screen._pixels[i];
		const uint32 blue = static_cast<uint8>(static_cast<int>((pixel & 0xFF) * 0.5));
		const uint32 green = static_cast<uint8>(static_cast<int>(((pixel >> 8) & 0xFF) * 0.5));
		const uint32 red = static_cast<uint8>(static_cast<int>(((pixel >> 16) & 0xFF) * 0.5));

		screen._pixels[i] = blue | (green << 8) | (red << 16) | 0xFF000000;
	}

	if (picture) {
		const int x0 = (screen._width - picture->_width) / 2;
		const int y0 = (screen._height - picture->_height) / 2;

		for (int y = y0; y < y0 + picture->_height; y++) {
			for (int x = x0; x < x0 + picture->_width; x++) {
				const uint32 pixel = picture->_pixels[(y - y0) * picture->_width + (x - x0)];

				if (pixel & 0xFF000000)
					screen._pixels[x + y * screen._width] = pixel;
			}
		}
	}

	BigPicture *texture = new BigPicture(bitmapFromDib(screen));

	texture->setFlag1(true);
	scene->setBigPictureGrid(1, 1);
	scene->setBigPicture(texture, 0, 0);
}

// ---- Debug object filter (406070 to 406420), cheat ILTER ----

DbgFilter g_dbgFilter;
FontInfo g_debugFont;

// dbgFilter_messageHandler (406070)
int dbgFilter_messageHandler(Command *cmd) {
	return dbgFilter_filter(&g_dbgFilter, cmd);
}

// dbgFilter_setEnabled (4060E0): the handler 10 swallows the sounds of the other objects
void dbgFilter_setEnabled(DbgFilter *filter, bool enabled) {
	filter->_enabled = enabled;

	if (enabled)
		addMessageHandlerByIndex(dbgFilter_messageHandler, 0, 10);
	else
		removeMessageHandler(10, -1);
}

// dbgFilter_selectNext (406110)
void dbgFilter_selectNext(DbgFilter *filter) {
	const Common::Array<AniObject *> &list = filter->_scene->_aniObjects;

	// guard: the scene may have no animation
	if (list.empty()) {
		dbgFilter_updateName(filter);
		return;
	}

	if (!filter->_selectedId) {
		filter->_selectedId = static_cast<uint16>(list[0]->_id);
		dbgFilter_updateName(filter);
		return;
	}

	uint next = 0;

	for (;;) {
		AniObject *current = list[next++];
		bool more = next < list.size();

		if (static_cast<uint16>(current->_id) == filter->_selectedId) {
			if (!more) {
				filter->_selectedId = static_cast<uint16>(list[0]->_id);
				break;
			}

			filter->_selectedId = static_cast<uint16>(list[next++]->_id);
			more = next < list.size();
		}

		if (!more)
			break;
	}

	dbgFilter_updateName(filter);
}

// dbgFilter_selectPrev (406190): the same from the tail of the list
void dbgFilter_selectPrev(DbgFilter *filter) {
	const Common::Array<AniObject *> &list = filter->_scene->_aniObjects;

	// guard: the scene may have no animation
	if (list.empty()) {
		dbgFilter_updateName(filter);
		return;
	}

	const int last = static_cast<int>(list.size()) - 1;

	if (!filter->_selectedId) {
		filter->_selectedId = static_cast<uint16>(list[last]->_id);
		dbgFilter_updateName(filter);
		return;
	}

	int next = last;

	for (;;) {
		AniObject *current = list[next--];
		bool more = next >= 0;

		if (static_cast<uint16>(current->_id) == filter->_selectedId) {
			if (!more) {
				filter->_selectedId = static_cast<uint16>(list[last]->_id);
				break;
			}

			filter->_selectedId = static_cast<uint16>(list[next--]->_id);
			more = next >= 0;
		}

		if (!more)
			break;
	}

	dbgFilter_updateName(filter);
}

// dbgFilter_setBackgroundSounds (406210)
void dbgFilter_setBackgroundSounds(DbgFilter *filter, int value) {
	filter->_backgroundSounds = value;
}

// dbgFilter_filter (406220): swallows the sounds of the objects other than the selected one
bool dbgFilter_filter(DbgFilter *filter, Command *cmd) {
	if (!filter->_enabled || cmd->_cmd != kCmdSound || !(cmd->_z & 1))
		return false;

	if (filter->_selectedId) {
		const int id = cmd->_sceneClickX;

		if (id != filter->_selectedId && id) {
			cmd->_cmd = kCmdNone;
			return true;
		}
	}

	if (cmd->_sceneClickX || filter->_backgroundSounds)
		return false;

	cmd->_cmd = kCmdNone;
	return true;
}

// dbgFilter_setScene (406360)
void dbgFilter_setScene(DbgFilter *filter, Scene *scene) {
	filter->_scene = scene;
}

// dbgFilter_updateName (406370)
void dbgFilter_updateName(DbgFilter *filter) {
	AniObject *ani = filter->_selectedId ? filter->_scene->findAniObjectByCopy(filter->_selectedId, -1) : nullptr;

	Common::strlcpy(filter->_name, ani ? ani->getName().c_str() : "", sizeof(filter->_name));
}

bool dbgFilter_isEnabled(const DbgFilter *filter) {
	return filter->_enabled != 0;
}

int dbgFilter_getBackgroundSounds(const DbgFilter *filter) {
	return filter->_backgroundSounds;
}

// dbgFilter_selectObject (406420)
void dbgFilter_selectObject(DbgFilter *filter, AniObject *ani) {
	filter->_selectedId = ani ? static_cast<uint16>(ani->_id) : 0;
	dbgFilter_updateName(filter);
}

// initVideo (409E30): FONT01.EFT with the colour 0xFF0000 is the font of the debug texts (47E7E8)
void debugFont_load() {
	const byte *file = loadFileRaw(Common::Path("FONT01.EFT"));

	// guard: the original does not test the file
	if (!file)
		return;

	ngiGetFntInfo(file, &g_debugFont);
	g_debugFont._color = 0xFF0000;
}

// dbgFilter_draw (406290): a grey box with three lines of text (windows-1251)
void dbgFilter_draw(const DbgFilter *filter) {
	if (!filter->_enabled)
		return;

	// guard: no font file
	if (!g_debugFont._file)
		return;

	vrtRectangle(0xE6E6E6, 50, 500, 220, 540);
	vrtPutText(&g_debugFont, "---- \xe7\xe2\xf3\xea\xee\xe2\xee\xe9 \xf4\xe8\xeb\xfc\xf2\xf0 ----", 55, 505);
	vrtPutText(&g_debugFont, Common::String::format("\xee\xe1\xfa\xe5\xea\xf2: %s", filter->_name).c_str(), 55, 515);

	const char *state = "\xef\xf0\xee\xe8\xe3\xf0\xfb\xe2\xe0\xfe\xf2\xf1\xff";

	if (!filter->_backgroundSounds)
		state = "\xed\xe5 \xef\xf0\xee\xe8\xe3\xf0\xfb\xe2\xe0\xfe\xf2\xf1\xff";

	vrtPutText(&g_debugFont, Common::String::format("\xf4\xee\xed\xee\xe2\xfb\xe5: %s", state).c_str(), 55, 525);
}

// ---- Saves (403A30, 403AE0) ----

namespace {

// CopyFileA: the autosave stands for SAVEGAMES\savetemp.sav
bool copySave(const Common::String &from, const Common::String &to) {
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	Common::ScopedPtr<Common::InSaveFile> in(saves->openForLoading(from));

	if (!in)
		return false;

	// a compressed save has no size: it is read to its end
	Common::MemoryWriteStreamDynamic data(DisposeAfterUse::YES);
	byte buffer[4096];

	while (!in->eos()) {
		const uint32 count = in->read(buffer, sizeof(buffer));

		if (!count)
			break;

		data.write(buffer, count);
	}

	Common::ScopedPtr<Common::OutSaveFile> out(saves->openForSaving(to));

	if (!out)
		return false;

	out->write(data.getData(), data.size());
	out->finalize();

	return true;
}

} // End of anonymous namespace

// game_saveToFile (403A30): the game when armed and no flagged queue runs, else the autosave
bool game_saveToFile(const Common::String &fileName, const Common::String &description) {
	if (g_autosaveArmed && !otherFlaggedQueueRuns(nullptr) && g_ngi->_currentScene)
		return g_ngi->_gameLoader->writeSavegame(g_ngi->_currentScene, fileName.c_str(), description);

	return copySave(savetempName(), fileName);
}

// game_loadFromFile (403AE0)
bool game_loadFromFile(const Common::String &fileName) {
	return g_ngi->_gameLoader->readSavegame(fileName.c_str());
}

bool saveGame(int slot, const Common::String &description) {
	return game_saveToFile(g_ngi->getSaveStateName(slot), description);
}

bool loadGame(int slot) {
	return game_loadFromFile(g_ngi->getSaveStateName(slot));
}

bool canSaveGame() {
	return g_ngi->_gameLoader && g_ngi->_currentScene && !g_ngi->_modalObject;
}

// savegame_setEntrance (404340): the entrance for the game that is resumed
void savegame_setEntrance(int entranceId) {
	GameVar *save = subVar(g_ngi->_gameLoader->_gameVar, "SAVEGAME");

	if (save)
		save->setAttrAsInt("nIdEntrance", entranceId);
}

// ---- Modal objects and the window (408FC0, 4091D0) ----

// updateScreen (408FC0): the modal on top is over, it goes and the one below is the top
void modalClosed() {
	BaseModalObject *modal = g_ngi->_modalObject;
	BaseModalObject *parent = modal->_parentObj;

	delete modal;
	g_ngi->_modalObject = parent;
}

namespace {

// The virtual key code of a key of ScummVM
int virtualKey(Common::KeyCode key) {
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
	case Common::KEYCODE_SEMICOLON:
		return kVkOemSemicolon;
	case Common::KEYCODE_LEFTBRACKET:
		return kVkOemOpenBracket;
	case Common::KEYCODE_RIGHTBRACKET:
		return kVkOemCloseBracket;
	case Common::KEYCODE_QUOTE:
		return kVkOemQuote;
	default:
		return key;
	}
}

// A key message: kind 17, the key in the parameter
void postKey(int messageNum, int vk) {
	Command *cmd = new Command(0, kCmdMessage, messageNum, 0, 0, 0, 1, 0, 0, 0);

	cmd->_param = vk;
	cmd->_excFlags |= 3;
	cmd->handle();
}

// A mouse message at the point
Command *mouseCommand(int messageNum, const Common::Point &pos) {
	return new Command(0, kCmdMessage, messageNum, pos.x, pos.y, 0, 1, 0, 0, 0);
}

// SPACE with the game on hold (cheat OHWAIT): one step of the modal object or of the loader
void stepFrame() {
	NGIEngine *e = g_ngi;

	if (e->_modalObject) {
		if (e->_modalObject->init(g_frameMs))
			e->_modalObject->update();
		else
			e->deleteModalObject();

		return;
	}

	e->_gameLoader->updateContent(g_frameMs);
}

} // End of anonymous namespace

// mainWindowProc (4091D0): the events of the window as the messages of the game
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
			postKey(kMsgKeyUp, virtualKey(event.kbd.keycode));
			break;
		case Common::EVENT_MOUSEMOVE: {
			// --debugflags=noRandom: the pointer over the window does not count
			if (determinismActive())
				break;

			Command *cmd = new Command(0, kCmdMessage, kMsgMouseMove, 0, 0, 0, 1, 0, 0, 0);

			cmd->_excFlags |= 3;
			cmd->handle();
			e->_mouseScreenPos = event.mouse;
			break;
		}
		case Common::EVENT_QUIT:
			return redraw;
		case Common::EVENT_LBUTTONDOWN:
			if (static_cast<uint32>(e->_updateTicks - e->_lastInputTicks) >= 2) {
				Command *cmd = mouseCommand(kMsgLButtonDown, event.mouse);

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
			if (static_cast<uint32>(e->_updateTicks - e->_lastButtonUpTicks) >= 2) {
				Command *cmd = mouseCommand(kMsgLButtonUp, event.mouse);

				cmd->_sceneClickX = e->_sceneRect.left + cmd->_x;
				cmd->_sceneClickY = e->_sceneRect.top + cmd->_y;
				cmd->_excFlags |= 3;
				e->_lastButtonUpTicks = e->_updateTicks;
				cmd->handle();
			}

			e->_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_RBUTTONDOWN:
			if (static_cast<uint32>(e->_updateTicks - e->_lastInputTicks) >= 2) {
				Command *cmd = mouseCommand(kMsgRButtonDown2004, event.mouse);

				cmd->_sceneClickX = e->_sceneRect.left + cmd->_x;
				cmd->_sceneClickY = e->_sceneRect.top + cmd->_y;
				cmd->_excFlags |= 3;
				e->_lastInputTicks = e->_updateTicks;
				cmd->handle();
			}

			e->_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_RBUTTONUP:
			if (static_cast<uint32>(e->_updateTicks - e->_lastInputTicks) >= 2) {
				Command *cmd = mouseCommand(MSG_RBUTTONUP, event.mouse);

				cmd->_excFlags |= 3;
				e->_lastInputTicks = e->_updateTicks;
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
} // End of namespace Popovich

} // End of namespace NGI
