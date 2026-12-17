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

#include "common/debug.h"
#include "common/hashmap.h"

#include "ngi/ngi.h"
#include "ngi/debugger.h"
#include "ngi/input.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/objects.h"
#include "ngi/preloadmanager.h"
#include "ngi/gfx.h"
#include "ngi/sound.h"
#include "ngi/statics.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/mobile/platformservices.h"
#include "ngi/adv/fullpipe/mobile/settings.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/mobile/arcadeinterface.h"
#include "ngi/adv/fullpipe/mobile/statemanager.h"
#include "ngi/adv/fullpipe/mobile/chaptermanager.h"
#include "ngi/adv/fullpipe/mobile/catalog.h"
#include "ngi/adv/fullpipe/mobile/notebook.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"
#include "ngi/adv/fullpipe/mobile/fpcontroller.h"
#include "ngi/adv/fullpipe/mobile/fpobjectbuilder.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/exitmanager.h"
#include "ngi/adv/fullpipe/mobile/help.h"
#include "ngi/adv/fullpipe/mobile/hintmanager.h"
#include "ngi/adv/fullpipe/mobile/noactionlogger.h"
#include "ngi/adv/fullpipe/mobile/objhelper.h"
#include "ngi/adv/fullpipe/lift.h"
#include "ngi/adv/fullpipe/mobile/map.h"
#include "ngi/guimanager.h"
#include "ngi/inventory.h"
#include "ngi/adv/fullpipe/mobile/tremble.h"
#include "ngi/adv/fullpipe/mobile/tutorialmanager.h"
#include "ngi/xmlnode.h"

namespace NGI {

namespace Fullpipe {


// CIDList::FindId: 0 for an unknown name
static int findId(const Common::String &name) {
	uint32 id = 0;
	if (!name.empty())
		g_ngi->_gameProject->_objectIds.findId(name, id);
	return id;
}

// CFPController::ExecCmdLogic (149500)
void FPController::execCmdLogic(Command *cmd, MessageQueue *queue) {
	g_ngi->setState(cmd->getParamString("title", ""), cmd->getParamInt("state", 0));
}

// CFPController::ExecCmdToStatic (14917C): the original crashes on a missing animation
void FPController::execCmdToStatic(Command *cmd, MessageQueue *queue) {
	const int copy = cmd->getParamInt("copy", 0);
	AniObject *ani = _scene->findAniObjectById(findId(cmd->getParamString("ani", "")), copy);
	if (!ani) {
		warning("Can't find the animation of MOVE_TO_STATIC");
		return;
	}
	const int staticId = findId(cmd->getParamString("static", ""));
	if (staticId != 0)
		ani->moveToStaticChain(staticId);
	// the visible bit of the flags (+8 bit 0) is also bit 4 of _flags (D85)
	if (cmd->getParamBool("needShow", true)) {
		ani->_objectFlags |= 1;
		ani->_flags |= 4;
	}
}

// CFPController::ExecuteUserCmd
void FPController::executeUserCmd(Command *cmd, MessageQueue *queue) {
	const Common::String type = cmd->getParamString("type", "");

	if (type == "SET_LOGIC") {
		execCmdLogic(cmd, queue);
	} else if (type == "MOVE_TO_STATIC") {
		execCmdToStatic(cmd, queue);
	} else if (type == "SET_SCROLL") {
		execCmdScroll(cmd);
	} else if (type == "SET_EXIT_STATE") {
		g_ngi->_exitManager->setExitState(findId(cmd->getParamString("picId", "")), static_cast<ExitState>(cmd->getParamInt("state", kExitHidden)));
	} else if (type == "EXIT_ROTATE") {
		g_ngi->_exitManager->rotateArrow(findId(cmd->getParamString("picId", "")), cmd->getParamString("where", ""));
	} else if (type == "EXIT_RESET_INTERSECT") {
		g_ngi->_exitManager->resetExitIntersect(findId(cmd->getParamString("picId", "")), cmd->getParamBool("intersect", false));
	} else if (type == "TASK_ACTIVATE") {
		const bool checkClosed = cmd->getParamBool("check_closed", false);
		const Common::String taskId = cmd->getParamString("taskId", "");
		if (!(checkClosed && g_ngi->_taskManager->isTaskClosed(taskId)))
			g_ngi->_taskManager->activateTask(taskId);
	} else if (type == "TASK_DEACTIVATE") {
		g_ngi->_taskManager->deactivateTask(cmd->getParamString("taskId", ""));
	} else if (type == "ADD_ACHIEVEMENT_ACTIVITY") {
		// CAchievementsManager::AddActivatingCounter
		g_ngi->_achievementsManager->addActivatingCounter(cmd->getParamString("achievementId", ""), cmd->getParamInt("procent", 0),
			cmd->getParamString("item", "UNDEF"));
	} else if (type == "GO_MCTL") {
		execCmdMctl(cmd, queue);
	} else if (type == "MOUSE") {
		execCmdMouse(cmd, queue);
	} else if (type == "CATALOG") {
		Notebook *notebook = static_cast<Notebook *>(g_ngi->findScene(SC_NOTEBOOK)->_controller.get());
		const Common::String persId = cmd->getParamString("persId", "");
		CatalogManager *catalog = g_ngi->_catalogManager.get();
		CatalogItem *item = catalog->findElement(persId);
		if (item && notebook->_page != Notebook::kPageCatalog) {
			notebook->updateBuyPage(Notebook::kPageCatalog);
			item->unlock();
			catalog->setOpenedByCommand(true);
			catalog->sortItem();
			catalog->showPage(persId);
		}
	} else if (type == "ENABLE_CHARACTER") {
		if (CatalogItem *item = g_ngi->_catalogManager->findElement(cmd->getParamString("persId", "")))
			item->unlock();
	} else if (type == "SET_CENTER") {
		// CFPController::ExecCmdCenter (148E4C)
		if (VisibleObject *object = _scene->findVisibleObject(cmd->getParamInt("aniId", 0), cmd->getParamInt("copy", 0))) {
			const Vector2 center = object->getCenterF();
			const float x = cmd->getParamFloat("x", center.x);
			const float y = cmd->getParamFloat("y", center.y);
			object->setCenterF(x, y);
		}
	} else if (type == "TUTORIAL_ACTIVATE") {
		g_ngi->_tutorialManager->activateTutorial(cmd->getParamString("tutorialId", ""));
	} else if (type == "SHOW_CHAPTER_DIALOG") {
		g_ngi->_chapterManager->showChapterDialog(cmd->getParamString("chapterId", ""), cmd->getParamBool("isStart", false));
	} else if (type == "HINT_ENABLE") {
		if (Task *task = g_ngi->_taskManager->findTask(cmd->getParamString("taskId", "")))
			task->enableHint(cmd->getParamInt("index", 0), cmd->getParamBool("enabled", false));
	} else if (type == "SHOW_REVIEW") {
		// the review dialog (scene 0x2717) is not ported (D862)
		static bool reported = false;
		if (!reported) {
			reported = true;
			warning("STUB/untested: Android user command SHOW_REVIEW (the review dialog) is not implemented");
		}
	} else {
		debugC(1, kDebugEvents, "Android user command %s is ignored (not handled by CFPController)", type.c_str());
	}
}

// the camera is the scene position (CScene +40/+44), widescreen margin as in CRender +24

// CGame::AssignController: the controller of the scene
FPController &sceneController(Scene &scene) {
	return static_cast<FPController &>(ensureSceneController(scene));
}

ISceneController &ensureSceneController(Scene &scene) {
	// from 201501 CSplashScreenController::CreateControllers made all of them (1A6B8C)
	if (!scene._controller && g_ngi->_gameVersion < 201501)
		createSceneController(scene._sceneId); // registers itself in the scene
	return *scene._controller;
}

// CFPController::CFPController (14E758); margins and offsets (+36 ... +48) are set by each OnShow
FPController::FPController(int sceneId) : ISceneController(sceneId) {
	if (_scene)
		_scene->setObjectBuilder(new FPObjectBuilder(_scene));
	_font = g_ngi->getFont("dbg.xml");
	if (_scene) {
		_scene->_x = 0;
		_scene->_y = 0;
	}
	if (g_ngi->_gameVersion >= 202104) {
		// the swipe thresholds scale with the screen DPI
		const float dpi = static_cast<float>(platformScreenDpi());
		_touchSlop = (dpi * 10.0f) / 132.0f;
		_swipeMinDistance = (dpi * 70.0f) / 132.0f;
	}
}

// CFPController::InitMctl (149570): the motion controller is the one of the scene (D142)
void FPController::initMctl(const XmlNode &node) {
	_scene->_motionController.reset();
	if (node.name() == "MCTL_COMPOUND")
		_scene->createMctl(node);
}

// CFPController::OnSceneInit (14F9C8)
void FPController::onSceneInit() {
	// +12 (the hero) is hero()
	fillCursorData();
	initBorders();
	copyCommonQueues();
	if (_scene->_sceneId != SC_INV) {
		const Common::Array<VisibleObject *> objects = _scene->_renderables;
		for (VisibleObject *object : objects)
			object->_hitAlpha = 0;
	}
	Scene *common = g_ngi->findScene(SC_COMMON);
	_react = common ? common->findAniObjectById(ANI_REACT, 0) : nullptr;
	if (!_react)
		return;
	// the original adds it to SC_COMMON once more under a second key; here it is in the list already
	if (_scene != common)
		_scene->addAni(_react, true);
	_react->pushToPreload(_scene);
}

// CFPController::CopyCommonQeueus (14F584): each copy gets the id of its source
void FPController::copyCommonQueues() {
	if (_scene->_sceneId == SC_COMMON)
		return;
	Scene *common = g_ngi->findScene(SC_COMMON);
	if (!common)
		return;
	Common::Array<MessageQueue *> sources;
	uint key = 0;
	for (bool first = true; MessageQueue *queue = common->nextQueueByKey(first, key); first = false)
		sources.push_back(queue);
	for (MessageQueue *source : sources) {
		MessageQueue *copy = new MessageQueue(source, 0, 0);
		copy->checkId(source->_id);
		_scene->addQueue(copy, copy->_id);
	}
}

AniObject *FPController::hero() const {
	return g_ngi->_aniMan;
}

// CCursorController +72, +76: the position of the cursor (the hot spot) in scene coordinates
float FPController::cursorX() const {
	return g_ngi->_inputController->_hotSceneX;
}

float FPController::cursorY() const {
	return g_ngi->_inputController->_hotSceneY;
}

// CRender +24 as the scroll functions read it: only a scene wider than the game area scrolls
float FPController::marginX() const {
	return _scene->_dims.x > g_ngi->gameWidth() ? g_ngi->_render._offsetX : 0.0f;
}

// CRender +28
float FPController::marginY() const {
	return _scene->_dims.x > g_ngi->gameWidth() ? g_ngi->_render._offsetY : 0.0f;
}

bool FPController::isScrollXScene() const {
	return _scene->_dims.x > g_ngi->gameWidth();
}

bool FPController::isScrollYScene() const {
	return _scene->_dims.y > g_ngi->_render._height;
}

// CFPController::OnHide (14A488); the Flurry events are not ported (D43)
void FPController::onHide() {
	ArcadeInterface &arcade = g_ngi->arcadeInterface();
	if (arcade.getState() != ArcadeInterface::kHidden)
		arcade.scrollOut();
	// nothing sets +5 of a controller, so this never runs in the original either
	if (_snapshotTaken) {
		g_ngi->_stateManager->loadXml(true);
		g_ngi->_exitManager->loadXml(true);
		g_ngi->_taskManager->loadXml(true);
		g_ngi->_tutorialManager->loadXml(true);
		g_ngi->_achievementsManager->loadXml(true);
		g_ngi->_chapterManager->loadXml(true);
		g_ngi->_catalogManager->loadXml(true);
	}
	const Common::Array<VisibleObject *> objects = _scene->_renderables;
	for (VisibleObject *object : objects) {
		if (!object->isClassId(4))
			continue;
		AniObject *ani = static_cast<AniObject *>(object);
		for (int i = 0; i < 5; i++) { // five times, as the original
			g_ngi->_preloadManager->onUnloadMove(ani->unloadMovements());
			ani->unload();
		}
	}
	_react->stopMovementAndroid(false);
	_react->_objectFlags &= ~1;
	_react->_flags &= ~4;
	if (_interactItemId) {
		if (InventoryItem *item = g_ngi->_inventory->getItem(_interactItemId))
			item->setState(kInvStateNormal);
		_interactItemId = 0;
	}
	g_ngi->_inventory->takeFromCursor(0.0f, 0.0f);
	g_ngi->_tremble->onHide();
}

// CFPController::Suspend (14D430): the saves, the reminders of the bottom scene, the hint timer
void FPController::suspend() {
	Settings &settings = *g_ngi->_settings;
	if (g_ngi->_gameVersion >= 202104)
		saveGameData();
	else if (settings.getSaving())
		settings.save();
	// PP_createNotification STR_NOTIFY_DAY1 / DAY2 are not made (D401); nothing calls Suspend (D780)
	g_ngi->_taskManager->onSuspend();
}

// CFPController::SaveGameData (10836C): the task manager is saved on its own before the settings
void FPController::saveGameData() {
	Settings &settings = *g_ngi->_settings;
	if (!settings.getSaving())
		return;
	g_ngi->_taskManager->saveXml(true);
	g_ngi->_taskManager->saveXml(false);
	settings.save();
}

// CFPController::Resume (14A130): the game resumes into the main menu after the tutorial
void FPController::resume() {
	if (g_ngi->_sceneStack.size() == 1 && g_ngi->_tutorialManager->isTutorialCompleted())
		g_ngi->pushScene(SC_MAINMENU);
	// PP_cancelNotification day1, day3 are not made (D401); nothing calls Resume (D780)
	g_ngi->_taskManager->onResume();
}

// CFPController::OnStartQueue (14A2D8)
void FPController::onStartQueue(uint32 queueId, uint32 sceneId) {
	if (_scene->_sceneId == static_cast<int>(sceneId) && !_snapshotTaken) {
		g_ngi->_stateManager->saveXml(true);
		g_ngi->_exitManager->saveXml(true);
		g_ngi->_taskManager->saveXml(true);
		g_ngi->_tutorialManager->saveXml(true);
		g_ngi->_achievementsManager->saveXml(true);
		g_ngi->_chapterManager->saveXml(true);
		g_ngi->_catalogManager->saveXml(true);
	}
}

// CFPController::OnShow (14D70C)
void FPController::onShow() {
	// CMap::Update: the scene and the entrance it was entered through appear on the map
	if (g_ngi->_map)
		g_ngi->_map->update(_scene->_sceneId, _scene->_currentEntranceId);
	_follow = hero();
	if (_scene->_currentEntranceId) { // CScene::GetCurrentEntranceId
		if (g_ngi->gameWidth() >= _scene->_dims.x) {
			_scene->_x = 0;
			_scene->_y = 0;
		} else {
			_scene->_x = marginX();
			_scene->_y = marginY();
		}
	}
	g_ngi->_aniHandler->_scene = _scene;
	// the original has the hero in the handler since scene 1, a ScummVM load can skip it (D6511)
	if (hero())
		g_ngi->_aniHandler->attachIfMissing(hero()->_id);
	if (_scene->_motionController)
		_scene->_motionController->attachObject(hero());
	_targetX = 0;
	_targetY = 0;
	// the interactions are on again, the helper pictures of the bar are hidden
	getGameLoaderInteractionController()->_enabled = true;
	if (_scene->_motionController)
		_scene->_motionController->activate();
	g_ngi->_inventory->_guiManager->getElement("PIC_INV_HELPER_ACTIONS")->hide();
	g_ngi->_inventory->_guiManager->getElement("PIC_INV_HELPER_ZONES")->hide();
	_smooth = false;
	_touching = false;
	_dragged = false;
	resetSwipeParams();
	_swipeDirection = 0;
	_lastTargetX = _lastTargetY = 0;
	_failedTargetX = _failedTargetY = 0;
	_interactObject = nullptr;

	enableArcadeButton(g_ngi->debugger().isCheater());

	// CHelp::OnShowScene
	g_ngi->_help->onShowScene(_scene->_sceneId);

	// CExitManager::OnShow: the exits of a scene that does not lie over another one
	if (!_scene->_putPrev)
		g_ngi->_exitManager->onShow(_scene->_sceneId);
	_hintedItemId = 0;
	_itemInCursorId = 0;
	_interactItemId = 0;
	_skipArcade = false;
	// 202104: the game is saved when a scene shows after the first interaction
	if (g_ngi->_gameVersion >= 202104 && getGameLoaderInteractionController()->_interacted)
		saveGameData();
}

// CFPController::EnableArcadeButton (149088): the visible bit is +8 bit 0 and _flags 4 (D85)
void FPController::enableArcadeButton(bool enable) {
	VisibleObject *button = _scene->findVisibleObject(PIC_SC8_ARCADENOW, 0);
	if (!button)
		return;
	if (enable) {
		button->_objectFlags |= 1;
		button->_flags |= 4;
	} else {
		button->_objectFlags &= ~1;
		button->_flags &= ~4;
	}
}

// CFPController::OnKeyUp (14A930)
void FPController::onKeyUp(uint32 key) {
	if (g_ngi->_inputController->getObject())
		g_ngi->_inventory->takeFromCursor(0.0f, 0.0f);
	switch (key) {
	case 0:
		g_ngi->pushScene(SC_MAP);
		break;
	case 4:
		g_ngi->pushScene(SC_MAINMENU);
		break;
	case 68:
		g_ngi->_gameLoader->preloadScene(SC_DBGMENU, 0); // CGame::SetScene
		break;
	default:
		break;
	}
}

// CFPController::ResetSwipeParams (148DD4)
void FPController::resetSwipeParams() {
	_touching = false;
	_dragged = false;
	_touchOffsetX = _touchOffsetY = -1;
	_touchCameraX = _touchCameraY = -1;
	_touchStartCameraX = _touchStartCameraY = -1;
	_touchX = _touchY = -1;
}

// CFPController::InitBorders (14F804): the points of the BORDER of the scene in data.xml
void FPController::initBorders() {
	_borders.clear();
	const XmlNode &border = g_ngi->_stateManager->getRootData(g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(_scene->_sceneId)).c_str()).child("BORDER");
	for (uint i = 0; i < border.childCount(); i++) {
		const XmlNode &item = border[i];
		// the map keeps the first of a side
		if (item.name() == "LeftBorder" && !_borders.contains(kSideLeft)) {
			Vector2 &point = _borders[kSideLeft];
			point.x = item.attrFloat("x", 0.0f);
			point.y = item.attrFloat("y", 0.0f);
		}
		if (item.name() == "RightBorder" && !_borders.contains(kSideRight)) {
			Vector2 &point = _borders[kSideRight];
			point.x = item.attrFloat("x", 0.0f);
			point.y = item.attrFloat("y", 0.0f);
		}
	}
}

// CFPController::ExecCmdScroll (149E58)
void FPController::execCmdScroll(Command *cmd) {
	Vector2 pos = cmd->getParamVector2("", "x", "y", 0.0f, 0.0f);
	const int viewWidth = g_ngi->gameWidth();
	if (viewWidth < _scene->_dims.x) {
		if (pos.x < marginX())
			pos.x = marginX();
		if (pos.y < marginY())
			pos.y = marginY();
		const float maxX = static_cast<float>(static_cast<uint>(_scene->_dims.x - viewWidth)) - marginX();
		if (pos.x > maxX)
			pos.x = maxX;
		const float maxY = static_cast<float>(static_cast<uint>(_scene->_dims.y - g_ngi->_render._height)) - marginY();
		if (pos.y > maxY)
			pos.y = maxY;
	}

	if (cmd->getParamBool("scroll", false)) {
		// the camera moves towards the point (+52/+56), see testScroll
		_targetX = pos.x - _scene->_x;
		_targetY = pos.y - _scene->_y;
		_smooth = true;
	} else {
		_scene->_x = pos.x;
		_scene->_y = pos.y;
	}

	cmd->setParamFloat("x", pos.x);
	cmd->setParamFloat("y", pos.y);
}

// CFPController::UpdateCmdScroll (148EFC)
bool FPController::updateCmdScroll(const Command *cmd) {
	if (fabsf(_scene->_x - cmd->getParamFloat("x", 0.0f)) >= 3.0f || fabsf(_scene->_y - cmd->getParamFloat("y", 0.0f)) >= 3.0f)
		return true;
	_smooth = false;
	return false;
}

// CFPController::LimitScroll (149D6C): the right and bottom limits are unsigned, as in the original
void FPController::limitScroll() {
	const float marginLeft = marginX();
	const float marginTop = marginY();
	if (_scene->_x < marginLeft) {
		_scene->_x = marginLeft;
		_targetX = 0;
	}
	if (_scene->_y < marginTop) {
		_scene->_y = marginTop;
		_targetY = 0;
	}
	const float maxX = static_cast<float>(static_cast<uint>(_scene->_dims.x - g_ngi->gameWidth())) - marginLeft;
	if (_scene->_x > maxX) {
		_scene->_x = maxX;
		_targetX = 0;
	}
	const float maxY = static_cast<float>(static_cast<uint>(_scene->_dims.y - g_ngi->_render._height)) - marginTop;
	if (_scene->_y > maxY) {
		_scene->_y = maxY;
		_targetY = 0;
	}
}

// CFPController::CheckBorders: 1 at the right edge, -1 at the left (not on the top bar)
int FPController::checkBorders(float cursorX, float cursorY) const {
	if (_swiped)
		return 0;
	const float margin = marginX();
	if (_scene->_x + g_ngi->gameWidth() - cursorX < 47.0f && _scene->_x + g_ngi->gameWidth() + margin < _scene->_dims.x - 1)
		return 1;
	if (cursorX - _scene->_x < 47.0f && _scene->_x - margin > 0.0f)
		return cursorY > 60.0f ? -1 : 0;
	return 0;
}

// CFPController::UpdateScroll (virtual, the scene controllers call it at their end)
void FPController::updateScroll() {
	if (_follow && (_follow != hero() || _smooth || !touchScroll()) && !_touching && !_swiped)
		defaultScroll();
}

// CFPController::DefaultScroll
void FPController::defaultScroll() {
	if (!_follow) {
		limitScroll();
		return;
	}

	const float margin = marginX();
	const Vector2 center = _follow->getCenterF();
	_heroCenterX = center.x;
	_heroCenterY = center.y;
	const float cx = cursorX();
	const float cy = cursorY();
	// the enabled flag of the motion controller (+12), CCursorController +88
	const bool free = _scene->_motionController && _scene->_motionController->_isEnabled && !g_ngi->_inputController->getObject();
	bool edge = false;
	const int viewWidth = g_ngi->gameWidth();
	const int viewHeight = g_ngi->_render._height;

	const int border = checkBorders(cx, cy);
	if (border == 1) {
		if (_scene->_x + viewWidth - margin - _heroCenterX < 500.0f && free) {
			_targetX += 3.0f;
			if (_targetX + _scene->_x + viewWidth + margin >= _scene->_dims.x)
				_targetX = 0;
		}
		edge = true;
	}
	if (border == -1) {
		if (_heroCenterX - _scene->_x + margin < 500.0f && free) {
			_targetX -= 3.0f;
			if (_targetX + _scene->_x <= margin)
				_targetX = 0;
		}
		limitScroll();
		return;
	}
	if (edge) {
		limitScroll();
		return;
	}

	if (_scrollX && isScrollXScene()) {
		if (_heroCenterX >= _scene->_x - margin + _marginX) {
			if (_heroCenterX > _scene->_x + viewWidth + margin - _marginX)
				_targetX = _heroCenterX - (_scene->_x + viewWidth + margin) + _offsetX;
		} else {
			_targetX = _heroCenterX - _scene->_x + margin - _offsetX;
		}
	}
	if (_scrollY && isScrollYScene()) {
		if (_heroCenterY >= _scene->_y + _marginY) {
			if (_heroCenterY > _scene->_y + viewHeight - _marginY)
				_targetY = _heroCenterY - (_scene->_y + viewHeight) + _offsetY;
		} else {
			_targetY = _heroCenterY - _scene->_y - _offsetY;
		}
	}
	limitScroll();
}

// CFPController::TouchScroll
bool FPController::touchScroll() {
	if (_touching) {
		_targetX = _scene->_x;
		_targetY = _scene->_y;
		const float screenX = cursorX() - _scene->_x;
		const float screenY = cursorY() - _scene->_y;
		if (isScrollXScene()) {
			const float dx = screenX - _touchOffsetX;
			if (fabsf(dx) > fabsf(screenY - _touchOffsetY))
				_targetX = _touchCameraX - dx;
		}
		if (fabsf(_scene->_x - _targetX) > 0.0f)
			_dragged = true;
		if (_targetX >= 0.0f && !(_scene->_dims.x < _targetX + g_ngi->gameWidth())) {
			_scene->_x = _targetX;
			_scene->_y = _targetY;
		} else {
			const float dx = _targetX - _scene->_x;
			const float dy = _targetY - _scene->_y;
			_targetX = _scene->_x + dx / (g_ngi->gameWidth() / 102.0f);
			_targetY = dy + _scene->_y;
			_scene->_x = _targetX;
			_scene->_y = _targetY;
			_touchOffsetX = screenX;
			_touchOffsetY = screenY;
			_touchCameraX = _scene->_x;
			_touchCameraY = _scene->_y;
		}
		_targetX = 0;
		_targetY = 0;
		g_ngi->_inputController->recalcCursorPos();
		return true;
	}

	const float margin = marginX(); // CRender +24, a float as in LimitScroll
	const float lowest = margin + 0.0f;
	const float limit = static_cast<float>(_scene->_dims.x) - margin;
	if (limit < _scene->_x + g_ngi->gameWidth()) {
		float step = (fabsf(_scene->_x - limit + g_ngi->gameWidth()) * 5.0f) / 102.0f;
		if (step < 0.5f)
			step = 0.5f;
		_scene->_x = _scene->_x - step;
		_targetX = 0;
		if (_scene->_x < limit - g_ngi->gameWidth())
			_scene->_x = limit - g_ngi->gameWidth();
		return true;
	}
	if (_scene->_x < lowest) {
		float step = (fabsf(_scene->_x - lowest) * 5.0f) / 102.0f;
		if (step < 0.5f)
			step = 0.5f;
		_scene->_x = _scene->_x + step;
		_targetX = 0;
		if (_scene->_x > lowest)
			_scene->_x = lowest;
		return true;
	}
	return false;
}

// CFPController::TestScroll: at most 3 pixels towards the target
void FPController::testScroll() {
	if (_targetX == 0.0f && _targetY == 0.0f)
		return;

	float dx = 0.0f;
	float dy = 0.0f;
	const float margin = marginX();
	if (_targetX > 0.0f) {
		if (_scene->_x + g_ngi->gameWidth() + margin == _scene->_dims.x)
			_targetX = 0;
		dx = _targetX;
		if (dx >= 3.0f) {
			dx = 3.0f;
			_targetX -= 3.0f;
		} else {
			_targetX = 0;
		}
	} else if (_targetX < 0.0f) {
		if (_scene->_x == margin)
			_targetX = 0;
		dx = _targetX;
		if (dx <= -3.0f) {
			dx = -3.0f;
			_targetX += 3.0f;
		} else {
			_targetX = 0;
		}
	}

	if (_targetY > 0.0f) {
		if (_scene->_y + g_ngi->_backgroundSurface.h == _scene->_dims.y)
			_targetY = 0;
		if (_targetY >= 3.0f) {
			dy = 3.0f;
			_targetY -= 3.0f;
		} else {
			_targetY = 0;
		}
	} else if (_targetY < 0.0f) {
		if (_scene->_y == 0)
			_targetY = 0;
		if (_targetY <= -3.0f) {
			dy = -3.0f;
			_targetY += 3.0f;
		} else {
			_targetY = 0;
		}
	}

	_scene->_x += dx;
	_scene->_y += dy;
	if (dx != 0.0f || dy != 0.0f)
		g_ngi->_inputController->recalcCursorPos();
}

// CFPController::OnUpdate, the camera part: every 10 ms UpdateScroll, TestScroll unless touching
void FPController::onUpdate(uint32 elapsed) {
	// the hint of the bar shakes when the tutorials are over and the hero can be swiped
	const bool idle = g_ngi->_tutorialManager->isTutorialCompleted() && !g_ngi->_tutorialManager->findActiveTutorial() && canSwipeMan(0.0f, 0.0f);
	if (g_ngi->_tremble)
		g_ngi->_tremble->onUpdate(elapsed, idle);
	// the time restarts while the hero cannot be swiped (CanSwipeMan(0, 0) is false)
	g_ngi->_hintManager->onUpdate(elapsed);
	g_ngi->_noActionLogger->onUpdate(elapsed);
	if (!canSwipeMan(0.0f, 0.0f))
		g_ngi->_noActionLogger->_time = 0;
	checkTutorial();
	checkQueues();
	if (!_walkQueue)
		_swiped = false;
	if (g_ngi->_sceneStack.size() == 1)
		_elapsed += elapsed;
	const float oldX = _scene->_x;
	const float oldY = _scene->_y;
	while (_elapsed > 10) {
		_elapsed -= 10;
		updateScroll(); // virtual: the scene controllers replace it
		if (_follow != hero() || _smooth || (!_touching && !_swiped))
			testScroll();
	}
	testSwipe();
	// CObjHelperHint::CheckObjHelperHint
	if (g_ngi->_objHelperHint)
		g_ngi->_objHelperHint->checkObjHelperHint(_scene);
	// CExitManager::OnUpdate; the original has no test for a missing hero
	g_ngi->_exitManager->onUpdate(elapsed, hero() ? hero()->_z : -1000.0f);
	if (g_ngi->_taskManager)
		g_ngi->_taskManager->onUpdate(elapsed);
	if (g_ngi->_achievementsManager)
		g_ngi->_achievementsManager->onUpdate(elapsed);
	// the pointer reaction hides when its movement is over
	if (_react && (_react->_flags & 4) && !_react->currMovement())
		_react->_flags &= ~4;
	if (_scene->_x != oldX || _scene->_y != oldY)
		debugC(2, kDebugSceneLogic, "camera %g -> %g (target %g, follow %d)", oldX, _scene->_x, _targetX, _follow != nullptr);
}

// CFPController::CanInterruptManQueue (1490E0)
bool FPController::canInterruptManQueue() const {
	MessageQueue *queue = hero()->_queue;
	return !queue || queue->canInterrupt() || queue->_interruptState == 3;
}

// CFPController::CheckQueues (hero's queue part: +72, +76, +88, +192) and the swipe flag (+212)
void FPController::checkQueues() {
	if (!hero()->getMessageQueue()) {
		_walkQueue = nullptr;
		_interactionQueue = nullptr;
		_lastTargetX = 0;
		_lastTargetY = 0;
		_interactObject = nullptr;
		_swipeDirection = 0;
		// the item that INTERACT_PRESTART kept in the state 1 shows again (+204)
		if (_interactItemId) {
			if (InventoryItem *item = g_ngi->_inventory->getItem(_interactItemId))
				item->setState(kInvStateNormal);
			_interactItemId = 0;
		}
	}
}

// CFPController::InterruptManQueue (148DFE)
void FPController::interruptManQueue() {
	MessageQueue *queue = hero()->getMessageQueue();
	if (!queue)
		return;
	if (_interactionQueue != queue) {
		queue->interrupt(false);
		hero()->setQueue(nullptr);
	}
	if (_walkQueue) {
		_walkQueue->interrupt(false);
		if (_interactionQueue && _interactionQueue != hero()->getMessageQueue()) {
			_interactionQueue->interrupt(false);
			_interactionQueue = nullptr;
			_interactObject = nullptr;
		}
	}
}

// A queue that goes away: the controller does not keep it
void FPController::forgetQueue(MessageQueue *queue) {
	if (_walkQueue == queue)
		_walkQueue = nullptr;
	if (_interactionQueue == queue)
		_interactionQueue = nullptr;
}

// CFPController::CheckTry
bool FPController::checkTry() const {
	return !g_ngi->_inputController->getObjectId() && hero() && g_ngi->_aniHandler->isObjectAttached(hero()->_id) && canInterruptManQueue();
}

// CFPController::MctlStartMove
MessageQueue *FPController::mctlStartMove(float x, float y, bool fuzzy, int staticsId, bool mirror) {
	checkQueues();
	MotionController *controller = _scene->_motionController.get();
	if (controller && (fuzzy || controller->_isEnabled) && canInterruptManQueue()) {
		if (g_ngi->_gameVersion >= 201501) {
			// MakeQueue (slot 72), the hero's queue stops, the walk runs with the hero as owner (state 0)
			MessageQueue *queue = controller->makeQueue(hero(), x, y, fuzzy, staticsId, mirror);
			if (queue) {
				if (queue->getCount()) {
					interruptManQueue();
					_scene->runQueueObject(queue, hero(), 0);
					_walkQueue = queue;
					_lastTargetX = x;
					_lastTargetY = y;
					return queue;
				}
				delete queue;
			}
			_failedTargetX = x;
			_failedTargetY = y;
			return nullptr;
		}
		MessageQueue *queue = controller->startMove(hero(), x, y, fuzzy, staticsId, mirror);
		if (queue) {
			_lastTargetX = x;
			_lastTargetY = y;
			return queue;
		}
		_failedTargetX = x;
		_failedTargetY = y;
	}
	return nullptr;
}

// CFPController::TrySwipeMan: when the point is not reachable, goes to the nearest one on the graph
bool FPController::trySwipeMan(float x, float y, bool nearest) {
	if ((x != _lastTargetX || y != _lastTargetY) && checkTry()) {
		const Vector2 center = hero()->getCenterF();
		if (_scene->_motionController->checkPoint(center.x, center.y)) {
			if (mctlStartMove(x, y, false, 0, false))
				return true;
			if (nearest) {
				const Vector2 point = _scene->_motionController->getNearestWalkPoint(x, y);
				if (point.x != -1.0f && point.y != -1.0f)
					return mctlStartMove(point.x, point.y, false, 0, false) != nullptr;
			}
		}
	}
	return false;
}

// CFPController::CalcFinPoint
void FPController::calcFinPoint(float &outX, float &outY) {
	MotionController *controller = _scene->_motionController.get();
	float x = 0;
	float y = 0;
	float px = 0;
	const int viewWidth = g_ngi->gameWidth();
	const int viewHeight = g_ngi->_render._height;
	auto nearestPoint = [&](float nx, float ny) {
		return controller->getNearestWalkPoint(nx, ny);
	};

	if (_scene->_x >= 0.0f) {
		if (_scene->_dims.x >= _scene->_x + viewWidth) {
			// the scene is not at its right end: the middle of the screen
			const Vector2 point = nearestPoint(_scene->_x + viewWidth * 0.5f, _scene->_y + viewHeight * 0.5f);
			px = point.x;
			y = point.y;
			_swipeDirection = 0;
		} else {
			if (!_borders.contains(kSideRight)) {
				const Vector2 point = nearestPoint(_scene->_dims.x, _scene->_y + viewHeight * 0.5f);
				px = point.x;
				y = point.y;
			} else {
				const Vector2 &border = _borders[kSideRight];
				x = border.x;
				y = border.y;
				px = x - 1.0f;
			}
			_swipeDirection = 1;
		}
	} else {
		if (!_borders.contains(kSideLeft)) {
			const Vector2 point = nearestPoint(0, _scene->_y + viewHeight * 0.5f);
			px = point.x;
			y = point.y;
		} else {
			const Vector2 &border = _borders[kSideLeft];
			x = border.x;
			y = border.y;
			px = x + 1.0f;
		}
		_swipeDirection = -1;
	}
	const Vector2 point = nearestPoint(px, y);
	outX = point.x;
	outY = point.y;
}

// CFPController::MoveBorders (14ED64): operator[], a missing side becomes (0, 0)
bool FPController::moveBorders(float x, float y) {
	if (!_follow)
		return false;
	const Vector2 center = _follow->getCenterF();
	_heroCenterX = center.x;
	_heroCenterY = center.y;
	MotionController *controller = _scene->_motionController.get();
	// crash guard (D1031): the original reads the controller without a test
	const bool active = controller && controller->_isEnabled && !g_ngi->_inputController->getObject();
	if (x <= _heroCenterX) {
		if (_borders[kSideLeft].x < x || _borders[kSideLeft].x < _heroCenterX) {
			if (y > 60.0f && active)
				return mctlStartMove(_borders[kSideLeft].x, _borders[kSideLeft].y, false, 0, false) != nullptr;
		}
		return false;
	}
	if (!(_borders[kSideRight].x > x) && !(_borders[kSideRight].x > _heroCenterX))
		return false;
	if (!active)
		return false;
	return mctlStartMove(_borders[kSideRight].x, _borders[kSideRight].y, false, 0, false) != nullptr;
}

// CFPController::TryStartInteractMan (SwipeState)
bool FPController::tryStartInteractMan() {
	const float margin = marginX();
	if (!checkTry())
		return false;
	if (_swipeDirection == -1) {
		if (!(margin > _scene->_x))
			return false;
	} else if (_swipeDirection == 1) {
		if (!(_scene->_x + g_ngi->gameWidth() > _scene->_dims.x - margin))
			return false;
	} else {
		return false;
	}
	const Vector2 center = hero()->getCenterF();
	const float x = _swipeDirection == -1 ? 2.0f : _scene->_dims.x - 2.0f;
	// runs unless its object is the one of the interaction that runs
	Interact *interact = getGameLoaderInteractionController()->findInteraction(x, center.y);
	if (!interact)
		return false;
	VisibleObject *object = interact->getObject();
	if (object != _interactObject)
		interact->run(_scene);
	_interactObject = interact->getObject();
	_swipeDirection = _swipeDirection == -1 ? -2 : 2;
	_swipeWalking = true;
	return true;
}

// CFPController::TestSwipe
void FPController::testSwipe() {
	if (!canSwipeMan(cursorX(), cursorY()))
		return;
	if (!hero())
		return;
	if (_swipeDirection >= -1 && _swipeDirection <= 1) {
		const Vector2 center = hero()->getCenterF();
		if (_swipeThreshold > fabsf(center.x))
			_swipeDirection = -1;
		else if (_swipeThreshold > fabsf(static_cast<float>(_scene->_dims.x) - center.x))
			_swipeDirection = 1;
		else
			_swipeDirection = 0;
	}
	if (_swipeDirection == 0) {
		if (_scene->_x < 0.0f || _scene->_dims.x < _scene->_x + g_ngi->gameWidth())
			_swipeWalking = false;
	}
	if (!_swipeWalking && _touching) {
		if (fabsf(_touchX - cursorX()) > _touchSlop || fabsf(_touchStartCameraX - _scene->_x) > _touchSlop)
			tryStartInteractMan();
	}
}

// CFPController::OnMouseLKeyDown
bool FPController::onMouseLKeyDown(uint32 id, float x, float y) {
	g_ngi->_exitManager->onMouseLKeyDown(x, y);
	g_ngi->_achievementsManager->onMouseLKeyDown(x, y);
	if (!canSwipeMan(x, y))
		return false;
	_touching = true;
	_swipeWalking = false;
	_touchOffsetX = x - _scene->_x;
	_touchOffsetY = y - _scene->_y;
	_touchCameraX = _scene->_x;
	_touchCameraY = _scene->_y;
	_touchX = x;
	_touchY = y;
	_touchStartCameraX = _scene->_x;
	_touchStartCameraY = _scene->_y;
	return true;
}

void FPController::setFollowHero(bool follow) {
	_follow = follow ? hero() : nullptr;
}

// CFPController::OnMouseLKeyUp (14F08C); the item_*_fail_used analytics events are not ported (D43)
bool FPController::onMouseLKeyUp(uint32 id, float x, float y) {
	CursorController *cursor = g_ngi->_inputController;
	InteractionController *interactions = getGameLoaderInteractionController();
	bool handled = false;
	if (canSwipeMan(x, y)) {
		if (id == 100 || _follow != hero() || _smooth || cursor->getObject()) {
			handled = false;
		} else {
			if (fabsf(_touchStartCameraX - _scene->_x) > _touchSlop && !_interactObject) {
				if (g_ngi->gameWidth() < _scene->_dims.x) {
					_swiped = true;
					g_ngi->_tutorialManager->finishTutorial("EXTRA_TUTORIAL_USE_SWIPE");
					float px = 0;
					float py = 0;
					calcFinPoint(px, py);
					if (fabsf(px - _lastTargetX) > _swipeMinDistance)
						_swipeWalking = trySwipeMan(px, py, true);
				}
			}
			handled = _dragged;
		}
		_touchOffsetX = _touchOffsetY = -1;
		_touchCameraX = _touchCameraY = -1;
		_touchStartCameraX = _touchStartCameraY = -1;
		_touchX = _touchY = -1;
	}
	_touching = false;
	_dragged = false;

	MotionController *controller = _scene->_motionController.get();
	if (!_swiped && !handled && controller && controller->_isEnabled) {
		if (!cursor->getObject()) {
			Interact *underCursor = interactions->findInteractionUnderCursor();
			if (!underCursor && !_interactObject) {
				if (checkBorders(x, y) != 0) {
					handled = moveBorders(x, y);
				} else if (fabsf(x - _lastTargetX) > 30.0f || fabsf(y - _lastTargetY) > 30.0f) {
					handled = mctlStartMove(x, y, false, 0, false) != nullptr;
				}
			}
			debugC(1, kDebugInfo, "INFO t %u TAP %d,%d: interaction under the cursor %s, the interaction that runs %d, handled %d", g_system->getMillis(), (int)x, (int)y,
				underCursor ? underCursor->_actionName.c_str() : "none", _interactObject != nullptr, handled);
		}
	}

	VisibleObject *interactHit = cursor->getInteractHitObject();
	if (interactHit == _interactObject)
		handled = true;

	if (VisibleObject *hit = cursor->getHitObject()) {
		if (interactions->isAnyInteraction(_scene, (uint16)hit->_id) && !interactions->findInteractionUnderCursor()) {
			debugC(1, kDebugInfo, "INFO t %u INTERACTION refused: item %d at %d,%d, the object %d has interactions but none runs with it (statistics of the original not ported)",
				g_system->getMillis(), cursor->getObjectId(), (int)x, (int)y, hit->_id);
		}
	}
	return handled;
}

// CFPController::OnMessage; not ported: INVENTORY_ITEM_INC / DEC_COUNTER, the tutorial
void FPController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message == "MSG_LIFT_CLICKBUTTON") {
		g_ngi->lift().onClickButton();
	} else if (message == "MSG_LIFT_CLOSEDOOR") {
		g_ngi->lift().closeDoorAndGo();
	} else if (message == "MSG_LIFT_GO") {
		g_ngi->lift().onGo();
	} else if (message == "MSG_LIFT_EXITLIFT") {
		g_ngi->lift().exitLift(queue);
	} else if (message == "MSG_LIFT_STARTEXITQUEUE") {
		g_ngi->lift().startExitQueue();
	} else if (message == "MSG_SET_SAVING") {
		setSaving(true);
	} else if (message == "MSG_RESETDEST") {
		if (queue == _walkQueue) {
			if (queue == hero()->getMessageQueue())
				hero()->setQueue(nullptr);
			MessageQueue *interactionQueue = _interactionQueue;
			_walkQueue = nullptr;
			_lastTargetX = 0;
			_lastTargetY = 0;
			if (interactionQueue && interactionQueue->_curIndex != -1) {
				interactionQueue->interrupt(false);
				_interactionQueue = nullptr;
				_interactObject = nullptr;
			}
		}
		g_ngi->lift().onResetDest(queue);
	} else if (message == "INVENTORY_ITEM_IN_CURSOR") {
		onItemInCursor(param);
	} else if (message == "INVENTORY_ITEM_FROM_CURSOR") {
		onItemFromCursor(param);
	} else if (message == "INTERACT_STARTED") {
		onInteractStarted(param, queue);
	} else if (message == "INTERACT_PRESTART") {
		onInteractPrestart();
	} else if (message == "INTERACT_ENDED") {
		onInteractEnded(param, queue);
	} else if (message == "CHEATER_ENABLED" || message == "CHEATER_DISABLED") {
		enableArcadeButton(g_ngi->debugger().isCheater());
	} else if (message == "REFRESH_INVENTORY") {
		g_ngi->_inventory->setItemsState(kInvStateNormal);
	} else if (message == "PURCHASE_COMPLETED") {
		if (param != g_ngi->settings().getUnlockId()) {
			Scene *notebook = g_ngi->findScene(SC_NOTEBOOK);
			static_cast<Notebook *>(notebook->_controller.get())->onPurchaseCompleted(param, true);
		} else {
			g_ngi->settings().setIsFull(true);
			g_ngi->findScene(SC_MAINMENU)->message(message, param, nullptr);
		}
	} else if (message == "MSG_SHOW_UPSELL") {
		const int chapter = atoi(param.c_str());
		if (!g_ngi->settings().getIsFull() && !g_ngi->settings().isChapterUnlocked(chapter)) {
			g_ngi->pushScene(SC_UPSELL);
			_upsellShown = true;
		}
	} else if (message == "MSG_CLOSEUPSELL") {
		if (_upsellShown) {
			_scene->stopAllQueues();
			hero()->stopMovementToPrev(false);
			onCloseUpsell();
		}
		_upsellShown = false;
	} else if (message == "MSG_GAMECENTER_TRY") {
		if (!platformQuery("PP_GC_IsAuthorized") && !g_ngi->settings().isGCCanceled())
			platformQuery("PP_GC_Authenticate");
	}
}

// CFPController::OnItemInCursor (149478)
void FPController::onItemInCursor(const Common::String &itemId) {
	InventoryItem *item = g_ngi->_inventory->getItemByName(itemId);
	if (!item)
		return;
	item->setState(kInvStateSelected);
	g_ngi->_inventory->renewVisibleItem(item);
	_itemInCursorId = (uint16)item->_picture->_id;
}

// CFPController::OnItemFromCursor (149BD8); the analytics counter "failcount" is not ported
void FPController::onItemFromCursor(const Common::String &itemId) {
	InventoryItem *item = g_ngi->_inventory->getItemByName(itemId);
	if (_itemInCursorId != _interactItemId) {
		if (item)
			item->setState(kInvStateNormal);
		_itemInCursorId = _interactItemId;
	}
}

// CFPController::OnInteractPrestart (14B500)
void FPController::onInteractPrestart() {
	const int id = g_ngi->_inputController->getObjectId();
	if (!id)
		return;
	InventoryItem *item = g_ngi->_inventory->getItem(id);
	if (!item)
		return;
	item->setState(kInvStateSelected);
	g_ngi->_inventory->renewVisibleItem(item);
	_interactItemId = id;
}

// CFPController::OnInteractEnded (14BAFC); the analytics event "item found" is not ported
void FPController::onInteractEnded(const Common::String &interactionId, MessageQueue *queue) {
	if (_interactItemId) {
		if (InventoryItem *item = g_ngi->_inventory->getItem(_interactItemId))
			item->setState(kInvStateNormal);
		_interactItemId = 0;
	}
}

// CFPController::FlurryArcadeStart (14D34C): the analytics events game_<ani>_start, time_<ani> are not ported (D43)
void FPController::flurryArcadeStart(const char *) {
	g_ngi->_noActionLogger->_time = 0;
}

// CFPController::OnInteractStarted (14CA94); the analytics parameter "action_time" is not ported
void FPController::onInteractStarted(const Common::String &interactionId, MessageQueue *queue) {
	Interact *interact = getGameLoaderInteractionController()->findInteractionByName(interactionId);
	if (!interact || !queue || !interact->_heroId)
		return;

	int nextIndex = queue->getCurCommandNum() + 1;
	if (nextIndex > 0) {
		const Command *current = queue->getCurCommand();
		if (current && current->_args.getValOrDefault("type") == "GO_MCTL")
			nextIndex = queue->getCurCommandNum();
	}
	Command *goMctl = nextIndex < (int)queue->getCount() ? queue->getCommandByIndex(nextIndex) : nullptr;
	const Vector2 heroPos = interact->getHeroPos();
	if (!goMctl || goMctl->_args.getValOrDefault("type") != "GO_MCTL") {
		goMctl = new Command(0, kCmdUser, 0, 0, 0, 0, 1, 0, 0, 0);
		goMctl->_args["type"] = "GO_MCTL";
		goMctl->_excFlags = 2;
		queue->addCommand(nextIndex, goMctl);
	}
	goMctl->setParamFloat("x", heroPos.x);
	goMctl->setParamFloat("y", heroPos.y);
	goMctl->_args["stat"] = Common::String::format("%d", interact->_heroStaticId);
	goMctl->_args["mirror"] = interact->_heroMirror ? "true" : "false";

	if (_interactionQueue)
		_interactionQueue->interrupt(false);
	_interactionQueue = queue;
	VisibleObject *object = interact->getObject();
	_interactObject = object;
	g_ngi->_noActionLogger->_time = 0;
	debugC(1, kDebugInfo, "INFO t %u INTERACTION %s started: the hero goes to %g,%g (statics %d), queue %d", g_system->getMillis(), interactionId.c_str(), heroPos.x, heroPos.y,
		interact->_heroStaticId, queue->_listId);
}

// CFPController::ExecCmdMctl (14936C)
void FPController::execCmdMctl(Command *cmd, MessageQueue *queue) {
	const float x = cmd->getParamFloat("x", 0.0f);
	const float y = cmd->getParamFloat("y", 0.0f);
	AniObject *man = hero();
	if (!(x == _lastTargetX && y == _lastTargetY)) {
		if (man->_queue)
			man->_queue->setIntState(0);
		const int staticsId = cmd->getParamInt("stat", 0);
		const bool mirror = cmd->getParamBool("mirror", false);
		MessageQueue *started = mctlStartMove(x, y, true, staticsId, mirror);
		if (started) {
			if (started->getCurCommandNum() + 1 != 0)
				return;
		} else {
			if (fabsf(x - man->getCenterF().x) > 1.0f) {
				queue->stop(false);
				return;
			}
			if (fabsf(y - man->getCenterF().y) > 1.0f) {
				queue->stop(false);
				return;
			}
		}
	}
	man->setQueue(_interactionQueue);
	if (man->_queue)
		man->_queue->setIntState(2);
	_walkQueue = nullptr;
}

// CFPController::UpdateCmdMctl (148EC8)
bool FPController::updateCmdMctl() {
	if (!_walkQueue)
		return false;
	if (_walkQueue->getCurCommandNum() == -1) {
		hero()->setQueue(_interactionQueue);
		if (_interactionQueue)
			hero()->_queue->setIntState(2);
		return false;
	}
	return true;
}

// CFPController::ExecCmdMouse (14B3C0)
void FPController::execCmdMouse(Command *cmd, MessageQueue *queue) {
	CursorController *cursor = g_ngi->_inputController;
	VisibleObject *oldObject = cursor->getObject();
	const float oldX = cursor->_hotSceneX;
	const float oldY = cursor->_hotSceneY;
	const float oldScrollX = _scene->_x;
	const float oldScrollY = _scene->_y;

	Scene *inventoryScene = g_ngi->findScene(SC_INV);
	PictureObject *picture = inventoryScene ? inventoryScene->findPictureObjectById(cmd->getParamInt("obj", 0), 0) : nullptr;
	cursor->setObject(picture, 0, 0);
	if (hero()->_queue)
		hero()->_queue->setIntState(1);
	_walkQueue = nullptr;
	_scene->_x = cmd->getParamFloat("scroll_x", 0.0f);
	_scene->_y = cmd->getParamFloat("scroll_y", 0.0f);
	const float x = cmd->getParamFloat("x", 0.0f);
	const float y = cmd->getParamFloat("y", 0.0f);
	cursor->setCursorPos(x, y);
	_scene->onMouseLKeyUp(cmd->getParamInt("key", 0), x, y);
	cursor->setObject(oldObject, 0, 0);
	cursor->setCursorPos(oldX, oldY);
	_scene->_x = oldScrollX;
	_scene->_y = oldScrollY;
}

// CFPController::RunInteractionWithMouse (14D5E0)
void FPController::runInteractionWithMouse(const Common::String &interactionId, float x, float y) {
	Interact *interact = getGameLoaderInteractionController()->findInteractionByName(interactionId);
	if (!interact)
		return;
	VisibleObject *object = interact->getObject();
	if (object == _interactObject)
		return;
	_interactObject = object;
	if (hero()->_queue)
		hero()->_queue->stop(false);
	hero()->stopMovement();
	MessageQueue *queue = _scene->addInteractionQueue(interact->_messageQueue, interact);
	Command *started = new Command(0, kCmdMessage, 0, 0, 0, 0, 0, 0, 0, 0);
	started->_messageName = "INTERACT_STARTED";
	started->_args["msg"] = "INTERACT_STARTED";
	started->_args["param"] = interactionId;
	started->_excFlags = 2;
	queue->addCommand(0, started);
	// CFPController::CreateMouseCommand
	queue->addCommandToEnd(createMouseCommand(_scene, x, y, g_ngi->_inputController->getObjectId()));
	hero()->setQueue(queue);
	queue->run(2);
}

// CFPController::OnRender (14B704)
void FPController::onRender(Common::Point) {
	checkInvItem();
}

// CFPController::CheckInvItem (14B5B8): type 102 means the item of the cursor can be used here
void FPController::checkInvItem() {
	CursorController *cursor = g_ngi->_inputController;
	Scene *current = g_ngi->getCurrentScene();
	int type = -1;
	if (current && current->_controller)
		type = current->_controller->getCursorType(cursor->_hotSceneX, cursor->_hotSceneY);
	const uint itemId = cursor->getObjectId();
	// --debugflags=info: the item outline on the cursor comes and goes
	static bool outlineShown = false;
	const bool outlineOn = type == 102 && itemId;
	if (outlineOn != outlineShown) {
		outlineShown = outlineOn;
		debugC(1, kDebugInfo, "INFO t %u HIGHLIGHT %s item %d at the scene point %d,%d", g_system->getMillis(), outlineOn ? "on" : "off", itemId, (int)cursor->_hotSceneX, (int)cursor->_hotSceneY);
	}
	if (type != 102) {
		_hintedItemId = 0;
		return;
	}
	if (!itemId)
		return;
	if (itemId != _hintedItemId) {
		if (Sound *sound = g_ngi->findSound(23131)) // 0x5A5B
			sound->play(0, 0);
		_hintedItemId = itemId;
	}
	uint32 pictureId;
	if (!g_ngi->_gameProject->_objectIds.findId(g_ngi->_gameProject->_objectIds.findName(_hintedItemId) + "_H", pictureId))
		return;
	Scene *inventoryScene = g_ngi->findScene(SC_INV);
	PictureObject *outline = inventoryScene ? inventoryScene->findPictureObjectById(pictureId, 0) : nullptr;
	if (!outline || !cursor->getObject())
		return;
	const Vector2 pos = cursor->getObjectPos(*cursor->getObject());
	outline->renderAtPos(pos.x - 4, pos.y - 4);
}

// CFPController::OnGuiEvent (14E610)
void FPController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event == "unpress" && id == "BTN_SKIP_ARCADE") {
		skipArcade();
		g_ngi->_inventory->_guiManager->getElement(id)->deactivate();
	}
}

// CFPController::UpdateUserCmd (14C800)
bool FPController::updateUserCmd(Command *cmd, uint32 elapsed) {
	const Common::String type = cmd->getParamString("type", "");
	if (type == "GO_MCTL")
		return updateCmdMctl();
	if (type == "SET_SCROLL")
		return updateCmdScroll(cmd);
	return false;
}

uint32 random31() {
	return g_ngi->_rnd.getRandomNumber(0x7FFFFFFF);
}

int scaledRandom(int n) {
	const int32 product = (int32)((uint32)n * random31());
	return product / 0x7FFFFFFF;
}

// CFPController::GetCursorType (14EAC0)
int FPController::getCursorType(float x, float y) {
	int type = -1;
	if (g_ngi->_objHelperManager && g_ngi->_objHelperManager->isHitObjHelper(_scene, x, y))
		type = 116;
	const VisibleObject *hit = g_ngi->_inputController->getInteractHitObject();
	const uint id = hit ? (uint16)hit->_id : 0;
	if (_cursorTypes.contains(id))
		type = _cursorTypes[id];
	const int border = checkBorders(x, y);
	if (border == 1)
		type = 5;
	else if (border == -1)
		type = 3;
	if (g_ngi->_inputController->getObject())
		return getGameLoaderInteractionController()->findInteractionUnderCursor() ? 102 : 101;
	return type;
}

// CFPController::FillCursorData (14F64C)
void FPController::fillCursorData() {
	const XmlNode &cursors = g_ngi->_stateManager->getRootData(g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(_scene->_sceneId)).c_str()).child("CURSORS");
	for (uint i = 0; i < cursors.childCount(); i++) {
		const XmlNode &item = cursors[i];
		if (item.name() != "CURSOR")
			continue;
		const uint32 id = g_ngi->_gameProject->_objectIds.find(item.attrStr("id", ""));
		if (!_cursorTypes.contains(id))
			_cursorTypes[id] = item.attrInt("type", 0);
	}
}

// CFPController::OnRenderBottom
void FPController::onRenderBottom(Common::Point) {
	if (g_ngi->_tremble)
		g_ngi->_tremble->preRender();
}

// CFPController::OnMouseMove: the pressed exits follow the finger, then the achievements
bool FPController::onMouseMove(uint32 id, float x, float y) {
	g_ngi->_exitManager->onMouseMove(x, y);
	g_ngi->_achievementsManager->onMouseMove(x, y);
	return false;
}

// CFPController::IsNeedReact (14B538)
bool FPController::isNeedReact(float x, float y) {
	if (g_ngi->_inputController->getObject() || !canInterruptManQueue())
		return false;
	VisibleObject *hit = _scene->getVisObjVHitInteract(x, y);
	if (_interactObject == hit)
		return false;
	if (!getGameLoaderInteractionController()->findInteraction(x, y) && getCursorType(x, y) != 1)
		return false;
	return getCursorTypeTop(x, y) != 0;
}

// CFPController::OnMouseLKeyUpTop
bool FPController::onMouseLKeyUpTop(uint32 id, float x, float y) {
	if (g_ngi->_exitManager->getState() != kExitPressed && !_dragged && isNeedReact(x, y)) {
		if (_react) {
			_react->moveToStaticChain(ST_REACT);
			_react->setCenterF(x, y);
			_react->_flags |= 4;
			_react->startMovement(MV_REACT, 0, -1);
		}
	}
	g_ngi->_exitManager->onMouseLKeyUp(x, y);
	g_ngi->_achievementsManager->onMouseLKeyUp(x, y);
	// CObjHelperManager::CatchObjHelper: a tap on the glow that falls into the scene
	bool caught = false;
	if (g_ngi->_objHelperManager)
		caught = g_ngi->_objHelperManager->catchObjHelper(_scene, x, y);
	if (caught)
		resetSwipeParams();
	return caught;
}

// CFPController::OnRenderTop
void FPController::onRenderTop(Common::Point scroll) {
	g_ngi->_exitManager->onRender(scroll.x, scroll.y);
	g_ngi->_achievementsManager->onRender(scroll.x, scroll.y);

	// 202104: the bars beside the scene are gone, widescreenBgr.png shows there
	if (g_ngi->_gameVersion < 202104) {
		const float scrollX = scroll.x;
		Render &render = g_ngi->_render;
		if (scrollX < 0.0f)
			render.drawQuad(0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -scrollX, static_cast<float>(render._height), 0.0f, false);
		const int sceneWidth = _scene->_dims.x; // CScene::GetSceneDims
		if (static_cast<float>(static_cast<uint>(sceneWidth - render._width)) < scrollX)
			render.drawQuad(0.0f, 0.0f, 0.0f, 1.0f, static_cast<float>(sceneWidth) - scrollX, 0.0f, scrollX, static_cast<float>(render._height), 0.0f, false);
	}

	if (g_ngi->_tremble)
		g_ngi->_tremble->postRender();
}

} // End of namespace Fullpipe

} // End of namespace NGI
