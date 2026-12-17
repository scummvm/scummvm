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
#include "ngi/gameloader.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/luntik/dialogs.h"
#include "ngi/luntik/framework.h"
#include "ngi/luntik/ids.h"
#include "ngi/luntik/module.h"
#include "ngi/luntik/settings.h"

namespace NGI {

namespace Luntik {

namespace {

enum {
	kVkEscape = 27,
	kVkSpace = 32,
	kVkI = 73,
	kVkF11 = 122,
	kVkF12 = 123,
	MSG_HELP = 109,
	MSG_SAVETEMP_WRITE = 110,
	MSG_SAVETEMP_ARM = 111
};

// 4841F0: ESC opens the book, the cheat GUBED switches to the menu of the authors
bool g_escOpensBook = true;
// 487178: F11, a screenshot every frame
bool g_autoScreenshot = false;
// 4841A0 and 48716C: the cheat word that is typed and the position in it
int g_cheatWord = -1;
int g_cheatPos = 0;

// updateScreen_draw (406E10): the draw hook of the scene (g_sceneDrawHook 488114)
int updateScreenCallback() {
	if (Dobrynya::g_sceneFrameCallback)
		Dobrynya::g_sceneFrameCallback();

	return 1;
}

Module *module() {
	return static_cast<Module *>(g_ngi->_game.get());
}

} // End of anonymous namespace

// nullsub_2 (40B940) as the handler of a scene: the intro has no handler
int common_returnFalse(Command *cmd) {
	return 0;
}

// the entrance of --boot-param: boot_entrance of the target names it (a number or a gameobj.h
// symbol)
int bootEntrance(int boot, int defaultEntrance) {
	if (boot > 0 && ConfMan.hasKey("boot_entrance")) {
		const Common::String name = ConfMan.get("boot_entrance");
		uint32 id = 0;

		if (g_ngi->_gameProject && g_ngi->_gameProject->_objectIds.findId(name, id))
			return id;

		return atoi(name.c_str());
	}

	return boot > 0 ? boot : defaultEntrance;
}

// preload_unloadUnused (4020D0)
void preload_unloadUnused() {
	for (uint i = 0; i < Popovich::preloadLists()._loadedMovements.size(); i++)
		Popovich::preloadLists()._loadedMovements[i]->unload();

	Popovich::preloadLists()._loadedMovements.clear();

	Popovich::preload_unloadAniMovements(g_heroLuntik);

	// preload_unloadSounds (402090) for every list: the sounds that are not kept are freed
	Popovich::soundLists_freeExcept(Popovich::preloadLists()._keptSounds);
}

// scene_preloadMovements (402130): the loops over the interactions and dialogs of the original are
// empty
void scene_preloadMovements(int sceneId) {
	Scene *scene = g_ngi->findSceneEnsureLoaded(sceneId);

	// guard: the scene may have no sounds
	if (scene && static_cast<Popovich::PopScene *>(scene)->_sounds)
		Popovich::SoundList_updateVolume(static_cast<Popovich::PopScene *>(scene)->_sounds);
}

// loadGam (401D00) and the start of WinMain
bool load(int boot) {
	NGIEngine *e = g_ngi;

	settings_loadFromRegistry();
	Popovich::debugFont_load();
	Popovich::initSound();
	Popovich::initTiming();

	e->_gameLoader.reset(e->_game->createGameLoader());

	if (!Popovich::GameLoader_loadXml(e->_gameLoader.get(), e->getGameFile()))
		return false;

	Popovich::gameVars_resetTopValues();
	Dobrynya::messageQueue_setFinishCallback(Popovich::messageQueueCallback1);
	addMessageHandlerByIndex(game_messageHandler, 0, 4);
	e->_inventory2 = getGameLoaderInventory();
	e->_inventory2->recalcItemPos();

	e->_gameLoader->_preloadCallback = preloadCallback;
	e->_updateScreenCallback = updateScreenCallback;

	// the inventory is never shown (487148 and 487174 are never set)
	Dobrynya::g_inventoryEnabled = false;
	Dobrynya::g_scrollSpeed = 6;

	Popovich::GameLoader_addGlobalAni(e->_gameLoader.get(), SC_COMMON, ANI_LUNTIK, 1);

	Scene *common = e->findScene(SC_COMMON);

	g_heroLuntik = common->findAniObjectByCopy(ANI_LUNTIK, -1);

	Popovich::CursorController_setCursorCallback(Popovich::inputController(e->_gameLoader.get()), game_cursorCallback);
	e->getGameLoaderInputController()->setCursorMode(false);
	Popovich::preload_init();

	if (boot == -1)
		return true;

	module()->startGame(boot);

	return true;
}

// game_newGame (401EE0): the state of a new game, then the first playroom
bool game_newGame() {
	NGIEngine *e = g_ngi;
	GameLoader *loader = e->_gameLoader.get();

	clearGlobalMessageQueueList();
	clearMessages();
	Popovich::gameVars_resetTopValues();

	if (e->_currentScene) {
		Popovich::GameLoader_detachGlobalAnis(loader);
		loader->unloadScene(e->_currentScene->_sceneId);
		e->_currentScene = nullptr;
	}

	loader->restoreDefPicAniInfos();
	Popovich::GameLoader_freeSc2Extra(loader);
	getGameLoaderInventory()->removeAllItems();
	getGameLoaderInventory()->recalcItemPos();

	module()->enterNewGame();

	return e->_currentScene != nullptr;
}

// game_free (401FF0), GameLoader_freeMem in the IDB: the engine deletes the modal object before
void GameLoader_freeMem() {
	NGIEngine *e = g_ngi;

	sceneObjects_clear();
	Dobrynya::sceneObjects_destroy();
	e->setCursor(0);

	if (e->_gameLoader)
		Popovich::GameLoader_dtor_(e->_gameLoader.get());

	e->_gameLoader.reset();

	Popovich::preloadLists()._keptMovements.clear();
	Popovich::preloadLists()._loadedMovements.clear();
	Popovich::preloadLists()._keptSounds.clear();

	g_heroLuntik = nullptr;
	Dobrynya::g_heroAni = nullptr;
	e->_currentScene = nullptr;
}

// doSetScene (4021C0)
bool doSetScene(const Entrance &entrance) {
	NGIEngine *e = g_ngi;
	Module *game = module();

	Scene *scene = e->findScene(entrance._sceneId);

	if (!scene)
		return false;

	scene_preloadMovements(entrance._sceneId);

	// guard: the original writes into the dialog controller of the scene without a test
	if (scene->_dialogs)
		scene->_dialogs->setRender(Popovich::settings_getShowSubtitles());

	if (!scene->_pictureObjects.empty()) {
		const Common::Point size = scene->_pictureObjects.front()->getFullSize();

		e->_sceneWidth = size.x;
		e->_sceneHeight = size.y;
	}

	e->_sceneRect.top = 0;
	e->_sceneRect.left = 0;
	e->_sceneRect.right = e->gameWidth() - 1;
	e->_sceneRect.bottom = e->gameHeight() - 1;

	scene->_x = 0;
	scene->_y = 0;

	Dobrynya::g_scrollSpeed = 6;
	Dobrynya::g_inventoryEnabled = false;
	e->_inventoryScene = nullptr;

	Scene *previous = e->_currentScene;

	e->_currentScene = scene;

	AniObject *hero = Popovich::GameLoader_findGlobalAniById(e->_gameLoader.get(), entrance._heroId);

	if (hero) {
		Dobrynya::g_heroAni = hero;
		e->_gameLoader->_heroId = hero->_id;
		Popovich::CursorController_setScene(Popovich::inputController(e->_gameLoader.get()), scene->_sceneId);

		MctlCompound *compound = getSc2MctlCompoundBySceneId(entrance._sceneId);

		// guard: the original calls the controller without a test
		if (compound) {
			compound->initMctlGraph();
			compound->attachObject(hero);
			compound->activate();
		}

		getGameLoaderInteractionController()->enable();
		setInputDisabled(false);
	} else {
		Dobrynya::g_heroAni = nullptr;
	}

	e->_currentScene = previous;

	book_create();
	Popovich::scene_setDetailLevel(scene, Popovich::settings_getDetailLevel());

	for (uint i = 0; i < scene->_aniObjects.size(); i++)
		scene->_aniObjects[i]->setFlags(scene->_aniObjects[i]->_flags & 0xFE7F);

	// guard: the original sets the scale of the hero without a test
	if (g_heroLuntik)
		g_heroLuntik->_scale = 1.0;

	removeMessageHandler(2, -1);
	Dobrynya::g_sceneFrameCallback = nullptr;

	// 487168 (the var of the scene) is always 0 here: common_returnFalse (402040)
	GameVar *sceneVar = nullptr;

	GameVar *userData = Popovich::GameLoader_getUserDataVar();
	GameVar *musicVar = userData ? userData->getSubVarByName("MUSIC") : nullptr;

	Popovich::music_load(musicVar ? musicVar->getChildByAttrInt("nIdScene", scene->_sceneId) : nullptr);

	const SceneCase *item = game->findSceneCase(entrance._sceneId);

	if (item) {
		item->_init(scene, entrance);
		scene->initObjectCursors(item->_name);
		addMessageHandler(item->_handler, 2);
		Dobrynya::g_sceneCursorCallback = item->_cursor;
		Dobrynya::g_sceneFrameCallback = item->_frame;
	}

	// every scene object is initialised, one that fails is deleted
	for (uint i = 0; i < sceneObjects().size(); i++) {
		if (!sceneObjects()[i]->init(scene)) {
			warning("Entrance func: scene obj %i initialization failed", i);

			delete sceneObjects()[i];
			sceneObjects().remove_at(i);
			i--;
		}
	}

	if (sceneVar && sceneVar->getAttr("fps"))
		Popovich::setFrameRate(sceneVar->getAttrAsInt("fps"));

	if (Dobrynya::g_sceneEnterCallback)
		Dobrynya::g_sceneEnterCallback(scene, sceneVar);

	return true;
}

// preloadCallback (4028F0): no loading screen; percent 0 starts the switch, 50 is the middle
bool preloadCallback(WinPreloadItem &pre, int percent) {
	NGIEngine *e = g_ngi;

	if (percent) {
		if (e->_currentScene) {
			sceneObjects_clear();
			e->_gameLoader->unloadScene(e->_currentScene->_sceneId);
			e->_currentScene = nullptr;
		}

		if (percent == 50)
			preload_unloadUnused();

		return true;
	}

	Popovich::soundLists_fadeOutAndStop(170);

	Dobrynya::g_sceneCursorCallback = nullptr;
	Dobrynya::g_sceneEnterCallback = nullptr;
	Dobrynya::g_sceneFrameCallback = nullptr;
	e->_sceneRect.translate(-e->_sceneRect.left, -e->_sceneRect.top);

	return true;
}

// game_cursorCallback (401110): the inventory (487174) is never on
int game_cursorCallback(int *cursor, int objectId, CObject *arg3) {
	updateCursorCommon();

	int result = 0;

	if (Dobrynya::g_sceneCursorCallback)
		result = Dobrynya::g_sceneCursorCallback(cursor, objectId, arg3);

	return result;
}

// updateCursorCommon (403240)
void updateCursorCommon() {
	NGIEngine *e = g_ngi;
	Scene *scene = e->_currentScene;

	VisibleObject *object = scene->findAniObjectAtPos(e->_mouseVirtX, e->_mouseVirtY);
	PictureObject *picture = scene->findPictureObjectAtPos(e->_mouseVirtX, e->_mouseVirtY);

	if (!object || (picture && picture->_z < object->_z))
		object = picture;

	const int selected = static_cast<int16>(getGameLoaderInventory()->getSelectedItemId());

	e->_objectAtCursor = object;

	uint32 pixel;

	// guard: the original calls the animation of the hero without a test
	if (g_heroLuntik && g_heroLuntik->getPixelAtPos(e->_mouseVirtX, e->_mouseVirtY, &pixel)) {
		e->_cursorId = PIC_CSR_DEF;
		return;
	}

	const Common::Rect &rc = e->_sceneRect;

	if (object) {
		const uint id = static_cast<uint16>(object->_id);

		e->_objectIdAtCursor = id;

		if (selected) {
			e->_cursorId = PIC_CSR_ITN_8;
			return;
		}

		if (id >= static_cast<uint>(e->_minCursorId) && id <= static_cast<uint>(e->_maxCursorId)) {
			const int cursor = e->_objectIdCursors[id - e->_minCursorId];

			if (cursor) {
				e->_cursorId = cursor;
				return;
			}
		}

		if (rc.right - e->_mouseVirtX < 50 && rc.right < e->_sceneWidth - 1) {
			e->_cursorId = PIC_CSR_DEF;
			return;
		}

		if (e->_mouseVirtX - rc.left < 50 && rc.left > 0)
			e->_cursorId = PIC_CSR_DEF;
		else
			e->_cursorId = PIC_CSR_ITN_8;

		return;
	}

	e->_objectIdAtCursor = 0;
	e->_cursorId = PIC_CSR_DEF;
}

// cheat_typeKey (401410): the nine words, STUFF FASTER OHWAIT HELP GUBED KIL ILTER PERF DESTUFF
void cheat_typeKey(char key) {
	// 4841A4: nine words of eight bytes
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
		Popovich::g_frameThrottle = !Popovich::g_frameThrottle;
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
		g_escOpensBook = !g_escOpensBook;
		break;
	case 5: { // KIL: the item under the pointer goes
		const int item = inventory->onMouseMove(g_ngi->_mouseScreenPos);

		if (item) {
			inventory->removeItem(item, 1);
			inventory->recalcItemPos();
		}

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
		// ILTER and PERF are the words of the table that the switch does not handle
		break;
	}

	g_cheatPos = 0;
	g_cheatWord = -1;
}

// game_messageHandler (4016B0): the message handler 4 of the game
int game_messageHandler(Command *cmd) {
	NGIEngine *e = g_ngi;
	Inventory2 *inventory = getGameLoaderInventory();
	bool process = true;
	int started = 0;

	// 489C1C: the input is off, clicks and keys are swallowed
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
		case kMsgUpdate:
			Popovich::music_tick();

			if (g_autoScreenshot)
				g_system->saveScreenshot();

			break;
		case kMsgKeyDown:
			cheat_typeKey(static_cast<char>(cmd->_param));

			switch (cmd->_param) {
			case kVkEscape:
				if (e->_currentScene && !e->_modalObject) {
					if (g_escOpensBook) {
						Command *book = new Command();

						book->_cmd = kCmdMessage;
						book->_messageNum = MSG_UIFLOAT_RESET;
						book->_excFlags |= 2;
						book->postMessage();
					} else {
						game_openDebugMenu();
					}
				}

				break;
			case kVkSpace:
				if (e->_currentScene && e->_currentScene->_dialogs)
					e->_currentScene->_dialogs->stopTalk(0);

				break;
			case kVkI:
				if (inventory->getIsInventoryOut()) {
					inventory->setIsLocked(false);
					inventory->slideIn();
				} else if (!inventory->getIsLocked()) {
					inventory->slideOut();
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
		case kMsgInventory:
			if (cmd->_auxParam == 11)
				started = 1;

			break;
		case MSG_SAVETEMP_WRITE:
			Popovich::savetemp_write(cmd);
			break;
		case MSG_SAVETEMP_ARM:
			Popovich::savetemp_arm();
			break;
		default:
			break;
		}
	}

	if (cmd->_cmd == 56 || cmd->_cmd == 57) {
		inventory->recalcItemPos();
		return 1;
	}

	return started;
}

} // End of namespace Luntik

} // End of namespace NGI
