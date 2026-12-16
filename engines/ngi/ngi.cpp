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

#include "base/plugins.h"
#include "backends/imgui/imgui.h"
#include "backends/keymapper/keymapper.h"

#include "common/archive.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "audio/mixer.h"

#include "engines/achievements.h"
#include "engines/metaengine.h"
#include "engines/util.h"
#include "graphics/surface.h"

#include "ngi/ngi.h"
#include "ngi/debugger.h"
#include "ngi/determinism.h"
#include "ngi/dialogcontroller.h"
#include "ngi/movieplayer.h"
#include "ngi/scenecontroller.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/pilot7/pilot7.h"
#include "ngi/pilot7/framework.h"
#include "ngi/fullpipe/mobile/arcadeinterface.h"
#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/mobile/inventorycontroller.h"
#include "ngi/fullpipe/mobile/map.h"
#include "ngi/fullpipe/mobile/catalog.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/mobile/statemanager.h"
#include "ngi/fullpipe/mobile/notebook.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/exitmanager.h"
#include "ngi/fullpipe/mobile/settings.h"
#include "ngi/fullpipe/mobile/splashscreen.h"
#include "ngi/fullpipe/mobile/waitscreen.h"
#include "ngi/preloadmanager.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/mobile/objhelper.h"
#include "ngi/fullpipe/mobile/tutorialmanager.h"
#include "ngi/fullpipe/mobile/hintmanager.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/mobile/noactionlogger.h"
#include "ngi/debugger/frametimes.h"
#include "ngi/debugger/testmode.h"
#include "ngi/debugger/debugtools.h"
#include "ngi/fullpipe/mobile/tremble.h"
#include "ngi/detection.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/messagequeuebuilder.h"
#include "ngi/behavior.h"
#include "ngi/modal.h"
#include "ngi/input.h"
#include "ngi/motion.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/floaters.h"
#include "ngi/console.h"
#include "ngi/fullpipe/constants.h"
namespace NGI {

NGIEngine *g_ngi = nullptr;
Fullpipe::Vars *g_vars = nullptr;

NGIEngine::NGIEngine(OSystem *syst, const NGIGameDescription *gameDesc) :
	Engine(syst),
	_gameDescription(gameDesc),
	_gameVersion(gameDesc->gameVersion),
	_engineLine(gameDesc->engineLine),
	_rnd("ngi"),
	_renderResources(new RenderResources()),
	_gameProject(nullptr),
	_modalObject(nullptr),
	_currSoundList1(),
	_mapTable() {

	// Setup mixer
	if (!_mixer->isReady()) {
		warning("Sound initialization failed.");
	}

	syncSoundSettings();
	_sfxVolume = ConfMan.getInt("sfx_volume") * 39 - 10000;
	_musicVolume = ConfMan.getInt("music_volume");

	setDebugger(new Console(this));

	_gameProjectVersion = 0;
	_pictureScale = 8;
	_scrollSpeed = 0;
	_currSoundListCount = 0;

	_updateTicks = 0;
	_lastInputTicks = 0;
	_lastButtonUpTicks = 0;

	_currArchive = nullptr;

	_soundEnabled = true;
	_flgSoundList = true;

	_inputController = nullptr;
	_inputDisabled = false;

	_normalSpeed = true;

	_currentCheat = -1;
	_currentCheatPos = 0;

	_liftEnterMQ = nullptr;
	_liftExitMQ = nullptr;
	_lift = nullptr;
	_lastLiftButton = nullptr;
	_liftX = 0;
	_liftY = 0;

	_gameContinue = true;
	_needRestart = false;
	_flgPlayIntro = true;
	_gamePaused = false;
	_inputArFlag = false;
	_recordEvents = false;
	_mainMenu_debugEnabled = false;

	_flgGameIsRunning = true;

	_isProcessingMessages = false;

	_musicAllowed = -1;
	_musicGameVar = nullptr;
	_musicMinDelay = 0;
	_musicMaxDelay = 0;
	_musicLocal = 0;
	_trackStartDelay = 0;

	_stream2playing = false;

	_numSceneTracks = 0;
	_sceneTrackHasSequence = false;
	_sceneTrackIsPlaying = false;

	_aniMan = nullptr;
	_aniMan2 = nullptr;
	_currentScene = nullptr;
	_loaderScene = nullptr;
	_scene2 = nullptr;
	_scene3 = nullptr;
	_messageHandlers = nullptr;

	_updateScreenCallback = nullptr;
	_updateCursorCallback = nullptr;

	_msgX = 0;
	_msgY = 0;
	_msgObjectId2 = 0;
	_msgId = 0;
	_mouseVirtX = 0;
	_mouseVirtY = 0;

	_currSelectedInventoryItemId = 0;

	_cursorId = 0;

	_keyState = Common::KEYCODE_INVALID;
	_buttonState = 0;

	_updateFlag = true;
	_flgCanOpenMap = true;

	_sceneWidth = 1;
	_sceneHeight = 1;

	_inventoryScene = nullptr;
	_inventory2 = nullptr;

	_minCursorId = 0xffff;
	_maxCursorId = 0;
	_objectAtCursor = nullptr;
	_objectIdAtCursor = 0;

	_arcadeOverlay = nullptr;
	_arcadeOverlayHelper = nullptr;
	_arcadeOverlayX = 0;
	_arcadeOverlayY = 0;
	_arcadeOverlayMidX = 0;
	_arcadeOverlayMidY = 0;

	_isSaveAllowed = true;

	g_ngi = this;
	g_vars = new Fullpipe::Vars;

	_game.reset(createGameModule(this));
}

int defaultUpdateCursor() {
	g_ngi->updateCursorCommon();

	return g_ngi->_cursorId;
}

bool NGIEngine::doSetScene(const Entrance &entrance) {
	return _game->doSetScene(entrance);
}

bool NGIEngine::canSaveGameStateCurrently(Common::U32String *) {
	return _game->canSaveGameState();
}

NGIEngine::~NGIEngine() {
	clearMessageHandlers();
	delete g_vars;
	g_vars = nullptr;
}

Fullpipe::Settings &NGIEngine::settings() {
	if (!_settings)
		_settings.reset(new Fullpipe::Settings());
	return *_settings;
}

PhysMaterials &NGIEngine::physMaterials() {
	if (!_physMaterials)
		_physMaterials.reset(new PhysMaterials());
	return *_physMaterials;
}

PhysRegistrator &NGIEngine::physRegistrator() {
	if (!_physRegistrator)
		_physRegistrator.reset(new PhysRegistrator());
	return *_physRegistrator;
}

void NGIEngine::restartGame() {
	if (getGameGID() == GID_PILOT7) {
		Pilot7::restartGame();
		return;
	}

	_floaters->deleteAllFlies();
	if (_tremble)
		_tremble->onHide();

	clearGlobalMessageQueueList();
	clearMessages();

	initObjectStates();

	if (_scene2) {
		_scene2->getAniMan();
		_scene2 = nullptr;
	}

	if (_currentScene) {
		_gameLoader->unloadScene(_currentScene->_sceneId);

		_currentScene = nullptr;
	}

	_gameLoader->restoreDefPicAniInfos();

	if (usesXMLProject()) {
		_inventory->removeAllItems();
		_inventory->addItem("ANI_INV_MAP", 1);
	} else {
		getGameLoaderInventory()->removeAllItems();
		getGameLoaderInventory()->addItem(ANI_INV_MAP, 1);
		getGameLoaderInventory()->recalcItemPos();
	}

	initMap();

	if (_flgPlayIntro) {
		_gameLoader->loadScene(SC_INTRO1);
		_gameLoader->setScene(SC_INTRO1, TrubaUp);
	} else {
		_gameLoader->loadScene(SC_1);
		_gameLoader->setScene(SC_1, TrubaLeft);
	}
}

bool NGIEngine::shouldQuit() {
	return !_gameContinue || Engine::shouldQuit();
}

// D6508: the original has no load with overlay scenes open (tutorial, chapter screen): they message scene 0
void NGIEngine::dismissOverlaysForLoad() {
	while (_sceneStack.size() > 1)
		popScene();
}

// D6509: BTN_SKIP of CTutorialController::OnGuiEvent without the tasks (the save has its own)
void NGIEngine::endTutorialsAfterLoad() {
	if (!_tutorialManager || !_inventory)
		return;
	_tutorialManager->deactivate(false);
	static_cast<Fullpipe::InventoryController *>(_inventory->_controller.get())->setHelperVisible(false);
	if (GuiElement *skip = _inventory->_guiManager->getElement("BTN_SKIP"))
		skip->hideAndDeactivate();
}

Common::Error NGIEngine::loadGameState(int slot) {
	if (getGameGID() == GID_PILOT7) {
		while (_modalObject)
			deleteModalObject();

		if (Pilot7::loadGame(slot))
			return Common::kNoError;

		return Common::kReadingFailed;
	}

	deleteModalObject();
	dismissOverlaysForLoad();

	if (!_gameLoader->readSavegame(getMetaEngine()->getSavegameFile(slot, _targetName.c_str()).c_str()))
		return Common::kReadingFailed;
	endTutorialsAfterLoad();
	return Common::kNoError;
}

Common::Error NGIEngine::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	if (getGameGID() == GID_PILOT7) {
		if (Pilot7::saveGame(slot, description))
			return Common::kNoError;

		return Common::kWritingFailed;
	}

	if (_gameLoader->writeSavegame(_currentScene, getMetaEngine()->getSavegameFile(slot, _targetName.c_str()).c_str(), description, isAutosave))
		return Common::kNoError;
	else
		return Common::kWritingFailed;
}

Common::String NGIEngine::getSaveStateName(int slot) const {
	return getMetaEngine()->getSavegameFile(slot, _targetName.c_str());
}

Common::Error NGIEngine::initGame() {
	_behaviorManager.reset(new BehaviorController);

	_sceneRect.left = 0;
	_sceneRect.top = 0;
	_sceneRect.right = 799;
	_sceneRect.bottom = 599;

	_floaters.reset(new Fullpipe::FlyPack);
	_globalPalette = &_defaultPalette;

	if (debugChannelSet(-1, kDebugXML))
		loadGameObjH();

	int scene = 0;
	if (ConfMan.hasKey("boot_param"))
		scene = convertScene(ConfMan.getInt("boot_param"));

	if (ConfMan.hasKey("save_slot"))
		scene = -1;

	switch (getGameGID()) {
	case GID_FULLPIPE:
	case GID_MDREAM:
		if (!loadGam(getGameFile(), scene))
			return Common::kNoGameDataFoundError;
		break;
	case GID_PILOT7:
		if (!Pilot7::load(scene))
			return Common::kNoGameDataFoundError;
		break;
	default:
		warning("Unknown GID");
		return Common::kUnsupportedGameidError;
	}

	if (ConfMan.hasKey("save_slot")) {
		loadGameState(ConfMan.getInt("save_slot"));
	}

#if 0
	loadAllScenes();
#endif

	_system->warpMouse(400 + _wideOfs, 300);
	return Common::kNoError;
}

bool NGIEngine::handleGuiEvent(const Common::Event &rawEvent) {
	// sub_E833C: a touch moves the mouse to its point first, the move selects a button
	if (rawEvent.type == Common::EVENT_LBUTTONDOWN && usesXMLProject()) {
		Common::Event move(rawEvent);
		move.type = Common::EVENT_MOUSEMOVE;
		handleGuiEvent(move);
	}
	Common::Event event(rawEvent);
	// D47, accepted deviation: the cursor follows the mouse as on Windows, not only a touch
	// (CCursorController::OnMouseMove). noRandom keeps the device rule for the tests
	if (event.type == Common::EVENT_LBUTTONDOWN)
		_touchDown = true;
	if (event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_LBUTTONUP || event.type == Common::EVENT_RBUTTONDOWN ||
			event.type == Common::EVENT_RBUTTONUP || (event.type == Common::EVENT_MOUSEMOVE && (_touchDown || !determinismActive()))) {
		_mouseScreenPos = event.mouse;
		// CRender::EventProc: CCursorController::OnMouseMove gets the display pixel
		if (_inputController)
			_inputController->onMouseMove(event.mouse.x + _wideOfs, event.mouse.y);
	}
	if (event.type == Common::EVENT_LBUTTONUP)
		_touchDown = false;
	// CRender::EventProc: CGame::OnMouse* get CCursorController::RecalcPos (F563E) of the pointer
	if (_inputController && (event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_LBUTTONUP ||
			event.type == Common::EVENT_RBUTTONDOWN || event.type == Common::EVENT_RBUTTONUP || event.type == Common::EVENT_MOUSEMOVE)) {
		float gameX;
		float gameY;
		_inputController->recalcPos(event.mouse.x + _wideOfs, event.mouse.y, gameX, gameY);
		event.mouse.x = static_cast<int16>(gameX);
		event.mouse.y = static_cast<int16>(gameY);
	}
	if (event.type == Common::EVENT_SCREEN_CHANGED) {
		return true;
	} else if (_sceneStack.size() > 1 || (usesXMLProject() && _gameVersion >= 201501 && !_modalObject)) {
		// CGame::OnMouse*: the current scene gets the event, the dialogs are scenes on the stack too
		return handleSceneStackEvent(event);
	} else if (_modalObject) {
		const bool back = (event.type == Common::EVENT_KEYUP &&
				(event.kbd.keycode == Common::KEYCODE_ESCAPE || event.kbd.keycode == Common::KEYCODE_AC_BACK)) ||
			(event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_END && event.customType == kActionCloseDialog);
		// XML projects: the notebook also scratches off hints and shows the hover of its buttons
		const bool pointer = usesXMLProject() && (event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_MOUSEMOVE);
		if (event.type == Common::EVENT_LBUTTONUP || back || pointer) {
			Command cmd;
			cmd._cmd = kCmdMessage;
			cmd._messageNum = back ? kMsgKeyUp : (event.type == Common::EVENT_LBUTTONDOWN ? kMsgLButtonDown :
				(event.type == Common::EVENT_MOUSEMOVE ? kMsgMouseMove : kMsgLButtonUp));
			cmd._x = event.mouse.x;
			cmd._y = event.mouse.y;
			cmd._param = back ? kActionCloseDialog : 0;
			_modalObject->handleMessage(&cmd);
		}
	} else {
		GuiManager *manager = _currentScene->_guiManager.get();
		// CGame::OnMouse*: a hit inventory handles the event alone, else the scene and then the inventory
		if (inventoryHitByMouseEvent(event)) {
			sendInventoryMouseEvent(event);
			return true;
		}
		const bool handled = handleSceneEvent(event, manager);
		if ((event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_LBUTTONUP || event.type == Common::EVENT_RBUTTONDOWN ||
				event.type == Common::EVENT_RBUTTONUP || event.type == Common::EVENT_MOUSEMOVE) && isInventoryEnabled())
			sendInventoryMouseEvent(event);
		return handled;
	}
	return false;
}

// The part of the event handling of the current scene: the controller touch, then the scene GUI
bool NGIEngine::handleSceneEvent(const Common::Event &event, GuiManager *manager) {
	{
		// CFPController::OnMouseLKeyDown/Up: the touch scrolls the scene or sends the hero to its end
		const bool sceneTouch = usesXMLProject();
		Fullpipe::FPController &controller = Fullpipe::sceneController(*_currentScene);
		const float scrollX = _currentScene->_x;
		const float scrollY = _currentScene->_y;
		const float sceneX = event.mouse.x + scrollX;
		const float sceneY = event.mouse.y + scrollY;
		const bool onGui = manager && manager->hit(sceneX, sceneY, scrollX, scrollY);
		if (sceneTouch && event.type == Common::EVENT_LBUTTONDOWN && !onGui)
			controller.onMouseLKeyDown(0, sceneX, sceneY);
		if (sceneTouch && event.type == Common::EVENT_MOUSEMOVE)
			controller.onMouseMove(0, sceneX, sceneY);
		if (sceneTouch && event.type == Common::EVENT_LBUTTONUP) {
			if (onGui) {
				controller.onMouseLKeyUpTop(0, sceneX, sceneY);
				controller.resetSwipeParams(); // the touch started on the scene and ended over a button
			} else {
				// CScene::OnMouseLKeyUp: controller (Top), GUI, controller, then the interaction at the point
				_currentScene->onMouseLKeyUp(0, event.mouse.x, event.mouse.y);
				return true;
			}
		}
		if (!manager)
			return false;
		GuiManager &gui = *manager;
		switch (event.type) {
		case Common::EVENT_KEYDOWN:
			if (const uint32 key = androidKeyCode(event.kbd.keycode))
				gui.onKeyDown(key);
			if (event.kbd.ascii)
				gui.onChar(event.kbd.ascii);
			break;
		case Common::EVENT_KEYUP:
			if (const uint32 key = androidKeyCode(event.kbd.keycode))
				gui.onKeyUp(key);
			break;
		case Common::EVENT_MOUSEMOVE:
		case Common::EVENT_LBUTTONDOWN:
		case Common::EVENT_LBUTTONUP:
		case Common::EVENT_RBUTTONDOWN:
		case Common::EVENT_RBUTTONUP:
			gui.onMouseMove(0, sceneX, sceneY, scrollX, scrollY);
			if (event.type == Common::EVENT_LBUTTONDOWN)
				gui.onMouseLKeyDown(0, sceneX, sceneY, scrollX, scrollY);
			else if (event.type == Common::EVENT_LBUTTONUP)
				gui.onMouseLKeyUp(0, sceneX, sceneY, scrollX, scrollY);
			else if (event.type == Common::EVENT_RBUTTONDOWN)
				gui.onMouseRKeyDown(0, sceneX, sceneY, scrollX, scrollY);
			else if (event.type == Common::EVENT_RBUTTONUP)
				gui.onMouseRKeyUp(0, sceneX, sceneY, scrollX, scrollY);
			return true;
		default:
			break;
		}
	}
	return false;
}

// CGame::IncrementLoadingPercent (FC288)
void NGIEngine::incrementLoadingPercent(int count) {
	if (!_splashScreen)
		return;
	for (int i = 0; i < count; i++)
		_splashScreen->message("MSG_INC_LOAD_PERCENT", Common::String(), nullptr);
}

// recordings and tests use --boot-param and skip the splash; --debugflags=splash shows it too
bool NGIEngine::splashWanted() const {
	return usesXMLProject() && _gameVersion >= 201501 && (!ConfMan.getInt("boot_param") || debugChannelSet(-1, kDebugSplash));
}

// CGame::Create: CRender::Init, the window of the 201509 builds is 16:9 unless the option is off
void NGIEngine::initRender(int width, int height) {
	const bool screenFit = usesXMLProject() && _gameVersion >= 201501;
	const bool wide = screenFit && (!ConfMan.hasKey("widescreen") || ConfMan.getBool("widescreen"));
	_render.init(width, height, width + (wide ? 2 * kWideMargin : 0), height, screenFit, false, 2);
	_wideOfs = static_cast<int>(floorf(_render._offsetX + 0.5f));
}

// The 800x600 area stays in the middle, the margins show more scenery (up to 159 pixels beyond it)
Common::Error NGIEngine::initScreen(int width, int height) {
	initRender(width, height);
	initGraphics(width + 2 * _wideOfs, height, nullptr);
	const Graphics::PixelFormat format = _system->getScreenFormat();
	if (format.isCLUT8())
		return Common::kUnsupportedColorMode;
	_backgroundSurface.create(width + 2 * _wideOfs, height, format);
	if (_gameVersion >= 202104 && usesXMLProject()) {
		// the texture sizes of the project are needed (CRender::Init is part of CGame::Create)
		if (!_gameProject && _gameLoader)
			_gameProject = _gameLoader->_gameProject.get();
		_render.loadWidescreenBgr();
	}
	_isSaveAllowed = false;
	return Common::kNoError;
}

void NGIEngine::initXmlSettings() {
	// the achievements of ScummVM stand in for Google Play (CAchievement::AddActivatingCounter)
	if (_gameVersion >= 201501) {
		AchMan.setActiveDomain(getMetaEngine()->getAchievementsInfo(ConfMan.getActiveDomainName()));
		// the settings set sound 60 and music 30 until they are set (CBaseSettings::CBaseSettings)
		settings();
		syncSoundSettings();
	}
}

void NGIEngine::setupXmlKeymaps() {
	Common::Keymapper *mapper = _system->getEventManager()->getKeymapper();
	mapper->disableAllGameKeymaps();
	mapper->setGameKeymapState("ngi-default", true);
}

// CSplashScreenController::StartGame (1A7588): the start scene, then CTaskManager::OnShow
Common::Error NGIEngine::startXmlGame() {
	// Debugging aid: --boot-param=N starts in scene N (1 to 38) through its first entrance
	int startEntranceId = _gameProject->_startEntranceId;
	int startSceneId = _gameProject->_startSceneId;
	if (ConfMan.getInt("boot_param")) {
		// scene + 100 * spot: testmode.h
		testmode_setSpot(ConfMan.getInt("boot_param") / 100);
		startSceneId = convertScene(ConfMan.getInt("boot_param") % 100);
		const Scene *bootScene = _gameProject->findScene(startSceneId);
		if (bootScene && !bootScene->_entrances.empty())
			startEntranceId = bootScene->_entrances.front()._id;
	}
	if (DebugMan.isDebugChannelEnabled(kDebugSkipIntro) && _tutorialManager && _taskManager) {
		// --debugflags=skipIntro: what BTN_SKIP does (CTutorialController::OnGuiEvent), no tutorial
		_tutorialManager->deactivate(false);
		if (!_taskManager->isTaskClosed("FIND_DOMINO_SC3"))
			_taskManager->activateTask("FIND_DOMINO_SC3");
		if (!_taskManager->isTaskClosed("FIND_APPLE_SC4"))
			_taskManager->activateTask("FIND_APPLE_SC4");
	}
	if (!_gameLoader->setScene(startSceneId, startEntranceId))
		return Common::Error(Common::kNoGameDataFoundError, "Could not load the Full Pipe start scene");
	if (_taskManager)
		_taskManager->onShow(); // CTaskManager::OnShow (159428)
	// CSplashScreenController::StartGame (1A7588) hides the pointer pictures (+116); D6401: kept for
	// the tests only (noRandom, clock), the desktop shows them as Windows does (D47)
	if (_gameLoader->_inputController && (determinismActive() || DebugMan.isDebugChannelEnabled(kDebugClock)))
		_gameLoader->_inputController->_pointerShown = false;
	return Common::kNoError;
}

Common::Error NGIEngine::run() {
	if (determinismActive())
		determinismSeed();
	// CGame::Destroy (FD124) clears +100 when the game ends
	struct RunningFlag {
		bool &_flag;
		explicit RunningFlag(bool &flag) : _flag(flag) {}
		~RunningFlag() { _flag = false; }
	} runningFlag(_gameRunning);
	_globalMessageQueueList.reset(new GlobalMessageQueueList);
	_aniHandler.reset(new AniHandler);
	const bool timedUpdates = _gameVersion >= 201501;
	int width = 800, height = 600;
	Common::Error result = Common::kNoError;
	bool splash = false;
	if (usesXMLProject()) {
		if (getGameGID() != GID_FULLPIPE)
			return Common::kUnsupportedGameidError;
		_gameLoader.reset(new GameLoader());
		_floaters.reset(new Fullpipe::FlyPack);
		// the wide screen margin is needed while the data loads (CInventory::Init, GUI elements)
		initRender(width, height);
		splash = splashWanted();
		if (splash) {
			// CGame::Create: the graphics, then the splash that loads and starts the game
			result = _gameLoader->openProject("data/FullPipe.xml", width, height);
			if (result.getCode() == Common::kNoError)
				result = initScreen(width, height);
			if (result.getCode() != Common::kNoError)
				return result;
			_gameProject = _gameLoader->_gameProject.get();
			setupXmlKeymaps();
			_gameRunning = true; // CGame::Run (FC19E)
			result = Fullpipe::runSplash();
			if (result.getCode() != Common::kNoError)
				return result;
		} else {
			// CGame::Create (FDD50): CRender::Init before CGame::CreateContent
			result = _gameLoader->openProject("data/FullPipe.xml", width, height);
			if (result.getCode() == Common::kNoError)
				result = initScreen(width, height);
			_gameRunning = true; // the load runs inside CGame::Run (FC19E) as the splash's does: the wait screen draws in it
			if (result.getCode() == Common::kNoError)
				result = _gameLoader->createContent();
			if (result.getCode() == Common::kNoError)
				result = _gameLoader->createControllers(nullptr);
			if (result.getCode() != Common::kNoError)
				return result;
			_gameProject = _gameLoader->_gameProject.get();
			initXmlSettings();
		}
	}

	if (!splash) {
		if (!usesXMLProject()) {
			result = initScreen(width, height);
			if (result.getCode() != Common::kNoError)
				return result;
		}

		_gameRunning = true; // CGame::Run (FC19E)
		if (usesXMLProject()) {
			setupXmlKeymaps();
			result = startXmlGame();
			if (result.getCode() != Common::kNoError)
				return result;
		} else {
			result = initGame();
			if (result.getCode() != Common::kNoError)
				return result;
		}
	}

	byte brightness = 255;
	if (usesXMLProject() && !shouldQuit()) {
		_currentScene->render();
		if (DebugMan.isDebugChannelEnabled(kDebugBounds))
			_currentScene->renderDebug();
		_system->copyRectToScreen(_backgroundSurface.getPixels(), _backgroundSurface.pitch, 0, 0, _backgroundSurface.w, height);
		_system->updateScreen();
		debugC(1, kDebugDrawing, "Presented first Full Pipe frame for scene %d", _currentScene->_sceneId);
		// the launcher (or -x) loads a save when the game stands: the main screen is shown first
		if (ConfMan.hasKey("save_slot") && canLoadGameStateCurrently()) {
			const Common::Error loaded = loadGameState(ConfMan.getInt("save_slot"));
			if (loaded.getCode() != Common::kNoError)
				warning("Could not load the save slot %d: %s", ConfMan.getInt("save_slot"), loaded.getDesc().c_str());
		}
	}

#ifdef USE_IMGUI
	ImGuiCallbacks callbacks;
	bool drawImGui = debugChannelSet(-1, kDebugImGui);
	callbacks.init = DT::onImGuiInit;
	callbacks.render = drawImGui ? DT::onImGuiRender : nullptr;
	callbacks.cleanup = DT::onImGuiCleanup;
	_system->setImGuiCallbacks(callbacks);
#endif

	uint32 lastUpdate = _system->getMillis();
	// D91 (accepted deviation): a pass starts at most every 1000 / 60 ms (one display frame)
	const double kPassPeriod = 1000.0 / 60.0;
	const bool deterministic = determinismActive();
	if (deterministic)
		determinismStart();
	// CSplashScreenController::StartGame (1A7588): the game, the cursor and the debugger are drawn
	if (_gameVersion >= 201501) {
		_render.addRenderableObject(this);
		_render.addRenderableObject(_gameLoader->_inputController);
		_render.addRenderableObject(&debugger());
	}
	testShotsStart();
	frameTimesStart();
	while (!shouldQuit()) {
		frameTimesBegin();
		const uint32 passStart = _system->getMillis();
		debugC(1, kDebugClock, "CLOCK t %u", passStart);
#ifdef USE_IMGUI
		// For performance reasons, disable the renderer callback if the ImGui debug flag isn't set
		if (debugChannelSet(-1, kDebugImGui) != drawImGui) {
			drawImGui = !drawImGui;
			callbacks.render = drawImGui ? DT::onImGuiRender : nullptr;
			_system->setImGuiCallbacks(callbacks);
		}
#endif
		const bool redraw = updateEvents();
		frameTimesMark(kFramePartEvents);
		if (shouldQuit())
			break;
		const uint32 now = _system->getMillis();
		const uint32 elapsed = now - lastUpdate;
		const bool pilot7 = getGameGID() == GID_PILOT7;
		if (deterministic || timedUpdates || (pilot7 ? Pilot7::updateDue(elapsed) : elapsed >= 33) || (!pilot7 && !_normalSpeed)) {
			lastUpdate = now;
			// CGame::Update discounts long stalls on Android.
			uint32 step = pilot7 ? Pilot7::g_frameMs : 42;
			if (timedUpdates && !deterministic)
				step = elapsed > 350 ? 15 : elapsed;
			// CGame::Update (FE5C4): the wait mode stops the time, "faster" is 83 ms (also while waiting);
			// the extra updates of --debugflags=fast follow it, else they would run through the wait mode
			uint32 extraStep = 42;
			if (usesXMLProject() && timedUpdates) {
				if (debugger().isPaused()) {
					step = 0;
					extraStep = 0;
				}
				if (debugger().isFaster()) {
					step = 83;
					extraStep = 83;
				}
			}
			// --debugflags=noRandom: a fixed step, and freeze=N stops the updates
			if (deterministic && !determinismAllowUpdate()) {
				_system->updateScreen();
				testShotsCheck();
				_system->delayMillis(5);
				continue;
			}
			frameTimesUpdated();
			result = updateScreen(step, brightness, redraw || (timedUpdates && usesXMLProject()));
			if (result.getCode() != Common::kNoError)
				break;
			// --debugflags=fast: more updates per frame (movements advance one phase per update)
			for (int i = 1; usesXMLProject() && i < testmode_updatesPerFrame(); i++) {
				if (deterministic && !determinismAllowUpdate())
					break;
				result = updateScreen(extraStep, brightness, false);
				if (result.getCode() != Common::kNoError)
					break;
			}
			if (result.getCode() != Common::kNoError)
				break;
		}
		if (!timedUpdates && _needRestart && getGameGID() == GID_PILOT7) {
			Pilot7::restartGame();
			_needRestart = false;
		} else if (!timedUpdates && _needRestart) {
			delete _modalObject;
			freeGameLoader();
			_currentScene = nullptr;
			_updateTicks = 0;
			_globalPalette = &_defaultPalette;

			loadGam(getGameFile());
			_needRestart = false;
		}

		_system->updateScreen();
		frameTimesMark(kFramePartPresent);
		testShotsCheck();
		if (timedUpdates && testmode_updatesPerFrame() <= 1) {
			const double wait = passStart + kPassPeriod - _system->getMillis();
			if (wait > 0)
				_system->delayMillis(static_cast<uint32>(ceil(wait)));
		} else if (pilot7 && testmode_updatesPerFrame() <= 1) {
			_system->delayMillis(Pilot7::passDelay(_system->getMillis() - lastUpdate));
		} else {
			_system->delayMillis(testmode_updatesPerFrame() > 1 ? 1 : timedUpdates ? 10 : 5);
		}
		frameTimesMark(kFramePartSleep);
	}

#ifdef USE_IMGUI
	_system->setImGuiCallbacks(ImGuiCallbacks());
#endif
	frameTimesEnd();

	if (usesXMLProject()) {
		if (_gameVersion >= 201501)
			destroyGame();
		deleteModalObject();
		clearMessages();
		clearGlobalMessageQueueList();
		clearMessageHandlers();
		while (_currSoundListCount)
			_currSoundList1[--_currSoundListCount] = nullptr;
		g_vars->sceneIntro_aniin1man = nullptr;
		g_vars->scene01_picSc01Osk = nullptr;
		g_vars->scene01_picSc01Osk2 = nullptr;
		_aniMan = _aniMan2 = nullptr;
		_currentScene = nullptr;
		_gameProject = nullptr;
		_soundManager.stopAll();
		_gameLoader.reset();
	} else {
		if (getGameGID() == GID_PILOT7)
			Pilot7::storeVolumeToRegistry();
		delete _modalObject;
		freeGameLoader();
		cleanup();
	}
	_backgroundSurface.free();
	return result;
}

bool NGIEngine::updateEvents() {
	if (getGameGID() == GID_PILOT7)
		return Pilot7::updateEvents();

	Common::Event event;
	Common::EventManager *eventMan = _system->getEventManager();
	Command *ex;
	bool redraw = false;

	while (eventMan->pollEvent(event)) {
		// the quit and the return to the launcher save the game when the autosave is on (period not 0)
		if (event.type == Common::EVENT_QUIT || event.type == Common::EVENT_RETURN_TO_LAUNCHER)
			autosaveOnQuit();
		// the game works in the coordinates of its 800x600 area, not of the widescreen
		event.mouse.x -= _wideOfs;
		if (_gameVersion >= 201501) {
			redraw |= handleGuiEvent(event);
			continue;
		}
		switch (event.type) {
		case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
			if (_inputArFlag)
				break;

			ex = new Command(0, kCmdMessage, kMsgKeyDown, 0, 0, 0, 1, 0, 0, 0);
			ex->_param = event.customType;
			ex->_excFlags |= 3;
			ex->handle();
			break;
		case Common::EVENT_KEYDOWN:
			_keyState = event.kbd.keycode;

			// mainWindowProc (402F10): key down is ignored with the replay flag and for key repeats
			if (_inputArFlag)
				break;

			switch (event.kbd.keycode) {
			case Common::KEYCODE_SPACE:
				if (_gamePaused) {
					if (_modalObject) {
						if (_modalObject->init(42)) {
							_modalObject->update();
						} else {
							deleteModalObject();
						}
					} else {
						_gameLoader->updateContent(42);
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
				if (_gamePaused) {
					_gamePaused = 0;
					_flgGameIsRunning = true;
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
			if (!_inputArFlag) {
				ex = new Command(0, kCmdMessage, kMsgKeyUp, 0, 0, 0, 1, 0, 0, 0);
				ex->_param = event.kbd.keycode;
				ex->_excFlags |= 3;
				ex->handle();
			}
			_keyState = Common::KEYCODE_INVALID;
			break;
		case Common::EVENT_MOUSEMOVE:
			// --debugflags=noRandom: the pointer over the window does not count (top hover shows the map)
			if (determinismActive())
				break;
			if (_recordEvents) {
				ex = new Command(0, kCmdMessage, kMsgMouseMove, event.mouse.x, event.mouse.y, 0, 1, 0, 0, 0);
				ex->_excFlags |= 3;
				ex->handle();
			}

			_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_QUIT:
			return redraw;
		case Common::EVENT_RBUTTONDOWN:
			if (!_inputArFlag && (_updateTicks - _lastInputTicks) >= 2) {
				ex = new Command(0, kCmdMessage, kMsgRButtonDown, event.mouse.x, event.mouse.y, 0, 1, 0, 0, 0);
				ex->_excFlags |= 3;
				_lastInputTicks = _updateTicks;
				ex->handle();
			}
			_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_LBUTTONDOWN:
			if (!_inputArFlag && (_updateTicks - _lastInputTicks) >= 2) {
				ex = new Command(0, kCmdMessage, kMsgLButtonDown, event.mouse.x, event.mouse.y, 0, 1, 0, 0, 0);

				ex->_sceneClickX = _sceneRect.left + ex->_x;
				ex->_sceneClickY = _sceneRect.top + ex->_y;
				ex->_param = getGameLoaderInventory()->getSelectedItemId();
				ex->_excFlags |= 3;
				_lastInputTicks = _updateTicks;
				ex->handle();
			}
			_mouseScreenPos = event.mouse;
			break;
		case Common::EVENT_LBUTTONUP:
			if (!_inputArFlag && (_updateTicks - _lastButtonUpTicks) >= 2) {
				ex = new Command(0, kCmdMessage, kMsgLButtonUp, 0, 0, 0, 1, 0, 0, 0);
				ex->_excFlags |= 3;
				_lastButtonUpTicks = _updateTicks;
				ex->handle();
			}
			_mouseScreenPos = event.mouse;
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

Fullpipe::ArcadeInterface &NGIEngine::arcadeInterface() {
	if (!_arcadeInterface)
		_arcadeInterface.reset(new Fullpipe::ArcadeInterface());
	return *_arcadeInterface;
}

DialogController &NGIEngine::dialogController() {
	if (!_dialogController)
		_dialogController.reset(new DialogController());
	return *_dialogController;
}

MoviePlayer &NGIEngine::moviePlayer() {
	if (!_moviePlayer)
		_moviePlayer.reset(new MoviePlayer());
	return *_moviePlayer;
}

Debugger &NGIEngine::debugger() {
	if (!_debugger)
		_debugger.reset(new Debugger());
	return *_debugger;
}

MessageQueueBuilder &NGIEngine::messageQueueBuilder() {
	if (!_messageQueueBuilder)
		_messageQueueBuilder.reset(new MessageQueueBuilder());
	return *_messageQueueBuilder;
}

void NGIEngine::freeGameLoader() {
	if (getGameGID() == GID_PILOT7) {
		Pilot7::GameLoader_freeMem();
		return;
	}

	_preloadManager.reset();
	// the effects of the tremble items belong to the scenes that are destroyed with the loader
	_tremble.reset();
	// the help items point into the scene SC_HELP and the interactions of the loader
	_help.reset();
	_arcadeInterface.reset();
	_dialogController.reset();
	_moviePlayer.reset();
	_debugger.reset(); // CGame::Destroy (FD124)
	setCursor(0);
	_floaters->deleteAllFlies();
	_gameLoader.reset();
	_currentScene = nullptr;
	_scene2 = nullptr;
	_loaderScene = nullptr;
}

// CGame::OnHide (FC16C); +112 is the settings, +8 of them the current profile
void NGIEngine::onHide() {
	if (_settings && _settings->_player != -1) {
		for (uint i = 0; i < _sceneStack.size(); i++)
			_sceneStack[i]->onHide();
	}
	_sceneStack.clear();
}

// CGame::Destroy (FD124); fader, render and sounds are members here and go with the engine
void NGIEngine::destroyGame() {
	_gameRunning = false;
	onHide();
	if (_preloadManager)
		_preloadManager->unloadAll();
	_moviePlayer.reset();
	if (_gameProject) {
		// the scenes of the list +56, last one first; the map +32 only forgets them
		for (SceneTagList::iterator tag = _gameProject->_sceneTagList->end(); tag != _gameProject->_sceneTagList->begin();) {
			--tag;
			delete tag->_scene;
			tag->_scene = nullptr;
		}
	}
	delete _inventory;
	_inventory = nullptr;
	_waitScreen.reset();
	_splashScreen.reset();
	_dialogController.reset();
	_textContainer.reset();
	_debugger.reset();
	_preloadManager.reset();
	_fontList.clear();
	_fonts.clear();
	if (_gameLoader) {
		delete _gameLoader->_interactionController;
		_gameLoader->_interactionController = nullptr;
		delete _gameLoader->_inputController;
		_gameLoader->_inputController = nullptr;
	}
	_physRegistrator.reset();
	_physMaterials.reset();
	_messageQueueBuilder.reset();
}

void NGIEngine::cleanup() {
	//cleanRecorder();
	clearMessageHandlers();
	clearMessages();
	_globalMessageQueueList->compact();

	for (uint i = 0; i < _globalMessageQueueList->size(); i++)
		delete (*_globalMessageQueueList)[i];

	stopAllSoundStreams();
}

void NGIEngine::deleteModalObject() {
	if (!_modalObject)
		return;

	if (getGameGID() == GID_PILOT7) {
		Pilot7::modalClosed();

		return;
	}

	_modalObject->saveload();
	BaseModalObject *tmp = _modalObject->_parentObj;

	delete _modalObject;

	_modalObject = tmp;
}

// CGame::OnStartQueue (FCD3C); +4 (the game is serializable) is taken as set
void NGIEngine::onStartQueue(uint32 queueId, uint32 sceneId) {
	if (!_serializable)
		return;

	// CGObject::SaveXml, not the CGame one
	if (!_snapshotTaken && _gameVersion >= 201501)
		GObject::saveXml(true);
	_snapshotTaken = true;
	if (_gameLoader && _gameLoader->_interactionController)
		_gameLoader->_interactionController->onStartQueue();
	if (_inventory)
		_inventory->onStartQueue();
	for (uint i = 0; i < _sceneStack.size(); i++) {
		// CGame::OnStartQueue (FCD3C) skips scenes that are not serializable (CGObject +4)
		if (_gameVersion < 201501 || _sceneStack[i]->_serializable)
			_sceneStack[i]->onStartQueue(queueId, sceneId);
	}
}

// CGame::OnStopQueue (FCD96)
void NGIEngine::onStopQueue() {
	_snapshotTaken = false;
	if (_gameLoader && _gameLoader->_interactionController)
		_gameLoader->_interactionController->onStopQueue();
	if (_inventory)
		_inventory->onStopQueue();
	for (uint i = 0; i < _sceneStack.size(); i++) {
		if (_gameVersion < 201501 || _sceneStack[i]->_serializable)
			_sceneStack[i]->onStopQueue();
	}
}

// CGame::Render (FC56C): scene stack or scene, inventory, dialog text, wide bars
void NGIEngine::renderObject() {
	if (_gameVersion >= 202104)
		_render.drawWidescreenBgr();
	if (_sceneStack.size() > 1) {
		renderSceneStack();
		if (_frameBrightness < 255)
			drawAlphaRectangle(0, 0, _backgroundSurface.w, _backgroundSurface.h, _frameBrightness);
	} else if (_currentScene) {
		_currentScene->render();
		if (DebugMan.isDebugChannelEnabled(kDebugBounds))
			_currentScene->renderDebug();
		// the scene says whether the inventory is drawn (not in the intro)
		if (isInventoryRendered())
			_inventory->render();
		if (_updateScreenCallback)
			_updateScreenCallback();
		if (_frameBrightness < 255)
			drawAlphaRectangle(0, 0, _backgroundSurface.w, _backgroundSurface.h, _frameBrightness);
	}
	dialogController().render(0, 0);
	_render.drawWidescreenOfs();
}

// CRender::RenderScene and Present of the 201509 builds
void NGIEngine::drawFrame(byte brightness) {
	_frameBrightness = brightness;
	_render.renderScene();
	frameTimesMark(kFramePartDraw);
	_system->copyRectToScreen(_backgroundSurface.getPixels(), _backgroundSurface.pitch, 0, 0, _backgroundSurface.w, _backgroundSurface.h);
}

Common::Error NGIEngine::updateScreen(uint32 elapsed, byte &brightness, bool redraw) {
	const bool timedUpdates = _gameVersion >= 201501;
	if (!timedUpdates) {
		_mouseVirtX = _mouseScreenPos.x + _sceneRect.left;
		_mouseVirtY = _mouseScreenPos.y + _sceneRect.top;
	}

	// CGame::Update (FE5C4): every call draws and presents first, then UpdateContent runs;
	// redraw is false for the extra updates of --debugflags=fast: they draw only when the update asks
	bool drawn = false;
	// +101 is set around the render, a nested call does not render
	if (timedUpdates && redraw && !_modalObject && usesXMLProject() && !_renderLock) {
		_renderLock = true;
		drawFrame(brightness);
		_renderLock = false;
		drawn = true;
	}

	Scene *scene = _currentScene;
	// Android dialogs are scenes on the stack: only the scene on top is updated (CGame::UpdateContent)
	const bool hadDialog = timedUpdates && _sceneStack.size() > 1;
	const bool hadModal = _modalObject != nullptr || hadDialog;
	if (hadDialog)
		redraw = true;
	// CGame::Update (FE5C4): a movie that plays is updated instead of UpdateContent
	const bool moviePlays = timedUpdates && _moviePlayer && _moviePlayer->isPlaying();
	if (moviePlays)
		_moviePlayer->update();
	if (!moviePlays && !_modalObject && (timedUpdates || _flgGameIsRunning)) {
		redraw |= _gameLoader->updateContent(elapsed);
		if (!hadDialog) {
			if (timedUpdates)
				processMessages();
			if (usesXMLProject() && !_gameLoader->_preloadSceneId)
				updateSceneLogic(elapsed);
		}
	}
	const bool renderScene = !_modalObject;
	if (_modalObject && (timedUpdates || _flgGameIsRunning)) {
		// Android begins updating a newly opened dialog on the following tick.
		if ((!timedUpdates || hadModal) && !_modalObject->init(elapsed))
			deleteModalObject();
		redraw = true;
	}

	if (timedUpdates && scene != _currentScene) {
		if (scene->_guiManager)
			scene->_guiManager->onHide();
		stopAllSounds(Sound::kSpeech);
		stopAllSounds(Sound::kEffect);
		if (_currentScene->_behaviorController)
			_currentScene->_behaviorController->onShow(*_currentScene);
		debugC(2, kDebugDrawing, "Switched scene from %d to %d", scene->_sceneId, _currentScene->_sceneId);
		redraw = true;
	}
	// CGame::Update (FE5C4): DoSetScene runs whenever a scene is pending
	if (timedUpdates && _gameLoader->_preloadSceneId) {
		if (!_gameLoader->setScene(_gameLoader->_preloadSceneId, _gameLoader->_preloadEntranceId))
			return Common::Error(Common::kNoGameDataFoundError, "Could not enter the requested scene");
		brightness = 255;
		redraw = true;
	}

	frameTimesMark(kFramePartUpdate);
	if (_modalObject) {
		if (timedUpdates || _flgGameIsRunning)
			_modalObject->update();
		if (timedUpdates && redraw && !drawn) {
			dialogController().render(0, 0);
			_render.drawWidescreenOfs();
			if (usesXMLProject() && _inputController)
				_inputController->render();
			_system->copyRectToScreen(_backgroundSurface.getPixels(), _backgroundSurface.pitch, 0, 0, _backgroundSurface.w, _backgroundSurface.h);
		}
	} else if (drawn) {
		// drawn at the start of the call
	} else if (timedUpdates) {
		if (redraw)
			drawFrame(brightness);
	} else if (_currentScene && renderScene) {
		_currentScene->render();
		if (DebugMan.isDebugChannelEnabled(kDebugBounds))
			_currentScene->renderDebug();
		// CGame::Render: the scene says whether the inventory is drawn (not in the intro)
		if (usesXMLProject() ? isInventoryRendered() : _inventoryScene != nullptr) {
			if (usesXMLProject())
				_inventory->render();
			else
				_inventory2->render();
		}
		if (_updateScreenCallback)
			_updateScreenCallback();
		if (brightness < 255)
			drawAlphaRectangle(0, 0, _backgroundSurface.w, _backgroundSurface.h, brightness);
	} else if (renderScene && getGameGID() == GID_PILOT7) {
		// updateScreen (401660): without a scene the screen is black
		_backgroundSurface.fillRect(Common::Rect(0, 0, 800, 600), _backgroundSurface.format.RGBToColor(0, 0, 0));
	}

	frameTimesMark(kFramePartDraw);
	if (!timedUpdates && !determinismActive())
		_inputController->render(_mouseScreenPos.x, _mouseScreenPos.y);
	++_updateTicks;
	return Common::kNoError;
}

int NGIEngine::getStateValue(const Common::String &name, const char *state) {
	if (_stateManager)
		return _stateManager->getStateValue(name, state);

	GameVar *var = _gameLoader->_gameVar->getSubVarByName("OBJSTATES");

	if (!var) {
		var = _gameLoader->_gameVar->addSubVarAsInt("OBJSTATES", 0);
	}

	var = var->getSubVarByName(name);
	if (var) {
		var = var->getSubVarByName("ENUMSTATES");
		if (var)
			return var->getSubVarAsInt(state);
	}

	return 0;
}

int NGIEngine::getStateId(const Common::String &objname) {
	if (_stateManager)
		return _stateManager->getStateId(objname);

	GameVar *var = _gameLoader->_gameVar->getSubVarByName("OBJSTATES");

	if (var)
		return var->getSubVarAsInt(objname);

  return 0;
}

void NGIEngine::setState(const Common::String &name, int state) {
	if (_stateManager) {
		_stateManager->setState(name, state);
		return;
	}

	GameVar *var = _gameLoader->_gameVar->getSubVarByName("OBJSTATES");

	if (!var) {
		var = _gameLoader->_gameVar->addSubVarAsInt("OBJSTATES", 0);
	}

	var->setSubVarAsInt(name, state);
}

void NGIEngine::setState(const Common::String &name, const Common::String &stateTitle) {
	if (_stateManager)
		_stateManager->setState(name, stateTitle);
	else
		setState(name, getStateValue(name, stateTitle.c_str()));
}

Common::String NGIEngine::getState(const Common::String &name) {
	if (_stateManager)
		return _stateManager->getState(name);

	// object states are the variables of its ENUMSTATES, the one with the object's number
	GameVar *states = _gameLoader->_gameVar->getSubVarByName("OBJSTATES");
	GameVar *object = states ? states->getSubVarByName(name) : nullptr;
	GameVar *values = object ? object->getSubVarByName("ENUMSTATES") : nullptr;
	if (!values)
		return Common::String();
	for (GameVar *value = values->_subVars; value; value = value->_nextVarObj) {
		if (value->_value.intValue == object->_value.intValue)
			return value->_varName;
	}
	return Common::String();
}

void NGIEngine::disableSaves(Command *ex) {
	if (_isSaveAllowed) {
		_isSaveAllowed = false;

		if (_globalMessageQueueList->size() && (*_globalMessageQueueList)[0] != 0) {
			for (uint i = 0; i < _globalMessageQueueList->size(); i++) {
				if ((*_globalMessageQueueList)[i]->_objectFlags & 1)
					if ((*_globalMessageQueueList)[i]->_listId != ex->_parId && !(*_globalMessageQueueList)[i]->_isFinished)
						return;
			}
		}

		// Original was makeing a save on every room entering
		if (_currentScene) {
			_gameLoader->saveScenePicAniInfos(_currentScene->_sceneId);
			//	_gameLoader->writeSavegame(_currentScene, "savetmp.sav");
		}
	}
}

bool NGIEngine::isSaveAllowed() {
	if (!g_ngi->_isSaveAllowed)
		return false;

	bool allowed = true;

	for (Common::Array<MessageQueue *>::iterator s = g_ngi->_globalMessageQueueList->begin(); s != g_ngi->_globalMessageQueueList->end(); ++s) {
		if (!(*s)->_isFinished && ((*s)->getFlags() & 1))
			allowed = false;
	}

	return allowed;
}


} // End of namespace NGI
