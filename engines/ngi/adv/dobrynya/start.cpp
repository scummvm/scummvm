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
#include "ngi/adv/dobrynya/scenes.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_COMMON = 300,
	SC_11 = 311,
	SC_INV = 372,
	SC_LDR = 373,
	SC_MAINMENU = 370,
	SC_55_MINI = 7000,
	ANI_DOBRYNYA = 377,
	ANI_ELISEI = 378,
	ANI_LDR_BAR = 908,
	MV_LDR_BAR = 909,
	ST_LDR_BAR_BEG = 910,
	QU_SC11_GAMESTART = 925
};

// 482590: the scenes without the inventory (the mini games)
const int kNoInventoryScenes[] = { 326, 335, 337, 347, 7000, 363, 365 };

// The movements of the interaction queues and of the dialogs of the scene that the common anis play
AniObject *commonAni(int aniId) {
	if (aniId == ANI_DOBRYNYA)
		return g_dobAni;

	if (aniId == ANI_ELISEI)
		return g_eliAni;

	return nullptr;
}

// 413160: the handler of the scenes without one
int common_returnFalse(Command *cmd) {
	return 0;
}

// updateScreen_draw (401850): the per frame callback of the scene
int updateScreenCallback() {
	if (g_sceneFrameCallback)
		g_sceneFrameCallback();

	return 1;
}

} // End of anonymous namespace

// preload_unloadUnused (404860)
void preload_unloadUnused() {
	for (uint i = 0; i < Popovich::preloadLists()._loadedMovements.size(); i++)
		Popovich::preloadLists()._loadedMovements[i]->unload();

	Popovich::preloadLists()._loadedMovements.clear();

	Popovich::preload_unloadAniMovements(g_dobAni);
	Popovich::preload_unloadAniMovements(g_eliAni);

	// preload_unloadSounds (404820) for every list: the sounds that are not kept are freed
	Popovich::soundLists_freeExcept(Popovich::preloadLists()._keptSounds);
}

// scene_preloadMovements (4048D0): the movements of the interactions and dialogs of the scene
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

			Popovich::movement_loadTracked(commonAni(static_cast<int16>(cmd->_parentId)), static_cast<int16>(cmd->_messageNum));
		}
	}

	Scene *scene = g_ngi->findSceneEnsureLoaded(sceneId);
	DialogController *dialog = scene ? scene->_dialogs : nullptr;

	if (dialog) {
		for (uint i = 0; i < dialog->getPartList().size(); i++) {
			DialogPart *part = dialog->getPartList()[i];
			AniObject *ani = commonAni(part->_aniId);

			if (ani)
				Popovich::movement_loadTracked(ani, part->_movementId);
		}
	}

	// guard: the scene may have no sounds
	if (scene && static_cast<Popovich::PopScene *>(scene)->_sounds)
		Popovich::SoundList_updateVolume(static_cast<Popovich::PopScene *>(scene)->_sounds);
}

// settings_loadFromRegistry (401150): as popovich (408A60), subtitles default to on
void settings_loadFromRegistry() {
	g_ngi->_sfxVolume = ConfMan.hasKey("sfx_volume") ? ConfMan.getInt("sfx_volume") * 3000 / 255 - 3000 : 0;
	Popovich::setMusicVolume(ConfMan.hasKey("music_volume") ? ConfMan.getInt("music_volume") : 255);
	Popovich::settings_setDetailLevel(ConfMan.hasKey("detail_level") ? ConfMan.getInt("detail_level") : 2);
	Popovich::settings_setShowSubtitles(ConfMan.hasKey("subtitles") ? ConfMan.getBool("subtitles") : 1);
}

// loadGam (404470) and the start of WinMain; boot: --boot-param scene, -1 for a save
bool load(int boot) {
	NGIEngine *e = g_ngi;

	settings_loadFromRegistry();
	// initVideo (4024B0): FONT01.EFT is the font of the debug texts and the digits
	Popovich::debugFont_load();
	Popovich::initSound();
	Popovich::initTiming();

	e->_gameLoader.reset(e->_game->createGameLoader());

	if (!Popovich::GameLoader_loadXml(e->_gameLoader.get(), e->getGameFile()))
		return false;

	Popovich::gameVars_resetTopValues();
	// messageQueueCallback1 (403560) is the code of 401450 of popovich: it writes the temporary save
	messageQueue_setFinishCallback(Popovich::messageQueueCallback1);
	addMessageHandlerByIndex(game_messageHandler, 0, 4);
	e->_inventory2 = getGameLoaderInventory();
	e->_inventory2->recalcItemPos();

	e->_gameLoader->_preloadCallback = preloadCallback;
	e->_updateScreenCallback = updateScreenCallback;

	Popovich::GameLoader_addGlobalAni(e->_gameLoader.get(), SC_COMMON, ANI_DOBRYNYA, 1);
	Popovich::GameLoader_addGlobalAni(e->_gameLoader.get(), SC_COMMON, ANI_ELISEI, 1);

	Scene *common = e->findScene(SC_COMMON);

	g_dobAni = common->findAniObjectByCopy(ANI_DOBRYNYA, -1);
	g_eliAni = common->findAniObjectByCopy(ANI_ELISEI, -1);

	Popovich::CursorController_setCursorCallback(Popovich::inputController(e->_gameLoader.get()), game_cursorCallback);
	e->getGameLoaderInputController()->setCursorMode(false);
	Popovich::preload_init();

	if (boot == -1)
		return true;

	// --boot-param=N starts in the scene N with the entrance N (a debugging aid of the engine)
	const int scene = boot > 0 ? boot : (e->_flgPlayIntro ? SC_MAINMENU : SC_11);
	int entrance = boot > 0 ? boot : (e->_flgPlayIntro ? SC_MAINMENU : QU_SC11_GAMESTART);

	// a debugging aid: boot_entrance of the target names the entrance (a number or a gameobj.h symbol)
	if (boot > 0 && ConfMan.hasKey("boot_entrance")) {
		const Common::String name = ConfMan.get("boot_entrance");
		uint32 id = 0;

		if (e->_gameProject && e->_gameProject->_objectIds.findId(name, id))
			entrance = id;
		else
			entrance = atoi(name.c_str());
	}

	e->_gameLoader->loadScene(scene);
	e->_gameLoader->setScene(scene, entrance);

	return true;
}

// game_newGame (404680): the state of a new game, then SC_11 at the start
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
	loader->loadScene(SC_11);
	loader->setScene(SC_11, QU_SC11_GAMESTART);

	return e->_currentScene != nullptr;
}

bool restartGame() {
	return game_newGame();
}

// game_free (404790), GameLoader_freeMem in the IDB: the engine deletes the modal object before
void GameLoader_freeMem() {
	NGIEngine *e = g_ngi;

	sceneObjects_clear();
	sceneObjects_destroy();
	e->setCursor(0);

	// the loader's own state is freed before its destructor (443F90)
	if (e->_gameLoader)
		Popovich::GameLoader_dtor_(e->_gameLoader.get());

	e->_gameLoader.reset();

	Popovich::preloadLists()._keptMovements.clear();
	Popovich::preloadLists()._loadedMovements.clear();
	Popovich::preloadLists()._keptSounds.clear();

	g_dobAni = nullptr;
	g_eliAni = nullptr;
	g_heroAni = nullptr;
	g_inventoryScene = nullptr;
	g_loadingScene = nullptr;
	e->_currentScene = nullptr;
}

// game_sceneFactory (403500): the scene factory; Scene_ctorFromArchive (42E020) is the loader's
Scene *createSceneObject(int sceneId) {
	return Popovich::createSceneObject(sceneId);
}

// A case of doSetScene: the functions of the scene, initScene takes the entrance for most scenes
struct SceneCase {
	int _id;
	const char *_name;
	void (*_initScene)(Scene *scene);
	void (*_initSceneEntrance)(Scene *scene, const Entrance &entrance);
	int (*_handler)(Command *cmd);
	int (*_cursor)(int *cursor, int objectId, CObject *arg3);
	void (*_frame)();
};

const SceneCase kSceneCases[] = {
	{ 311, "SC_11", scene11_initScene, nullptr, sceneHandler11, nullptr, nullptr },
	{ 312, "SC_12", nullptr, scene12_initScene, sceneHandler12, nullptr, nullptr },
	{ 313, "SC_13", scene13_initScene, nullptr, sceneHandler13, nullptr, nullptr },
	{ 314, "SC_14", nullptr, scene14_initScene, sceneHandler_forwardOnly, nullptr, sceneObjects_render },
	{ 321, "SC_21", scene21_initScene, nullptr, sceneHandler21, nullptr, nullptr },
	{ 322, "SC_22", nullptr, scene22_initScene, sceneHandler22, nullptr, nullptr },
	{ 323, "SC_23", scene23_initScene, nullptr, sceneHandler23, nullptr, nullptr },
	{ 324, "SC_24", scene24_initScene, nullptr, sceneHandler24, nullptr, nullptr },
	{ 325, "SC_25", scene25_initScene, nullptr, sceneHandler25, nullptr, nullptr },
	{ 326, "SC_26", nullptr, scene26_initScene, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 327, "SC_27", scene27_initScene, nullptr, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 331, "SC_31", nullptr, scene31_initScene, sceneHandler31, nullptr, nullptr },
	{ 332, "SC_32", nullptr, scene32_initScene, sceneHandler32, nullptr, nullptr },
	{ 333, "SC_33", nullptr, scene33_initScene, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 334, "SC_34", nullptr, scene34_initScene, sceneHandler_forwardOnly, scene34_updateCursor_410030, nullptr },
	{ 335, "SC_35", nullptr, scene35_initScene, sceneHandler35, scene35_updateCursor, sceneObjects_render },
	{ 336, "SC_36", nullptr, scene36_initScene, sceneHandler36, nullptr, nullptr },
	{ 337, "SC_37", scene37_initScene, nullptr, sceneHandler37, sceneCursorCallback_default, sceneObjects_render },
	{ 341, "SC_41", nullptr, scene41_initScene, sceneHandler41, nullptr, nullptr },
	{ 342, "SC_42", nullptr, scene42_initScene, sceneHandler42, nullptr, nullptr },
	{ 343, "SC_43", scene43_initScene, nullptr, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 344, "SC_44", nullptr, scene44_initScene, sceneHandler_forwardOnly, scene44_cursorCallback, nullptr },
	{ 345, "SC_45", scene45_initScene, nullptr, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 346, "SC_46", nullptr, scene46_initScene, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 347, "SC_47", nullptr, scene47_initScene, sceneHandler_forwardOnly, sceneCursorCallback_default, sceneObjects_render },
	{ 351, "SC_51", scene51_initScene, nullptr, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 352, "SC_52", nullptr, scene52_initScene, sceneHandler52, nullptr, nullptr },
	{ 353, "SC_53", scene53_initScene, nullptr, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 354, "SC_54", scene54_initScene, nullptr, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 355, "SC_55", nullptr, scene55_initScene, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 356, "SC_56", nullptr, scene56_initScene, sceneHandler56, nullptr, nullptr },
	{ 361, "SC_61", scene61_initScene, nullptr, sceneHandler_forwardOnly, scene61_updateCursor, nullptr },
	{ 362, "SC_62", scene62_initScene, nullptr, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 363, "SC_63", nullptr, scene63_initScene, sceneHandler63, sceneCursorCallback_default, scene63_draw },
	{ 364, "SC_64", nullptr, scene64_initScene, sceneHandler_forwardOnly, nullptr, nullptr },
	{ 365, "SC_65", scene65_initScene, nullptr, sceneHandler65, sceneCursorCallback_default, sceneObjects_render },
};

// doSetScene (4049D0)
bool doSetScene(const Entrance &entrance) {
	NGIEngine *e = g_ngi;

	sceneObjects_clear();

	Scene *scene = e->findScene(entrance._sceneId);

	if (!scene)
		return false;

	scene_preloadMovements(entrance._sceneId);

	// guard: the original writes into the dialog controller of the scene without a test
	DialogController *dialog = scene->_dialogs;

	if (dialog)
		dialog->setRender(Popovich::settings_getShowSubtitles());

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

	bool noInventory = false;

	for (uint i = 0; i < ARRAYSIZE(kNoInventoryScenes); i++) {
		if (scene->_sceneId == kNoInventoryScenes[i])
			noInventory = true;
	}

	g_inventoryEnabled = !noInventory;

	getGameLoaderInventory()->recalcItemPos();

	g_inventoryScene = getGameLoaderInventory()->getScene();
	e->_inventoryScene = g_inventoryScene;

	Scene *previous = e->_currentScene;

	e->_currentScene = scene;

	AniObject *hero = Popovich::GameLoader_findGlobalAniById(e->_gameLoader.get(), entrance._heroId);

	if (hero) {
		g_heroAni = hero;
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
		g_heroAni = nullptr;
	}

	e->_currentScene = previous;

	Popovich::scene_setDetailLevel(scene, Popovich::settings_getDetailLevel());

	for (uint i = 0; i < scene->_aniObjects.size(); i++)
		scene->_aniObjects[i]->setFlags(scene->_aniObjects[i]->_flags & 0xFE7F);

	// guard: the original sets the scale of the two anis and the flags of the second without a test
	if (g_dobAni)
		g_dobAni->_scale = 1.0;

	if (g_eliAni) {
		g_eliAni->_scale = 1.0;
		g_eliAni->_objectFlags |= 0x100;
	}

	removeMessageHandler(2, -1);
	g_sceneFrameCallback = nullptr;

	// 493C60 (the var of the scene) is always 0 here: common_returnFalse
	GameVar *sceneVar = nullptr;

	GameVar *userData = Popovich::GameLoader_getUserDataVar();
	GameVar *musicVar = userData ? userData->getSubVarByName("MUSIC") : nullptr;

	Popovich::music_load(musicVar ? musicVar->getChildByAttrInt("nIdScene", scene->_sceneId) : nullptr);

	if (entrance._sceneId == SC_55_MINI) {
		scene55Mini_initScene(scene);
		scene->initObjectCursors("SC_55_MINI");
		addMessageHandler(sceneHandler55Mini, 2);
		g_sceneCursorCallback = scene55Mini_updateCursor;
		g_sceneFrameCallback = sceneObjects_render;
	} else if (entrance._sceneId == SC_MAINMENU) {
		scene370_initScene();
		scene->initObjectCursors("SC_MAINMENU");
		addMessageHandler(common_returnFalse, 2);
		g_sceneCursorCallback = sceneCursorCallback_default;
		g_sceneFrameCallback = mainmenu_drawBackground;
	} else {
		for (uint i = 0; i < ARRAYSIZE(kSceneCases); i++) {
			const SceneCase &item = kSceneCases[i];

			if (item._id != entrance._sceneId)
				continue;

			if (item._initScene)
				item._initScene(scene);
			else
				item._initSceneEntrance(scene, entrance);

			scene->initObjectCursors(item._name);
			addMessageHandler(item._handler, 2);
			g_sceneCursorCallback = item._cursor;
			g_sceneFrameCallback = item._frame;
			break;
		}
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

	if (g_sceneEnterCallback)
		g_sceneEnterCallback(scene, sceneVar);

	return true;
}

// preloadCallback (4056E0): the loading screen; percent 0 starts it, 50 is the middle, 100 the end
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

		AniObject *progress = g_loadingScene->findAniObjectByCopy(ANI_LDR_BAR, -1);

		if (progress) {
			progress->setFlags(progress->_flags | 4);

			// guard: the original reads the movement without a test
			if (progress->currMovement()) {
				Movement *mov = progress->currMovement();
				const uint frames = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();

				mov->setCurFrame(percent * (frames - 1) / 100);
			}
		}

		e->_currentScene = g_loadingScene;
		g_loadingScene->render();
		e->_system->updateScreen();

		return true;
	}

	if (!g_loadingScene)
		g_loadingScene = e->findSceneEnsureLoaded(SC_LDR);

	AniObject *progress = g_loadingScene->findAniObjectByCopy(ANI_LDR_BAR, -1);

	if (progress) {
		Scene *old = e->_currentScene;

		e->_currentScene = g_loadingScene;
		progress->setStatic(ST_LDR_BAR_BEG);
		e->_currentScene = old;
		progress->startMovement(MV_LDR_BAR, 0, -1);
	}

	Scene *old = e->_currentScene;

	e->_currentScene = g_loadingScene;
	g_loadingScene->render();
	e->_system->updateScreen();
	e->_currentScene = old;

	Popovich::soundLists_fadeOutAndStop(0xAA);

	g_sceneCursorCallback = nullptr;
	g_sceneEnterCallback = nullptr;
	g_sceneFrameCallback = nullptr;
	e->_sceneRect.translate(-e->_sceneRect.left, -e->_sceneRect.top);

	return true;
}

} // End of namespace Dobrynya

} // End of namespace NGI
