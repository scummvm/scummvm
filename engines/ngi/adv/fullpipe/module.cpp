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
#include "ngi/determinism.h"
#include "ngi/modal.h"
#include "ngi/movieplayer.h"
#include "ngi/debugger.h"
#include "ngi/adv/fullpipe/mobile/help.h"
#include "ngi/adv/fullpipe/mobile/settings.h"
#include "ngi/dialogcontroller.h"
#include "ngi/preloadmanager.h"
#include "ngi/utils.h"
#include "ngi/objects.h"
#include "ngi/statics.h"
#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/input.h"
#include "ngi/behavior.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/mobile/arcadeinterface.h"
#include "ngi/adv/fullpipe/floaters.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"
#include "ngi/debugger/testmode.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/adv/fullpipe/mobile/fpcontroller.h"
#include "ngi/adv/fullpipe/mobile/waitscreen.h"
#include "ngi/font.h"
#include "ngi/adv/fullpipe/mobile/tremble.h"
#include "ngi/adv/fullpipe/mobile/tutorialmanager.h"
#include "ngi/interaction.h"
#include "ngi/adv/fullpipe/module.h"

namespace NGI {

namespace Fullpipe {

// Full Pipe, Windows and Android (the XML project)
class Module : public GameModule {
public:
	explicit Module(NGIEngine *vm) : GameModule(vm) {}

	bool doSetScene(const Entrance &entrance) override;
	bool canSaveGameState() override;
	Common::Error loadGameState(int slot) override;
	Common::Error saveGameState(int slot, const Common::String &description, bool isAutosave) override;
	bool loadGameData(int scene) override;
	void restartGame() override;
	void restartFromLoop() override;
	void freeGameLoader() override;
	bool updateEvents() override;
	void updateCursorCommon() override;
	void closeModalObject() override;
	void messageQueueCallback1(MessageQueue *queue, int par) override;
	bool readsSceneArchives() override { return true; }
};

bool Module::doSetScene(const Entrance &entrance) {
	GameVar *sceneVar;
	Common::Point sceneDim;

	// CGame::DoSetScene sets CGame +28 first and clears it at the end
	struct SceneSetting {
		bool &_flag;
		explicit SceneSetting(bool &flag) : _flag(flag) { _flag = true; }
		~SceneSetting() { _flag = false; }
	} sceneSetting(_vm->_sceneSetting);

	Scene *scene = _vm->findScene(entrance._sceneId);

	if (!scene)
		return 0;

	if (_vm->usesXMLProject()) {
		_vm->_inventoryScene = nullptr;
		Scene *common = _vm->findScene(SC_COMMON);
		scene->_commonQueueScene = common == scene ? nullptr : common;
		_vm->_aniMan = scene->_hero;
		// CFPController::OnSceneInit (14F9C8): the hero is the ANI_MAN of SC_COMMON, a "hero" is optional
		if (!_vm->_aniMan && !scene->_heroId && common)
			_vm->_aniMan = common->findAniObjectById(ANI_MAN, 0);
		_vm->_aniMan2 = _vm->_aniMan;
		if (scene->_heroId && !_vm->_aniMan)
			return false;

		clearGlobalMessageQueueList1();
		removeMessageHandler(2, -1);
		if (_vm->_gameVersion >= 201501) {
			// CGame::DoSetScene (FE430): CSoundManager::StopAllSoundsByFlag over all sounds
			_vm->_soundManager.stopAllSoundsByFlag(Sound::kSpeech);
			_vm->_soundManager.stopAllSoundsByFlag(Sound::kEffect);
		} else {
			_vm->stopAllSounds(Sound::kSpeech);
			_vm->stopAllSounds(Sound::kEffect);
		}
		_vm->_currSoundListCount = 0;
		if (scene->_soundList)
			_vm->_currSoundList1[_vm->_currSoundListCount++] = scene->_soundList.get();
		if (scene->_commonQueueScene && common->_soundList)
			_vm->_currSoundList1[_vm->_currSoundListCount++] = common->_soundList.get();

		// CGame::DoSetScene: the inventory and every scene of the stack are hidden, bottom first
		scene->resetCurrLoadingObj();
		if (_vm->_gameVersion >= 201501 && _vm->_inventory)
			_vm->_inventory->onHide();
		for (uint i = 0; i < _vm->_sceneStack.size(); i++)
			_vm->_sceneStack[i]->onHide();
		if (_vm->_preloadManager) {
			// the wait screen shows while textures of the left scenes are freed and the new scene's loaded
			if (_vm->_waitScreen) {
				_vm->_preloadManager->loadScene(1);
				_vm->_waitScreen->onShow();
			}
			_vm->_preloadManager->setScene(scene->_sceneId);
			if (_vm->_waitScreen)
				_vm->_preloadManager->unloadScene(1);
		}
		_vm->_currentScene = scene;
		// CGame::DoSetScene: the stack holds the scene only
		_vm->_sceneStack.clear();
		_vm->_sceneStack.push_back(scene);
		_vm->dialogController().onSetScene(scene->_sceneId);
		// the pending scene ends here (+92), what OnShow sets stays for the next pass
		if (_vm->_gameVersion >= 201501)
			_vm->_gameLoader->_preloadSceneId = 0;
		scene->setupRoamingObjects();
		if (_vm->_gameVersion >= 201501)
			_vm->_render.setSrcRect(scene->_dims.x, scene->_dims.y, scene->_align, scene->_drawOffset);
		// CGame::DoSetScene (FE430): a scene entered by entrance 0 keeps the entrance its file gave it
		if (_vm->_gameVersion < 201501)
			scene->_currentEntranceId = entrance._id;
		else if (entrance._id)
			scene->setCurrentEntranceId(entrance._id);
		if (_vm->_gameVersion >= 201501)
			_vm->addSceneInLoadList(scene);
		if (_vm->_gameVersion >= 201501) {
			scene->onShow();
		} else {
			ISceneController &controller = Fullpipe::ensureSceneController(*scene);
			scene->_shown = true;
			controller.onShow();
			if (scene->_behaviorController)
				scene->_behaviorController->onShow(*scene);
		}
		// CFPController::OnShow attaches the hero and activates (CGame::DoSetScene FE430 does not)
		if (_vm->_gameVersion < 201501 && _vm->_aniMan && scene->_motionController) {
			scene->_motionController->attachObject(_vm->_aniMan);
			scene->_motionController->activate();
		}
		if (_vm->isAndroidFullPipe())
			_vm->_inventoryScene = _vm->_inventory;
		_vm->_floaters->deleteAllFlies();
		// the OnShow of every controller but the intro's ends with CTaskManager::VisitScene
		if (_vm->_taskManager && scene->_sceneId != SC_INTRO1 && scene->_sceneId != SC_INTRO2)
			_vm->_taskManager->visitScene(scene->_sceneId);
		return true;
	}

	sceneDim = scene->_pictureObjects.front()->getFullSize();
	_vm->_sceneWidth = sceneDim.x;
	_vm->_sceneHeight = sceneDim.y;

	_vm->_sceneRect.top = 0;
	_vm->_sceneRect.left = 0;
	_vm->_sceneRect.right = 799;
	_vm->_sceneRect.bottom = 599;

	scene->_x = 0;
	scene->_y = 0;

	_vm->_aniMan->setPos(0, 0);
	_vm->_aniMan->clearFlags();
	_vm->_aniMan->_callback1 = nullptr; // Really NULL
	_vm->_aniMan->_callback2 = nullptr; // Really NULL
	_vm->_aniMan->_shadowsOn = 1;

	_vm->_scrollSpeed = 8;

	_vm->_isSaveAllowed = true;
	_vm->_updateFlag = true;
	_vm->_flgCanOpenMap = true;

	if (entrance._sceneId == SC_DBGMENU) {
		_vm->_inventoryScene = nullptr;
	} else {
		_vm->_gameLoader->loadScene(SC_INV);
		getGameLoaderInventory()->recalcItemPos();
		_vm->_inventoryScene = getGameLoaderInventory()->getScene();
	}
	if (_vm->_soundEnabled) {
		if (scene->_soundList) {
			_vm->_currSoundListCount = 2;
			_vm->_currSoundList1[0] = _vm->findScene(SC_COMMON)->_soundList.get();
			_vm->_currSoundList1[1] = scene->_soundList.get();

			for (int i = 0; i < scene->_soundList->getCount(); i++) {
				scene->_soundList->getSoundByIndex(i).updateVolume();
			}
		} else {
			_vm->_currSoundListCount = 1;
			_vm->_currSoundList1[0] = _vm->findScene(SC_COMMON)->_soundList.get();
		}
	}

	getGameLoaderInteractionController()->sortInteractions(scene->_sceneId);
	// doSetScene (40C680): the scene is current only while the hero is attached
	Scene *prevScene = _vm->_currentScene;
	_vm->_currentScene = scene;
	scene->addStaticAni(_vm->_aniMan, 1);
	_vm->_scene2 = scene;
	_vm->_aniMan->setCurMovement(nullptr);
	_vm->_aniMan->setCurStatics(_vm->_aniMan->getStatic(ST_MAN_EMPTY));
	_vm->_aniMan->setPos(0, 0);

	_vm->_aniMan2 = _vm->_aniMan;
	MctlCompound *cmp = getSc2MctlCompoundBySceneId(entrance._sceneId);
	cmp->initMctlGraph();
	cmp->attachObject(_vm->_aniMan);
	cmp->activate();
	getGameLoaderInteractionController()->enable();
	setInputDisabled(0);

	_vm->_currentScene = prevScene;

	scene->setPictureObjectsFlag4();

	for (uint i = 0; i < scene->_aniObjects.size(); i++)
		scene->_aniObjects[i]->_flags &= 0xFE7F;

	PictureObject *p = _vm->findScene(SC_INV)->findPictureObjectById(PIC_INV_MENU, 0);
	p->setFlags(p->_flags & 0xFFFB);

	removeMessageHandler(2, -1);
	_vm->_updateScreenCallback = nullptr;

	switch (entrance._sceneId) {
	case SC_INTRO1:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_INTRO1");
		scene->preloadMovements(sceneVar);

		if (!(g_ngi->isDemo() && g_ngi->getLanguage() == Common::RU_RUS))
			Fullpipe::sceneIntro_initScene(scene);
		else
			Fullpipe::sceneIntroDemo_initScene(scene);

		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_INTRO1");
		_vm->setSceneMusicParameters(sceneVar);

		if (!(g_ngi->isDemo() && g_ngi->getLanguage() == Common::RU_RUS)) {
			addMessageHandler(Fullpipe::sceneHandlerIntro, 2);
			_vm->_updateCursorCallback = Fullpipe::sceneIntro_updateCursor;
		} else {
			addMessageHandler(Fullpipe::sceneHandlerIntroDemo, 2);
			_vm->_updateCursorCallback = Fullpipe::sceneIntroDemo_updateCursor;
		}
		break;

	case SC_1:
		Fullpipe::scene01_fixEntrance();
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_1");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene01_initScene(scene, entrance._id);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_1");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler01, 2);
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_2:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_2");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene02_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_2");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler02, 2);
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_3:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_3");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene03_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_3");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler03, 2);
		Fullpipe::scene03_setEaterState();
		_vm->_updateCursorCallback = Fullpipe::scene03_updateCursor;
		break;

	case SC_4:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_4");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene04_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_4");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler04, 2, 2);
		_vm->_updateCursorCallback = Fullpipe::scene04_updateCursor;
		break;

	case SC_5:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_5");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene05_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_5");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler05, 2, 2);
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_6:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_6");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene06_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_6");
		_vm->setSceneMusicParameters(sceneVar);
		Fullpipe::scene06_initMumsy();
		insertMessageHandler(Fullpipe::sceneHandler06, 2, 2);
		_vm->_updateCursorCallback = Fullpipe::scene06_updateCursor;
		break;

	case SC_7:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_7");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene07_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_7");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler07, 2);
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_8:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_8");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene08_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_8");
		_vm->setSceneMusicParameters(sceneVar);
		Fullpipe::scene08_setupMusic();
		addMessageHandler(Fullpipe::sceneHandler08, 2);
		_vm->_updateCursorCallback = Fullpipe::scene08_updateCursor;
		break;

	case SC_9:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_9");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene09_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_9");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler09, 2, 2);
		_vm->_updateCursorCallback = Fullpipe::scene09_updateCursor;
		break;

	case SC_10:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_10");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene10_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_10");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler10, 2, 2);
		_vm->_updateCursorCallback = Fullpipe::scene10_updateCursor;
		break;

	case SC_11:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_11");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene11_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_11");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler11, 2, 2);
		Fullpipe::scene11_setupMusic();
		_vm->_updateCursorCallback = Fullpipe::scene11_updateCursor;
		break;

	case SC_12:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_12");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene12_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_12");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler12, 2);
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_13:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_13");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene13_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_13");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler13, 2, 2);
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_14:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_14");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene14_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_14");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler14, 2, 2);
		Fullpipe::scene14_setupMusic();
		_vm->_updateCursorCallback = Fullpipe::scene14_updateCursor;
		break;

	case SC_15:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_15");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene15_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_15");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler15, 2, 2);
		_vm->_updateCursorCallback = Fullpipe::scene15_updateCursor;
		break;

	case SC_16:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_16");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene16_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_16");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler16, 2);
		_vm->_updateCursorCallback = Fullpipe::scene16_updateCursor;
		break;

	case SC_17:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_17");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene17_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_17");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler17, 2);
		Fullpipe::scene17_restoreState();
		_vm->_updateCursorCallback = Fullpipe::scene17_updateCursor;
		break;

	case SC_18:
		Fullpipe::scene18_setupEntrance();
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_18");
		scene->preloadMovements(sceneVar);
		g_ngi->stopAllSounds();

		if (g_vars->scene18_inScene18p1)
			Fullpipe::scene18_initScene1(scene);
		else
			Fullpipe::scene18_initScene2(scene);

		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_18");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler18, 2, 2);
		_vm->_updateCursorCallback = Fullpipe::scene18_updateCursor;
		break;

	case SC_19:
		if (!g_ngi->_scene3) {
			g_ngi->_scene3 = _vm->findScene(SC_18);
			g_ngi->_gameLoader->loadScene(SC_18);

			Fullpipe::scene18_initScene2(g_ngi->_scene3);
			Fullpipe::scene18_preload();
			Fullpipe::scene19_setMovements(g_ngi->_scene3, entrance._id);

			g_vars->scene18_inScene18p1 = true;
		}

		Fullpipe::scene19_preload();
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_19");
		scene->preloadMovements(sceneVar);
		g_ngi->stopAllSounds();

		if (g_vars->scene18_inScene18p1)
			Fullpipe::scene18_initScene1(scene);
		else
			Fullpipe::scene19_initScene2();

		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_19");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler19, 2);
		Fullpipe::scene19_setSugarState(scene);
		_vm->_updateCursorCallback = Fullpipe::scene19_updateCursor;
		break;

	case SC_20:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_20");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene20_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_20");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler20, 2);
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_21:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_21");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene21_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_21");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler21, 2, 2);
		_vm->_updateCursorCallback = Fullpipe::scene21_updateCursor;
		break;

	case SC_22:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_22");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene22_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_22");
		_vm->setSceneMusicParameters(sceneVar);
		Fullpipe::scene22_setBagState();
		insertMessageHandler(Fullpipe::sceneHandler22, 2, 2);
		_vm->_updateCursorCallback = Fullpipe::scene22_updateCursor;
		break;

	case SC_23:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_23");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene23_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_23");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler23, 2, 2);
		Fullpipe::scene23_setGiraffeState();
		_vm->_updateCursorCallback = Fullpipe::scene23_updateCursor;
		break;

	case SC_24:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_24");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene24_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_24");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler24, 2);
		Fullpipe::scene24_setPoolState();
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_25:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_25");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene25_initScene(scene, entrance._id);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_25");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler25, 2);
		Fullpipe::scene25_setupWater(scene, entrance._id);
		_vm->_updateCursorCallback = Fullpipe::scene25_updateCursor;
		break;

	case SC_26:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_26");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene26_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_26");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler26, 2, 2);
		Fullpipe::scene26_setupDrop(scene);
		_vm->_updateCursorCallback = Fullpipe::scene26_updateCursor;
		break;

	case SC_27:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_27");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene27_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_27");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler27, 2);
		_vm->_updateCursorCallback = Fullpipe::scene27_updateCursor;
		break;

	case SC_28:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_28");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene28_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_28");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler28, 2, 2);
		_vm->_updateCursorCallback = Fullpipe::scene28_updateCursor;
		break;

	case SC_29:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_29");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene29_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_29");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler29, 2);
		_vm->_updateCursorCallback = Fullpipe::scene29_updateCursor;
		break;

	case SC_30:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_30");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene30_initScene(scene, entrance._id);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_30");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler30, 2);
		_vm->_updateCursorCallback = Fullpipe::scene30_updateCursor;
		break;

	case SC_31:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_31");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene31_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_31");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler31, 2);
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_32:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_32");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene32_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_32");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler32, 2, 2);
		Fullpipe::scene32_setupMusic();
		_vm->_updateCursorCallback = Fullpipe::scene32_updateCursor;
		break;

	case SC_33:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_33");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene33_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_33");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler33, 2, 2);
		Fullpipe::scene33_setupMusic();
		_vm->_updateCursorCallback = Fullpipe::scene33_updateCursor;
		break;

	case SC_34:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_34");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene34_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_34");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler34, 2, 2);
		Fullpipe::scene34_initBeh();
		_vm->_updateCursorCallback = Fullpipe::scene34_updateCursor;
		break;

	case SC_35:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_35");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene35_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_35");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler35, 2, 2);
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_36:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_36");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene36_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_36");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler36, 2);
		_vm->_updateCursorCallback = Fullpipe::scene36_updateCursor;
		break;

	case SC_37:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_37");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene37_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_37");
		_vm->setSceneMusicParameters(sceneVar);
		insertMessageHandler(Fullpipe::sceneHandler37, 2, 2);
		_vm->_updateCursorCallback = Fullpipe::scene37_updateCursor;
		break;

	case SC_38:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_38");
		scene->preloadMovements(sceneVar);
		Fullpipe::scene38_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_38");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandler38, 2);
		_vm->_updateCursorCallback = defaultUpdateCursor;
		break;

	case SC_FINAL1:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_FINAL1");
		scene->preloadMovements(sceneVar);
		Fullpipe::sceneFinal_initScene();
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		scene->initObjectCursors("SC_FINAL1");
		_vm->setSceneMusicParameters(sceneVar);
		addMessageHandler(Fullpipe::sceneHandlerFinal, 2);
		_vm->_updateCursorCallback = Fullpipe::sceneFinal_updateCursor;
		break;

	case SC_DBGMENU:
		sceneVar = _vm->_gameLoader->_gameVar->getSubVarByName("SC_DBGMENU");
		scene->preloadMovements(sceneVar);
		Fullpipe::sceneDbgMenu_initScene(scene);
		_vm->_behaviorManager->initBehavior(scene, sceneVar);
		addMessageHandler(Fullpipe::sceneHandlerDbgMenu, 2);
		break;

	default:
		_vm->_behaviorManager->initBehavior(nullptr, nullptr);
		break;
	}

	return true;
}

Common::Error Module::loadGameState(int slot) {
	_vm->deleteModalObject();
	_vm->dismissOverlaysForLoad();

	if (!_vm->_gameLoader->readSavegame(_vm->getSaveStateName(slot).c_str()))
		return Common::kReadingFailed;
	_vm->endTutorialsAfterLoad();
	return Common::kNoError;
}

Common::Error Module::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	if (_vm->_gameLoader->writeSavegame(_vm->_currentScene, _vm->getSaveStateName(slot).c_str(), description, isAutosave))
		return Common::kNoError;
	else
		return Common::kWritingFailed;
}

bool Module::loadGameData(int scene) {
	return _vm->loadGam(_vm->getGameFile(), scene);
}

void Module::restartGame() {
	_vm->_floaters->deleteAllFlies();
	if (_vm->_tremble)
		_vm->_tremble->onHide();

	clearGlobalMessageQueueList();
	clearMessages();

	_vm->initObjectStates();

	if (_vm->_scene2) {
		_vm->_scene2->getAniMan();
		_vm->_scene2 = nullptr;
	}

	if (_vm->_currentScene) {
		_vm->_gameLoader->unloadScene(_vm->_currentScene->_sceneId);

		_vm->_currentScene = nullptr;
	}

	_vm->_gameLoader->restoreDefPicAniInfos();

	if (_vm->usesXMLProject()) {
		_vm->_inventory->removeAllItems();
		_vm->_inventory->addItem("ANI_INV_MAP", 1);
	} else {
		getGameLoaderInventory()->removeAllItems();
		getGameLoaderInventory()->addItem(ANI_INV_MAP, 1);
		getGameLoaderInventory()->recalcItemPos();
	}

	_vm->initMap();

	if (_vm->_flgPlayIntro) {
		_vm->_gameLoader->loadScene(SC_INTRO1);
		_vm->_gameLoader->setScene(SC_INTRO1, TrubaUp);
	} else {
		_vm->_gameLoader->loadScene(SC_1);
		_vm->_gameLoader->setScene(SC_1, TrubaLeft);
	}
}

void Module::restartFromLoop() {
	delete _vm->_modalObject;
	freeGameLoader();
	_vm->_currentScene = nullptr;
	_vm->_updateTicks = 0;
	_vm->_globalPalette = &_vm->_defaultPalette;

	_vm->loadGam(_vm->getGameFile());
}

void Module::freeGameLoader() {
	_vm->_preloadManager.reset();
	// the effects of the tremble items belong to the scenes that are destroyed with the loader
	_vm->_tremble.reset();
	// the help items point into the scene SC_HELP and the interactions of the loader
	_vm->_help.reset();
	_vm->_arcadeInterface.reset();
	_vm->_dialogController.reset();
	_vm->_moviePlayer.reset();
	_vm->_debugger.reset(); // CGame::Destroy (FD124)
	_vm->setCursor(0);
	_vm->_floaters->deleteAllFlies();
	_vm->_gameLoader.reset();
	_vm->_currentScene = nullptr;
	_vm->_scene2 = nullptr;
	_vm->_loaderScene = nullptr;
}

bool Module::updateEvents() {
	Common::Event event;
	Common::EventManager *eventMan = _vm->_system->getEventManager();
	Command *ex;
	bool redraw = false;

	while (eventMan->pollEvent(event)) {
		// the quit and the return to the launcher save the game when the autosave is on (period not 0)
		if (event.type == Common::EVENT_QUIT || event.type == Common::EVENT_RETURN_TO_LAUNCHER)
			_vm->autosaveOnQuit();
		// the game works in the coordinates of its 800x600 area, not of the widescreen
		event.mouse.x -= _vm->_wideOfs;
		if (_vm->_gameVersion >= 201501) {
			redraw |= _vm->handleGuiEvent(event);
			continue;
		}
		switch (event.type) {
		case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
			if (_vm->_inputArFlag)
				break;

			ex = new Command(0, kCmdMessage, kMsgKeyDown, 0, 0, 0, 1, 0, 0, 0);
			ex->_param = event.customType;
			ex->_excFlags |= 3;
			ex->handle();
			break;
		case Common::EVENT_KEYDOWN:
			_vm->_keyState = event.kbd.keycode;

			// mainWindowProc (402F10): key down is ignored with the replay flag and for key repeats
			if (_vm->_inputArFlag)
				break;

			switch (event.kbd.keycode) {
			case Common::KEYCODE_SPACE:
				if (_vm->_gamePaused) {
					if (_vm->_modalObject) {
						if (_vm->_modalObject->init(42)) {
							_vm->_modalObject->update();
						} else {
							_vm->deleteModalObject();
						}
					} else {
						_vm->_gameLoader->updateContent(42);
					}
					return redraw;
				}

				if (event.kbdRepeat)
					break;

				ex = new Command(0, kCmdMessage, kMsgKeyDown, 0, 0, 0, 1, 0, 0, 0);
				ex->_param = 32;
				ex->_excFlags |= 3;
				ex->handle();
				break;
			case Common::KEYCODE_s:
				if (_vm->_gamePaused) {
					_vm->_gamePaused = 0;
					_vm->_flgGameIsRunning = true;
					return redraw;
				}

				if (event.kbdRepeat)
					break;

				ex = new Command(0, kCmdMessage, kMsgKeyDown, 0, 0, 0, 1, 0, 0, 0);
				ex->_param = event.kbd.keycode;
				ex->_excFlags |= 3;
				ex->handle();
				break;
			case Common::KEYCODE_q:
				return redraw;
				break;
			default:
				if (event.kbdRepeat)
					break;

				ex = new Command(0, kCmdMessage, kMsgKeyDown, 0, 0, 0, 1, 0, 0, 0);
				ex->_param = event.kbd.keycode;
				ex->_excFlags |= 3;
				ex->handle();
				break;
			}
			break;
		case Common::EVENT_KEYUP:
			if (!_vm->_inputArFlag) {
				ex = new Command(0, kCmdMessage, kMsgKeyUp, 0, 0, 0, 1, 0, 0, 0);
				ex->_param = event.kbd.keycode;
				ex->_excFlags |= 3;
				ex->handle();
			}
			_vm->_keyState = Common::KEYCODE_INVALID;
			break;
		case Common::EVENT_MOUSEMOVE:
			// --debugflags=noRandom: the pointer over the window does not count (top hover shows the map)
			if (determinismActive())
				break;
			if (_vm->_recordEvents) {
				ex = new Command(0, kCmdMessage, kMsgMouseMove, event.mouse.x, event.mouse.y, 0, 1, 0, 0, 0);
				ex->_excFlags |= 3;
				ex->handle();
			}

			_vm->_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_QUIT:
			return redraw;
		case Common::EVENT_RBUTTONDOWN:
			if (!_vm->_inputArFlag && (_vm->_updateTicks - _vm->_lastInputTicks) >= 2) {
				ex = new Command(0, kCmdMessage, kMsgRButtonDown, event.mouse.x, event.mouse.y, 0, 1, 0, 0, 0);
				ex->_excFlags |= 3;
				_vm->_lastInputTicks = _vm->_updateTicks;
				ex->handle();
			}
			_vm->_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_LBUTTONDOWN:
			if (!_vm->_inputArFlag && (_vm->_updateTicks - _vm->_lastInputTicks) >= 2) {
				ex = new Command(0, kCmdMessage, kMsgLButtonDown, event.mouse.x, event.mouse.y, 0, 1, 0, 0, 0);

				ex->_sceneClickX = _vm->_sceneRect.left + ex->_x;
				ex->_sceneClickY = _vm->_sceneRect.top + ex->_y;
				ex->_param = getGameLoaderInventory()->getSelectedItemId();
				ex->_excFlags |= 3;
				_vm->_lastInputTicks = _vm->_updateTicks;
				ex->handle();
			}
			_vm->_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_LBUTTONUP:
			if (!_vm->_inputArFlag && (_vm->_updateTicks - _vm->_lastButtonUpTicks) >= 2) {
				ex = new Command(0, kCmdMessage, kMsgLButtonUp, 0, 0, 0, 1, 0, 0, 0);
				ex->_excFlags |= 3;
				_vm->_lastButtonUpTicks = _vm->_updateTicks;
				ex->handle();
			}
			_vm->_mouseScreenPos = event.mouse;
			break;
		default:
			break;
		}
	}

	// pollEvent() is implemented only for video player. So skip it.
	//if (event.kbd.keycode == MSG_SC11_SHOWSWING && _modalObject) {
	//	_modalObject->pollEvent();
	//}
	return redraw;
}

void Module::updateCursorCommon() {
	VisibleObject *ani = _vm->_currentScene->findAniObjectAtPos(_vm->_mouseVirtX, _vm->_mouseVirtY);

	PictureObject *pic = _vm->_currentScene->findPictureObjectAtPos(_vm->_mouseVirtX, _vm->_mouseVirtY);
	if (!ani || (pic && pic->_z < ani->_z))
		ani = pic;

	int selId = getGameLoaderInventory()->getSelectedItemId();

	_vm->_objectAtCursor = ani;

	if (ani) {
		_vm->_objectIdAtCursor = ani->_id;

		if (!selId && ani->_id >= _vm->_minCursorId && ani->_id <= _vm->_maxCursorId) {
			selId = _vm->_objectIdCursors[ani->_id - _vm->_minCursorId];
			if (selId) {
				_vm->_cursorId = selId;
				return;
			}
		}
		if (canInteractAny(_vm->_aniMan, ani, selId)) {
			_vm->_cursorId = selId > 0 ? PIC_CSR_ITN_INV : PIC_CSR_ITN;
			return;
		}
		if (selId) {
			_vm->_cursorId = PIC_CSR_DEFAULT_INV;
			return;
		}
		if (_vm->_objectIdAtCursor == ANI_LIFTBUTTON && ani->_objtype == kObjTypeStaticANIObject && _vm->lift_getButtonIdP(static_cast<AniObject *>(ani)->currStatics()->_id)) {
			_vm->_cursorId = PIC_CSR_LIFT;
			return;
		}
		if (_vm->_sceneRect.right - _vm->_mouseVirtX < 47 && _vm->_sceneRect.right < _vm->_sceneWidth - 1) {
			_vm->_cursorId = PIC_CSR_GOFAR_R;
			return;
		}
		if (_vm->_mouseVirtX - _vm->_sceneRect.left < 47 && _vm->_sceneRect.left > 0) {
			_vm->_cursorId = PIC_CSR_GOFAR_L;
			return;
		}
		_vm->_cursorId = PIC_CSR_DEFAULT;
		return;
	} else {
		_vm->_objectIdAtCursor = 0;

		if (selId) {
			_vm->_cursorId = PIC_CSR_DEFAULT_INV;
			return;
		}
		if (_vm->_sceneRect.right - _vm->_mouseVirtX < 47 && _vm->_sceneRect.right < _vm->_sceneWidth - 1) {
			_vm->_cursorId = PIC_CSR_GOFAR_R;
			return;
		}
		if (_vm->_mouseVirtX - _vm->_sceneRect.left < 47 && _vm->_sceneRect.left > 0) {
			_vm->_cursorId = PIC_CSR_GOFAR_L;
			return;
		}
	}

	_vm->_cursorId = PIC_CSR_DEFAULT;
}

void Module::closeModalObject() {
	_vm->_modalObject->saveload();
	BaseModalObject *tmp = _vm->_modalObject->_parentObj;

	delete _vm->_modalObject;

	_vm->_modalObject = tmp;
}

void Module::messageQueueCallback1(MessageQueue *queue, int par) {
	if (g_ngi->_isSaveAllowed && par == 16) {
		if (g_ngi->_globalMessageQueueList->size() && (*g_ngi->_globalMessageQueueList)[0] != 0) {
			for (uint i = 0; i < g_ngi->_globalMessageQueueList->size(); i++) {
				if ((*g_ngi->_globalMessageQueueList)[i]->_objectFlags & 1)
					if ((*g_ngi->_globalMessageQueueList)[i] != queue && !(*g_ngi->_globalMessageQueueList)[i]->_isFinished)
						return;
			}
		}

		if (g_ngi->_currentScene)
			g_ngi->_gameLoader->writeSavegame(g_ngi->_currentScene, "savetmp.sav", "");
	}
}

bool Module::canSaveGameState() {
	if (_vm->usesXMLProject())
		return _vm->_gameLoader && _vm->_currentScene && _vm->settings().getSaving();

	return _vm->_isSaveAllowed;
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace Fullpipe

} // End of namespace NGI
