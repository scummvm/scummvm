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
#include "ngi/input.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/sound.h"
#include "ngi/statics.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/achievements.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/fpcontroller.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/help.h"
#include "ngi/fullpipe/hintmanager.h"
#include "ngi/fullpipe/noactionlogger.h"
#include "ngi/fullpipe/objhelper.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/map.h"
#include "ngi/guimanager.h"
#include "ngi/inventory.h"
#include "ngi/fullpipe/tremble.h"

namespace NGI {

// CInventoryController, inventory.xml
void sceneController_initInventory() {
	g_ngi->_inventoryScene = g_ngi->_inventory;
	if (g_ngi->_inventory) {
		if (!g_ngi->_inventory->_controller)
			createSceneController(0); // CInventoryController
		g_ngi->_inventory->_controller->onShow();
		g_ngi->_inventory->recalcItemPos();
	}
}

// The Android scene controllers (CFPController, the base class of all CScNNController) execute the USER commands
// of the message queues: CMessageQueue::ExecuteUserCmd picks the scene (parameter "sc", else the scene of the
// queue) and calls its controller, CFPController::ExecuteUserCmd dispatches on the "type" parameter. SET_LOGIC and
// MOVE_TO_STATIC have their own command kinds in the loader and do not come here.

// CIDList::FindId: 0 for an unknown name
static int findId(const Common::String &name) {
	uint32 id = 0;
	if (!name.empty())
		g_ngi->_gameProject->_objectIds.findId(name, id);
	return id;
}

static float floatArg(const Command *cmd, const char *name, float defaultValue) {
	return cmd->_args.contains(name) ? strtof(cmd->_args[name].c_str(), nullptr) : defaultValue;
}

static bool boolArg(const Command *cmd, const char *name) {
	const Common::String value = cmd->_args.getValOrDefault(name);
	return value == "1" || value.equalsIgnoreCase("true");
}

// CMessageQueue::ExecuteCmdSetActiveInteraction
static void execSetActiveInteraction(Command *cmd) {
	getGameLoaderInteractionController()->setActive(cmd->_args.getValOrDefault("int"), findId(cmd->_args.getValOrDefault("sc")),
		findId(cmd->_args.getValOrDefault("obj")), floatArg(cmd, "act", 1.0f), floatArg(cmd, "add", 0.0f));
}

// CMessageQueue::ExecuteUserCmd (10E68C); Windows queues without a scene use the current one
Scene *getUserCommandScene(const Command *cmd, const MessageQueue *queue) {
	Scene *scene = nullptr;
	const Common::String sceneName = cmd->_args.getValOrDefault("sc");
	if (!sceneName.empty())
		scene = g_ngi->findScene(findId(sceneName));
	int sceneInStack = cmd->_args.contains("sceneInStack") ? atoi(cmd->_args["sceneInStack"].c_str()) : -1;
	if ((int)g_ngi->_sceneStack.size() <= sceneInStack)
		sceneInStack = (int)g_ngi->_sceneStack.size() - 1;
	if (sceneInStack >= 0 && (int)g_ngi->_sceneStack.size() > sceneInStack)
		scene = g_ngi->getSceneInStack(sceneInStack);
	if (!scene && queue)
		scene = queue->_scene;
	if (!scene)
		scene = g_ngi->getCurrentScene();
	return scene;
}

void executeUserCommand(Command *cmd, MessageQueue *queue) {
	if (cmd->_messageName == "SET_ACTIVE_INTERACTION") {
		execSetActiveInteraction(cmd);
		return;
	}

	Scene *scene = getUserCommandScene(cmd, queue);
	if (scene && scene->_controller)
		scene->_controller->executeUserCmd(cmd, queue);
}

// CFPController::ExecuteUserCmd
void FPController::executeUserCmd(Command *cmd, MessageQueue *queue) {
	const Common::String &type = cmd->_messageName;
	Scene *scene = _scene;

	if (type == "SET_SCROLL") {
		execCmdScroll(cmd);
	} else if (type == "SET_EXIT_STATE") {
		const int id = findId(cmd->_args.getValOrDefault("picId"));
		if (id)
			g_ngi->_exitManager->setExitState(id, atoi(cmd->_args.getValOrDefault("state").c_str()));
	} else if (type == "EXIT_ROTATE") {
		g_ngi->_exitManager->rotateArrow(findId(cmd->_args.getValOrDefault("picId")), cmd->_args.getValOrDefault("where"));
	} else if (type == "EXIT_RESET_INTERSECT") {
		g_ngi->_exitManager->resetExitIntersect(findId(cmd->_args.getValOrDefault("picId")), boolArg(cmd, "intersect"));
	} else if (type == "TASK_ACTIVATE") {
		const Common::String taskId = cmd->_args.getValOrDefault("taskId");
		if (g_ngi->_taskManager && !(boolArg(cmd, "check_closed") && g_ngi->_taskManager->isTaskClosed(taskId)))
			g_ngi->_taskManager->activateTask(taskId);
	} else if (type == "TASK_DEACTIVATE") {
		if (g_ngi->_taskManager)
			g_ngi->_taskManager->deactivateTask(cmd->_args.getValOrDefault("taskId"));
	} else if (type == "ADD_ACHIEVEMENT_ACTIVITY") {
		// CAchievementsManager::AddActivatingCounter
		g_ngi->_achievementsManager->addActivatingCounter(cmd->_args.getValOrDefault("achievementId"), atoi(cmd->_args.getValOrDefault("procent").c_str()),
			cmd->_args.getValOrDefault("item", "UNDEF"));
	} else if (type == "GO_MCTL" || type == "MOUSE" || type == "SET_CENTER" || type == "TUTORIAL_ACTIVATE" || type == "SHOW_CHAPTER_DIALOG" || type == "CATALOG" ||
			type == "ENABLE_CHARACTER" || type == "HINT_ENABLE" || type == "SHOW_REVIEW") {
		// Handled by CFPController::ExecuteUserCmd, waiting for the subsystems they belong to (TASK_* are in taskmanager.cpp)
		static Common::HashMap<Common::String, bool> reported;
		if (!reported.contains(type)) {
			reported[type] = true;
			warning("STUB/untested: Android user command %s is not implemented yet", type.c_str());
		}
	} else {
		debugC(1, kDebugEvents, "Android user command %s is ignored (not handled by CFPController)", type.c_str());
	}
}

// the camera is the scene position (CScene +40/+44), widescreen margin as in CRender +24

namespace {

// CFPController::ExecCmdScroll helper
float floatParam(const Command *cmd, const char *name, float defaultValue) {
	return cmd->_args.contains(name) ? strtof(cmd->_args[name].c_str(), nullptr) : defaultValue;
}

bool boolParam(const Command *cmd, const char *name) {
	const Common::String value = cmd->_args.getValOrDefault(name);
	return value == "1" || value.equalsIgnoreCase("true");
}

} // End of anonymous namespace

// CGame::AssignController; made at first use of the scene (the original: all at the start)
FPController &sceneController(Scene &scene) {
	if (!scene._controller)
		createSceneController(scene._sceneId); // registers itself in the scene
	return static_cast<FPController &>(*scene._controller);
}

// CFPController::CFPController; margins and offsets (+36 ... +48) are set by each OnShow
FPController::FPController(int sceneId) : ISceneController(sceneId) {
	initBorders();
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
	return _scene->_dims.x > g_ngi->gameWidth() ? static_cast<float>(g_ngi->_wideOfs) : 0.0f;
}

bool FPController::isScrollXScene() const {
	return _scene->_dims.x > g_ngi->gameWidth();
}

bool FPController::isScrollYScene() const {
	return _scene->_dims.y > g_ngi->_backgroundSurface.h;
}

// CFPController::OnShow, camera part; not ported: ResetSwipeParams, flurry, hints, GUI helpers
void FPController::onShow() {
	// CMap::Update: the scene and the entrance it was entered through appear on the map
	if (g_ngi->_map)
		g_ngi->_map->update(_scene->_sceneId, _scene->_currentEntranceId);
	_follow = hero();
	if (_scene->_currentEntranceId) { // CScene::GetCurrentEntranceId
		_scene->_x = marginX();
		_scene->_y = 0;
	}
	_targetX = 0;
	_targetY = 0;
	_smooth = false;
	_touching = false;
	_dragged = false;
	resetSwipeParams();
	g_ngi->_sceneRect.moveTo(_scene->_x, _scene->_y);

	if (PictureObject *button = _scene->findPictureObjectById(PIC_SC8_ARCADENOW, 0))
		button->_flags &= ~4;

	// CHelp::OnShowScene
	g_ngi->_help->onShowScene(_scene->_sceneId);

	// CExitManager::OnShow: the exits of a scene that does not lie over another one
	if (!_scene->_putPrev)
		g_ngi->_exitManager->onShow(_scene->_sceneId);
}

// CFPController::ResetSwipeParams
void FPController::resetSwipeParams() {
	_touching = false;
	_dragged = false;
	_touchOffsetX = _touchOffsetY = -1;
	_touchCameraX = _touchCameraY = -1;
	_touchStartCameraX = _touchStartCameraY = -1;
	_touchX = _touchY = -1;
}

// CFPController::InitBorders: the points of the BORDER of the scene in data.xml
void FPController::initBorders() {
	_hasLeftBorder = _hasRightBorder = false;
	GameVar *scenes = g_ngi->getGameLoaderGameVar();
	GameVar *sceneVar = scenes ? scenes->getSubVarByName(g_ngi->gameIdToStr(_scene->_sceneId)) : nullptr;
	GameVar *border = sceneVar ? sceneVar->getSubVarByName("BORDER") : nullptr;
	if (!border)
		return;
	for (GameVar *item = border->_subVars; item; item = item->_nextVarObj) {
		const int x = item->getSubVarAsInt("x");
		const int y = item->getSubVarAsInt("y");
		if (item->_varName == "LeftBorder") {
			_hasLeftBorder = true;
			_leftBorderX = x;
			_leftBorderY = y;
		} else if (item->_varName == "RightBorder") {
			_hasRightBorder = true;
			_rightBorderX = x;
			_rightBorderY = y;
		}
	}
}

// CFPController::ExecCmdScroll
void FPController::execCmdScroll(Command *cmd) {
	if (_scene->_pictureObjects.empty())
		return;

	float x = floatParam(cmd, "x", 0.0f);
	float y = floatParam(cmd, "y", 0.0f);
	const Dims sceneSize = _scene->_dims;
	const int viewWidth = g_ngi->gameWidth();
	const int viewHeight = g_ngi->_backgroundSurface.h;

	// same order as the original; the widescreen margin keeps the whole screen inside the scene
	if (viewWidth < sceneSize.x) {
		const float margin = g_ngi->_wideOfs;
		if (x < margin)
			x = margin;
		if (y < 0.0f)
			y = 0.0f;
		if (x > sceneSize.x - viewWidth - margin)
			x = sceneSize.x - viewWidth - margin;
		if (y > sceneSize.y - viewHeight)
			y = sceneSize.y - viewHeight;
	}

	if (boolParam(cmd, "scroll") && _scene == g_ngi->_currentScene) {
		// the camera moves towards the point (+52/+56), 3 pixels every 10 ms, see updateCamera
		scrollTo(x - _scene->_x, y - _scene->_y);
	} else {
		_scene->_x = (int)x;
		_scene->_y = (int)y;
		if (_scene == g_ngi->_currentScene)
			g_ngi->_sceneRect.moveTo((int)x, (int)y);
	}

	cmd->_args["x"] = Common::String::format("%d", (int)x);
	cmd->_args["y"] = Common::String::format("%d", (int)y);
}

// CFPController::UpdateCmdScroll
bool FPController::updateCmdScroll(const Command *cmd) {
	if (fabsf(_scene->_x - floatParam(cmd, "x", 0.0f)) >= 3.0f || fabsf(_scene->_y - floatParam(cmd, "y", 0.0f)) >= 3.0f)
		return true;
	_smooth = false;
	return false;
}

// CFPController::LimitScroll
void FPController::limitScroll() {
	const float margin = marginX();
	if (_scene->_x < margin) {
		_scene->_x = margin;
		_targetX = 0;
	}
	if (_scene->_y < 0) {
		_scene->_y = 0;
		_targetY = 0;
	}
	if (_scene->_x > _scene->_dims.x - g_ngi->gameWidth() - margin) {
		_scene->_x = _scene->_dims.x - g_ngi->gameWidth() - margin;
		_targetX = 0;
	}
	if (_scene->_y > _scene->_dims.y - g_ngi->_backgroundSurface.h) {
		_scene->_y = _scene->_dims.y - g_ngi->_backgroundSurface.h;
		_targetY = 0;
	}
}

// CFPController::CheckBorders: 1 when the cursor is at the right edge and the scene goes on, -1 at the left edge (not on the top bar)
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
	const Common::Point center = _follow->getCenter();
	_heroCenterX = center.x;
	_heroCenterY = center.y;
	const float cx = cursorX();
	const float cy = cursorY();
	const bool free = _scene->_motionController && !g_ngi->_currSelectedInventoryItemId;
	bool edge = false;
	const int viewWidth = g_ngi->gameWidth();
	const int viewHeight = g_ngi->_backgroundSurface.h;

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
			_scene->_x = (int)_targetX;
			_scene->_y = (int)_targetY;
		} else {
			const float dx = _targetX - _scene->_x;
			const float dy = _targetY - _scene->_y;
			_targetX = _scene->_x + dx / (g_ngi->gameWidth() / 102.0f);
			_targetY = dy + _scene->_y;
			_scene->_x = (int)_targetX;
			_scene->_y = (int)_targetY;
			_touchOffsetX = screenX;
			_touchOffsetY = screenY;
			_touchCameraX = _scene->_x;
			_touchCameraY = _scene->_y;
		}
		_targetX = 0;
		_targetY = 0;
		return true;
	}

	float limit = _scene->_dims.x;
	float lowest = 0;
	if (g_ngi->gameWidth() < _scene->_dims.x) {
		lowest = g_ngi->_wideOfs + 0.0f;
		limit -= g_ngi->_wideOfs;
	}
	if (limit < _scene->_x + g_ngi->gameWidth()) {
		float step = (fabsf(_scene->_x - limit + g_ngi->gameWidth()) * 5.0f) / 102.0f;
		if (step < 0.5f)
			step = 0.5f;
		_scene->_x = (int)(_scene->_x - step);
		_targetX = 0;
		if (_scene->_x < limit - g_ngi->gameWidth())
			_scene->_x = (int)(limit - g_ngi->gameWidth());
		return true;
	}
	if (_scene->_x < lowest) {
		float step = (fabsf(_scene->_x - lowest) * 5.0f) / 102.0f;
		if (step < 0.5f)
			step = 0.5f;
		_scene->_x = (int)(_scene->_x + step);
		_targetX = 0;
		if (_scene->_x > lowest)
			_scene->_x = (int)lowest;
		return true;
	}
	return false;
}

// CFPController::TestScroll: at most 3 pixels towards the target, the camera stops at the ends of the scene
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

	_scene->_x += static_cast<int>(dx);
	_scene->_y += static_cast<int>(dy);
}

// CFPController::OnUpdate, the camera part: every 10 ms UpdateScroll, TestScroll unless touching
void FPController::onUpdate(uint32 elapsed) {
	// the time restarts while the hero cannot be swiped (CanSwipeMan(0, 0) is false)
	g_ngi->_hintManager->onUpdate(elapsed);
	g_ngi->_noActionLogger->onUpdate(elapsed);
	if (!canSwipeMan(0.0f, 0.0f))
		g_ngi->_noActionLogger->_time = 0;
	checkTutorial();
	checkQueues();
	_elapsed += elapsed;
	const int oldX = _scene->_x;
	const int oldY = _scene->_y;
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
	if (_scene->_x != oldX || _scene->_y != oldY) {
		debugC(2, kDebugSceneLogic, "camera %d -> %d (target %g, follow %d)", oldX, _scene->_x, _targetX, _follow != nullptr);
		g_ngi->_sceneRect.moveTo(_scene->_x, _scene->_y);
	}
}

// CFPController::CanInterruptManQueue; not ported: CMessageQueue::CanInterrupt (interrupt state)
bool FPController::canInterruptManQueue() const {
	return hero() && (g_ngi->_gameVersion >= 201509 ? hero()->canInterruptQueue() : !hero()->_messageQueueId);
}

// CFPController::CheckQueues (hero's queue part: +72, +76, +88, +192) and the swipe flag (+212)
void FPController::checkQueues() {
	if (hero() && !hero()->getMessageQueue() && !hero()->_messageQueueId) {
		_walkQueue = nullptr;
		_interactionQueue = nullptr;
		_lastTargetX = 0;
		_lastTargetY = 0;
		_interactObjectId = 0;
		_swipeDirection = 0;
		_swiped = false;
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
			_interactObjectId = 0;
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
	return !g_ngi->_currSelectedInventoryItemId && hero() && g_ngi->_aniHandler->isObjectAttached(hero()->_id) && canInterruptManQueue();
}

// CFPController::MctlStartMove
MessageQueue *FPController::mctlStartMove(int x, int y, bool fuzzy, int staticsId, bool mirror) {
	checkQueues();
	MotionController *controller = _scene->_motionController.get();
	if (controller && (fuzzy || controller->_isEnabled) && canInterruptManQueue()) {
		if (g_ngi->_gameVersion >= 201509) {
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
		const Common::Point center = hero()->getCenter();
		if (_scene->_motionController->checkPoint(center.x, center.y)) {
			if (mctlStartMove((int)x, (int)y, false, 0, false))
				return true;
			if (nearest) {
				const Common::Point point = _scene->_motionController->getNearestWalkPoint((int)x, (int)y);
				if (point.x != -1 && point.y != -1)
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
	const int viewHeight = g_ngi->_backgroundSurface.h;
	auto nearestPoint = [&](float nx, float ny) {
		const Common::Point point = controller->getNearestWalkPoint((int)nx, (int)ny);
		return point;
	};

	if (_scene->_x >= 0.0f) {
		if (_scene->_dims.x >= _scene->_x + viewWidth) {
			// the scene is not at its right end: the middle of the screen
			const Common::Point point = nearestPoint(_scene->_x + viewWidth * 0.5f, _scene->_y + viewHeight * 0.5f);
			px = point.x;
			y = point.y;
			_swipeDirection = 0;
		} else {
			if (!_hasRightBorder) {
				const Common::Point point = nearestPoint(_scene->_dims.x, _scene->_y + viewHeight * 0.5f);
				px = point.x;
				y = point.y;
			} else {
				x = _rightBorderX;
				y = _rightBorderY;
				px = x - 1.0f;
			}
			_swipeDirection = 1;
		}
	} else {
		if (!_hasLeftBorder) {
			const Common::Point point = nearestPoint(0, _scene->_y + viewHeight * 0.5f);
			px = point.x;
			y = point.y;
		} else {
			x = _leftBorderX;
			y = _leftBorderY;
			px = x + 1.0f;
		}
		_swipeDirection = -1;
	}
	const Common::Point point = nearestPoint(px, y);
	outX = point.x;
	outY = point.y;
}

// CFPController::MoveBorders
bool FPController::moveBorders(float x, float y) {
	if (!_follow)
		return false;
	const Common::Point center = _follow->getCenter();
	_heroCenterX = center.x;
	_heroCenterY = center.y;
	MotionController *controller = _scene->_motionController.get();
	const bool active = controller && controller->_isEnabled && !g_ngi->_currSelectedInventoryItemId;
	if (x <= _heroCenterX) {
		if (_leftBorderX < x || _leftBorderX < _heroCenterX) {
			if (y > 60.0f && active)
				return mctlStartMove((int)_leftBorderX, (int)_leftBorderY, false, 0, false) != nullptr;
		}
		return false;
	}
	if (!(_rightBorderX > x) && !(_rightBorderX > _heroCenterX))
		return false;
	if (!active)
		return false;
	return mctlStartMove((int)_rightBorderX, (int)_rightBorderY, false, 0, false) != nullptr;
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
	const Common::Point center = hero()->getCenter();
	const float x = _swipeDirection == -1 ? 2.0f : _scene->_dims.x - 2.0f;
	// CInteractionController::FindInteraction(x, y), CInteract::Run: the object at the edge is handled like a tap on it
	GameObject *target = _scene->findPictureObjectAtPos((int)x, center.y);
	AniObject *actor = _scene->findAniObjectAtPos((int)x, center.y);
	if (actor && (!target || actor->_z < target->_z))
		target = actor;
	if (!target || !canInteractAny(hero(), target, 0))
		return false;
	if (target->_id != _interactObjectId)
		handleObjectInteraction(hero(), target, 0);
	_interactObjectId = target->_id;
	_swipeDirection = _swipeDirection == -1 ? -2 : 2;
	_swipeWalking = true;
	return true;
}

// CFPController::TestSwipe
void FPController::testSwipe() {
	if (_scene->_sceneId != g_ngi->_currentScene->_sceneId)
		return;
	if (!canSwipeMan(cursorX(), cursorY()))
		return;
	if (!hero())
		return;
	if (_swipeDirection >= -1 && _swipeDirection <= 1) {
		const Common::Point center = hero()->getCenter();
		if (_swipeThreshold > fabsf(static_cast<float>(center.x)))
			_swipeDirection = -1;
		else if (_swipeThreshold > fabsf(static_cast<float>(_scene->_dims.x - center.x)))
			_swipeDirection = 1;
		else
			_swipeDirection = 0;
	}
	if (_swipeDirection == 0) {
		if (_scene->_x < 0.0f || _scene->_dims.x < _scene->_x + g_ngi->gameWidth())
			_swipeWalking = false;
	}
	if (!_swipeWalking && _touching) {
		if (fabsf(_touchX - cursorX()) > 5.0f || fabsf(_touchStartCameraX - _scene->_x) > 5.0f)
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

// CFPController::OnMouseLKeyUp, the last part: a tap on the scene when no interaction is under the cursor and no item is on the cursor. At the
// edge of the screen the hero goes to the border of the scene (CheckBorders, MoveBorders), else to the point, when it is more than 30 pixels
// from the last target (CFPController::MctlStartMove with fuzzy 0, the motion controller decides what is reachable).
bool FPController::onTapWalk(float x, float y) {
	MotionController *controller = _scene->_motionController.get();
	// CFPController::OnMouseLKeyUp: the walk to the touch point is only done when no object is in the cursor (CCursorController +88); the item of a drop that is
	// refused goes back to the bar and Dude stays
	if (_swiped || !controller || !controller->_isEnabled || g_ngi->_inputController->getObjectId() || _interactObjectId)
		return false;
	if (checkBorders(x, y) != 0)
		return moveBorders(x, y);
	if (fabsf(x - _lastTargetX) > 30.0f || fabsf(y - _lastTargetY) > 30.0f)
		return mctlStartMove((int)x, (int)y, false, 0, false) != nullptr;
	return false;
}

// CFPController::OnMouseLKeyUp, the first part: after a drag of the scene beyond 5 pixels the hero is sent to the point at the end of the scene
// (CalcFinPoint, TrySwipeMan); the touch is over. The result is true when the touch was a scroll or a swipe, so no tap follows.
bool FPController::onMouseLKeyUpSwipe(float x, float y) {
	bool handled = false;
	if (canSwipeMan(x, y)) {
		if (_follow != hero() || _smooth || g_ngi->_currSelectedInventoryItemId) {
			handled = false;
		} else {
			if (fabsf(_touchStartCameraX - _scene->_x) > 5.0f && !_interactObjectId) {
				if (g_ngi->gameWidth() < _scene->_dims.x) {
					_swiped = true;
					// CTutorialManager::FinishTutorial("EXTRA_TUTORIAL_USE_SWIPE") is not ported
					float px = 0;
					float py = 0;
					calcFinPoint(px, py);
					if (fabsf(px - _lastTargetX) > 50.0f)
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
	return handled;
}

void FPController::setFollowHero(bool follow) {
	_follow = follow ? hero() : nullptr;
}

// CFPController::OnMouseLKeyUp: the swipe part, then the tap (the scene controllers that react to the tap before the hero walks do so between
// the two: ADAPTATION, in the original the tap is a part of this function and the scene controller runs after the base call)
bool FPController::onMouseLKeyUp(uint32 id, float x, float y) {
	if (onMouseLKeyUpSwipe(x, y))
		return true;
	return onTap(x, y);
}

// CFPController::OnMessage. Ported: the messages of the lift (CLift), MSG_SET_SAVING (CBaseSettings::SetSaving is a STUB) and the lift part of MSG_RESETDEST.
// Ported: INVENTORY_ITEM_IN_CURSOR / FROM_CURSOR, INTERACT_PRESTART / ENDED. Not ported: the rest of MSG_RESETDEST (the hero's queue), INVENTORY_ITEM_INC / DEC_COUNTER,
// INTERACT_STARTED, CHEATER_*, the tutorial and the other messages.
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
		static bool warned = false;
		if (!warned) {
			warned = true;
			warning("STUB/untested: CBaseSettings::SetSaving (the saves are not blocked while the lift moves)");
		}
	} else if (message == "MSG_RESETDEST") {
		// the hero's walk queue was interrupted: forget it, the following interaction queue stops
		if (g_ngi->_gameVersion >= 201509 && queue && queue == _walkQueue) {
			if (queue == hero()->getMessageQueue())
				hero()->setQueue(nullptr);
			MessageQueue *interactionQueue = _interactionQueue;
			_walkQueue = nullptr;
			_lastTargetX = 0;
			_lastTargetY = 0;
			if (interactionQueue && interactionQueue->_curIndex != -1) {
				interactionQueue->interrupt(false);
				_interactionQueue = nullptr;
				_interactObjectId = 0;
			}
		}
		g_ngi->lift().onResetDest(queue);
	} else if (message == "INVENTORY_ITEM_IN_CURSOR") {
		onItemInCursor(param);
	} else if (message == "INVENTORY_ITEM_FROM_CURSOR") {
		onItemFromCursor(param);
	} else if (message == "INTERACT_PRESTART") {
		onInteractPrestart();
	} else if (message == "INTERACT_ENDED") {
		onInteractEnded(param, queue);
	}
}

// CFPController::OnItemInCursor (149478)
void FPController::onItemInCursor(const Common::String &itemId) {
	InventoryItem *item = g_ngi->_inventory->getItemByName(itemId);
	if (!item)
		return;
	item->setState(1);
	g_ngi->_inventory->renewVisibleItem(item);
	_itemInCursorId = (uint16)item->_picture->_id;
}

// CFPController::OnItemFromCursor (149BD8): the item shows again, unless an interaction that started with it is still running (INTERACT_PRESTART).
// The analytics counter "failcount" (CFlurryEventManager::IncAdditonalParam) is not ported.
void FPController::onItemFromCursor(const Common::String &itemId) {
	InventoryItem *item = g_ngi->_inventory->getItemByName(itemId);
	if (_itemInCursorId != _interactItemId) {
		if (item)
			item->setState(0);
		_itemInCursorId = _interactItemId;
	}
	static bool warned = false;
	if (!warned) {
		warned = true;
		warning("STUB/untested: INTERACT_PRESTART and INTERACT_ENDED are not posted by the interactions (CInteract::Run, the end of its queue): the item shows in the bar again as soon as it leaves the cursor");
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
	item->setState(1);
	g_ngi->_inventory->renewVisibleItem(item);
	_interactItemId = id;
}

// CFPController::OnInteractEnded (14BAFC); the analytics event "item found" is not ported
void FPController::onInteractEnded(const Common::String &interactionId, MessageQueue *queue) {
	if (_interactItemId) {
		if (InventoryItem *item = g_ngi->_inventory->getItem(_interactItemId))
			item->setState(0);
		_interactItemId = 0;
	}
}

// CInteractionController::FindInteractionUnderCursor (106D94): FindInteraction over the objects under the cursor (the lowest z first) with the item that it holds
bool FPController::hasInteractionUnderCursor() const {
	CursorController *cursor = g_ngi->_inputController;
	Scene *scene = g_ngi->getSceneInStack(0);
	const int heldItem = cursor->getObjectId();
	for (GameObject *object : cursor->getHitObjects(scene)) {
		if (canInteractAny(g_ngi->_aniMan, object, heldItem))
			return true;
	}
	return false;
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
	const Common::Point pos = cursor->getObjectPos(*cursor->getObject());
	outline->renderAtPos(pos.x - 4, pos.y - 4);
}

// CFPController::OnGuiEvent
void FPController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event == "unpress" && id == "BTN_SKIP_ARCADE") {
		skipArcade();
		if (g_ngi->_inventoryScene && g_ngi->_inventoryScene->_guiManager) {
			if (GuiElement *button = g_ngi->_inventoryScene->_guiManager->getElement(id))
				button->hideAndDeactivate();
		}
	}
}

// CFPController::UpdateUserCmd: SET_SCROLL waits until the camera is there; GO_MCTL (UpdateCmdMctl) is not ported yet
bool FPController::updateUserCmd(Command *cmd, uint32 elapsed) {
	const Common::String type = cmd->_args.getValOrDefault("type");
	if (type == "GO_MCTL")
		warning("STUB/untested: CFPController::UpdateCmdMctl");
	if (type == "SET_SCROLL")
		return updateCmdScroll(cmd);
	return false;
}

// CFPController::OnMouseLKeyUp (a tap) of every scene of an XML project: an interaction of the object under the finger, else the hero
// walks to the point. The scene 1 queue and the upper pipe of scene 1 are the only scene specific parts. ADAPTATION: the original finds
// the interaction with CInteractionController::FindInteraction and starts it with CInteract::Run (RunInteractionWithMouse).
uint32 random31() {
	return g_ngi->_rnd.getRandomNumber(0x7FFFFFFF);
}

int scaledRandom(int n) {
	const int32 product = (int32)((uint32)n * random31());
	return product / 0x7FFFFFFF;
}

// CFPController::GetCursorType (14EAC0); only the end: 101 with an item, 102 when usable
int FPController::getCursorType(float x, float y) {
	// the original's end replaces what the borders and object helpers said before
	if (g_ngi->_inputController->getObject())
		return hasInteractionUnderCursor() ? 102 : 101;
	static bool reported = false;
	if (!reported) {
		reported = true;
		warning("STUB/untested: CFPController::GetCursorType (D11: the cursor of the scene is chosen by the input code)");
	}
	return -1;
}

bool FPController::onTap(float tapX, float tapY) {
	Scene &scene = *_scene;
	AniObject *hero = g_ngi->_aniMan;
	// CFPController::OnMouseLKeyUp does not look at the queue of the hero: the walk interrupts it when it can be interrupted (MctlStartMove, CanInterruptManQueue)
	if (!hero || !scene._motionController) {
		debugC(1, kDebugInfo, "INFO t %u TAP %d,%d ignored: hero %p motion controller %p", g_system->getMillis(), (int)tapX, (int)tapY, (void *)hero, (void *)scene._motionController.get());
		return false;
	}
	const Common::Point pos(tapX, tapY);
	PictureObject *picture = scene.findPictureObjectAtPos(pos.x, pos.y);
	AniObject *actor = scene.findAniObjectAtPos(pos.x, pos.y);
	GameObject *target = scene.findGameObjectAtPos(pos.x, pos.y);
	debugC(2, kDebugSceneLogic, "FPController::onTap: %d,%d picture %d (z %d) actor %d (z %d)", pos.x, pos.y, picture ? picture->_id : 0, picture ? picture->_z : 0,
		actor ? actor->_id : 0, actor ? actor->_z : 0);
	// CLift::OnButtonUp: the lift door and the areas GD_SC3_LIFT ... GD_SC38_LIFT open the panel of the lift buttons
	if (target && g_ngi->isAndroidFullPipe() && (target->_id == ANI_LIFT || (target->_id >= 23116 && target->_id <= 23125)) && g_ngi->lift().onButtonUp(target))
		return true;

	const int exactId = target ? target->_id : 0;
	// CInteractionController::FindInteractionUnderCursor looks at the objects under the finger that take hits (the flag 2), the lowest z first: the pressed
	// arrow of an exit is not one of them, the object below it is
	{
		const int heldItem = g_ngi->_inputController->getObjectId();
		Common::String hits;
		for (GameObject *object : g_ngi->_inputController->getHitObjects(&scene)) {
			const bool can = canInteractAny(hero, object, heldItem);
			if (heldItem)
				hits += Common::String::format(" %d(z %d%s)", object->_id, object->_z, can ? " can" : "");
			if (can) {
				target = object;
				break;
			}
		}
		// --debugflags=info: what a drop of an item meets (the objects at the hot spot of the cursor, the object at the exact point)
		if (heldItem)
			debugC(1, kDebugInfo, "INFO t %u TAP %d,%d with item %d: the object at the point %d, the hit objects:%s, the target %d", g_system->getMillis(), pos.x, pos.y, heldItem, exactId,
				hits.c_str(), target ? target->_id : 0);
	}

	if (target) {
		uint32 upperPipe;
		if (g_ngi->_gameProject->_objectIds.findId("PIC_SC1_UTRUBA", upperPipe) && upperPipe == (uint16)target->_id)
			target = scene.findPictureObjectById(PIC_SC1_LADDER, 0);
		const int item = g_ngi->_inputController->getObjectId();
		debugC(2, kDebugSceneLogic, "FPController::onTap: target %d item %d can interact %d", target ? target->_id : 0, item, target ? canInteractAny(hero, target, item) : 0);
		if (target && canInteractAny(hero, target, item)) {
			return handleObjectInteraction(hero, target, item);
		}
	}
	return onTapWalk(pos.x, pos.y);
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

// CFPController::IsNeedReact (14B538). Not ported: CFPController::GetCursorType (D11), the second way of the original to say that the point reacts
// (cursor type 1), and CScene::GetVisObjVHitInteract (the first of the hit objects stands for it)
bool FPController::isNeedReact(float x, float y) {
	if (g_ngi->_inputController->getObject() || !canInterruptManQueue())
		return false;
	const Common::Array<GameObject *> &hits = g_ngi->_inputController->getHitObjects(_scene);
	const int hitId = hits.empty() ? 0 : hits.back()->_id;
	if (_interactObjectId == hitId)
		return false;
	for (GameObject *object : hits) {
		if (canInteractAny(hero(), object, 0))
			return true;
	}
	return false;
}

// CFPController::OnMouseLKeyUpTop; ANI_REACT is added at first use (original: OnSceneInit)
bool FPController::onMouseLKeyUpTop(uint32 id, float x, float y) {
	if (g_ngi->_exitManager->getState() != 2 && !_dragged && isNeedReact(x, y)) {
		if (!_react) {
			if (Scene *common = g_ngi->findScene(SC_COMMON))
				_react = common->findAniObjectById(ANI_REACT, 0);
			if (_react)
				_scene->addAni(_react, true);
		}
		if (_react) {
			if (_react->_movement)
				_react->stopMovementToPrev(true);
			_react->setStatic(ST_REACT);
			_react->setCenter(Common::Point((int)x, (int)y));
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

	// two DrawQuad calls: [0, -scroll] and [sceneWidth - scroll, scroll], shifted by the margin
	Graphics::ManagedSurface &target = g_ngi->_backgroundSurface;
	const float scrollX = scroll.x;
	const int ofs = g_ngi->_wideOfs;
	if (scrollX < 0.0f)
		target.fillRect(Common::Rect(ofs, 0, ofs + static_cast<int>(-scrollX), target.h), 0);
	const int sceneWidth = _scene->_dims.x; // CScene::GetSceneDims
	if (static_cast<float>(sceneWidth - g_ngi->gameWidth()) < scrollX)
		target.fillRect(Common::Rect(ofs + sceneWidth - static_cast<int>(scrollX), 0, ofs + sceneWidth, target.h), 0);

	if (g_ngi->_tremble)
		g_ngi->_tremble->postRender();
}

} // End of namespace NGI
