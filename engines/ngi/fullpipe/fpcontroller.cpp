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
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/statics.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/guimanager.h"
#include "ngi/inventory.h"
#include "ngi/fullpipe/tremble.h"

namespace NGI {

// CFPController::SkipArcade, a method of every arcade scene controller
void sceneController_skipArcade() {
	switch (g_ngi->_currentScene->_sceneId) {
	case SC_4:
		scene04_skipArcade();
		break;
	default:
		warning("STUB/untested: skipping the arcade of scene %d", g_ngi->_currentScene->_sceneId);
		break;
	}
}

static void inventory_onGuiEvent(Scene &inventory, const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;
	if (id == "BTN_SKIP") {
		GameVar *root = g_ngi->getGameLoaderGameVar();
		root->setSubVarAsInt("TutorialDisabled", 1);
		root->setSubVarAsInt("Scene1ExitsDisabled", 0);
		g_ngi->_currentScene->setExitState(0, 1);
		inventory._guiManager->getElement(id)->hideAndDeactivate();
	} else if (id == "PIC_INV_TASK") {
		sceneNotebook_show();
	} else if (id == "BTN_SKIP_ARCADE") {
		sceneController_skipArcade();
	} else {
		warning("STUB: Inventory::onGuiEvent(%s, %s)", id.c_str(), event.c_str());
	}
}

// CInventoryController, inventory.xml
void sceneController_initInventory() {
	g_ngi->_inventoryScene = g_ngi->findScene(SC_INV);
	if (g_ngi->_inventoryScene) {
		g_ngi->_inventoryScene->_guiEventHandler = inventory_onGuiEvent;
		getGameLoaderInventory()->recalcItemPos();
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

static void cameraScrollTo(float dx, float dy);

// CFPController::ExecCmdScroll
static void execScroll(Scene *scene, Command *cmd) {
	if (scene->_pictureObjects.empty())
		return;

	float x = floatArg(cmd, "x", 0.0f);
	float y = floatArg(cmd, "y", 0.0f);
	const Dims sceneSize = scene->_dims;
	const int viewWidth = g_ngi->gameWidth();
	const int viewHeight = g_ngi->_backgroundSurface.h;

	// Same order as the original. The widescreen margin (CRender +24, vertical +28 is 0) keeps the whole screen inside the scene
	if (viewWidth < sceneSize.x) {
		const float marginX = g_ngi->_wideOfs;
		if (x < marginX)
			x = marginX;
		if (y < 0.0f)
			y = 0.0f;
		if (x > sceneSize.x - viewWidth - marginX)
			x = sceneSize.x - viewWidth - marginX;
		if (y > sceneSize.y - viewHeight)
			y = sceneSize.y - viewHeight;
	}

	if (boolArg(cmd, "scroll") && scene == g_ngi->_currentScene) {
		// the camera moves towards the point (CFPController +52/+56), 3 pixels every 10 ms, see sceneCamera_update
		cameraScrollTo(x - scene->_x, y - scene->_y);
	} else {
		scene->_x = (int)x;
		scene->_y = (int)y;
		if (scene == g_ngi->_currentScene)
			g_ngi->_sceneRect.moveTo((int)x, (int)y);
	}

	cmd->_args["x"] = Common::String::format("%d", (int)x);
	cmd->_args["y"] = Common::String::format("%d", (int)y);
}

// CMessageQueue::ExecuteCmdSetActiveInteraction
static void execSetActiveInteraction(Command *cmd) {
	getGameLoaderInteractionController()->setActive(cmd->_args.getValOrDefault("int"), findId(cmd->_args.getValOrDefault("sc")),
		findId(cmd->_args.getValOrDefault("obj")), floatArg(cmd, "act", 1.0f), floatArg(cmd, "add", 0.0f));
}

void executeUserCommand(Command *cmd) {
	const Common::String &type = cmd->_messageName;

	if (type == "SET_ACTIVE_INTERACTION") {
		execSetActiveInteraction(cmd);
		return;
	}

	Scene *scene = g_ngi->_currentScene;
	const Common::String sceneName = cmd->_args.getValOrDefault("sc");
	if (!sceneName.empty()) {
		if (Scene *target = g_ngi->findScene(findId(sceneName)))
			scene = target;
	}
	// The original also takes "sceneInStack" (an index into the CGame scene stack), there is no scene stack yet
	if (!scene)
		return;

	if (type == "SET_SCROLL") {
		execScroll(scene, cmd);
	} else if (type == "SET_EXIT_STATE") {
		const int id = findId(cmd->_args.getValOrDefault("picId"));
		if (id)
			scene->setExitState(id, atoi(cmd->_args.getValOrDefault("state").c_str()));
	} else if (type == "EXIT_ROTATE") {
		scene->rotateExit(findId(cmd->_args.getValOrDefault("picId")), cmd->_args.getValOrDefault("where"));
	} else if (type == "EXIT_RESET_INTERSECT") {
		scene->resetExitIntersect(findId(cmd->_args.getValOrDefault("picId")), boolArg(cmd, "intersect"));
	} else if (type == "TASK_ACTIVATE") {
		const Common::String taskId = cmd->_args.getValOrDefault("taskId");
		if (g_ngi->_taskManager && !(boolArg(cmd, "check_closed") && g_ngi->_taskManager->isTaskClosed(taskId)))
			g_ngi->_taskManager->activateTask(taskId);
	} else if (type == "TASK_DEACTIVATE") {
		if (g_ngi->_taskManager)
			g_ngi->_taskManager->deactivateTask(cmd->_args.getValOrDefault("taskId"));
	} else if (type == "GO_MCTL" || type == "MOUSE" || type == "SET_CENTER" || type == "TUTORIAL_ACTIVATE" || type == "SHOW_CHAPTER_DIALOG" || type == "CATALOG" ||
			type == "ENABLE_CHARACTER" || type == "HINT_ENABLE" || type == "ADD_ACHIEVEMENT_ACTIVITY" || type == "SHOW_REVIEW") {
		// Handled by CFPController::ExecuteUserCmd, waiting for the subsystems they belong to (TASK_* are in taskmanager.cpp)
		static Common::HashMap<Common::String, bool> reported;
		if (!reported.contains(type)) {
			reported[type] = true;
			warning("Android user command %s is not implemented yet", type.c_str());
		}
	} else {
		debugC(1, kDebugEvents, "Android user command %s is ignored (not handled by CFPController)", type.c_str());
	}
}

// The camera of the Android scenes (CFPController::OnUpdate/UpdateScroll/DefaultScroll/LimitScroll/TestScroll/CheckBorders). The scene
// position (CScene +40/+44, Scene::_x/_y) is the camera. DefaultScroll sets a scroll target (CFPController +52/+56) from the hero and
// the cursor, TestScroll moves the camera towards it by 3 pixels every 10 ms. The touch variants (TouchScroll, MoveBorders: dragging the
// scene, tapping a border to walk) are not ported. The widescreen margin of CRender (+24, the vertical +28 is 0) is added where the original
// does: a scrolling scene keeps the whole screen inside the scene, the camera is the position of the middle 800x600 area.
namespace {

struct Camera {
	float targetX = 0; // CFPController +52
	float targetY = 0; // +56
	uint32 elapsed = 0; // CFPController +68: the time that is not used yet, 10 ms per step
	bool scrollX = true; // +64
	bool scrollY = true; // +65
	bool followHero = true; // +60: the object the camera follows (the hero), 0 while a scene controller moves the camera itself
	bool smooth = false; // +188: a SET_SCROLL command with scroll=1 is moving the camera
	// the margins of the scene controllers (CSc02Controller::CSc02Controller ...): +36, +40, +44, +48
	float marginX = 300;
	float marginY = 200;
	float offsetX = 400;
	float offsetY = 300;
};

Camera g_camera;

} // End of anonymous namespace

static void cameraScrollTo(float dx, float dy) {
	g_camera.targetX = dx;
	g_camera.targetY = dy;
	g_camera.smooth = true;
}

void sceneCamera_setFollowHero(bool follow) {
	g_camera.followHero = follow;
}

void sceneCamera_setScrollTarget(float dx) {
	g_camera.smooth = true;
	g_camera.targetX = dx;
}

// CFPController::UpdateCmdScroll: true while the camera is still on its way to the point of the SET_SCROLL command
bool sceneCamera_updateCmdScroll(const Command *cmd) {
	const Scene *scene = g_ngi->_currentScene;
	if (fabsf(scene->_x - floatArg(cmd, "x", 0.0f)) >= 3.0f || fabsf(scene->_y - floatArg(cmd, "y", 0.0f)) >= 3.0f)
		return true;
	g_camera.smooth = false;
	return false;
}

namespace {

float cameraViewWidth() { return g_ngi->gameWidth(); }
float cameraViewHeight() { return g_ngi->_backgroundSurface.h; }

// CRender +24 as the scroll functions read it: only a scene wider than the game area scrolls
float cameraMarginX(const Scene &scene) { return scene._dims.x > g_ngi->gameWidth() ? static_cast<float>(g_ngi->_wideOfs) : 0.0f; }

bool isScrollXScene(const Scene &scene) { return scene._dims.x > g_ngi->gameWidth(); }
bool isScrollYScene(const Scene &scene) { return scene._dims.y > g_ngi->_backgroundSurface.h; }

// CFPController::LimitScroll
void limitScroll(Scene &scene) {
	const float marginX = cameraMarginX(scene);
	if (scene._x < marginX) {
		scene._x = marginX;
		g_camera.targetX = 0;
	}
	if (scene._y < 0) {
		scene._y = 0;
		g_camera.targetY = 0;
	}
	if (scene._x > scene._dims.x - cameraViewWidth() - marginX) {
		scene._x = scene._dims.x - cameraViewWidth() - marginX;
		g_camera.targetX = 0;
	}
	if (scene._y > scene._dims.y - cameraViewHeight()) {
		scene._y = scene._dims.y - cameraViewHeight();
		g_camera.targetY = 0;
	}
}

// CFPController::CheckBorders: 1 when the cursor is at the right edge and the scene goes on, -1 at the left edge (not on the top bar)
int checkBorders(const Scene &scene, float cursorX, float cursorY) {
	const float marginX = cameraMarginX(scene);
	if (scene._x + cameraViewWidth() - cursorX < 47.0f && scene._x + cameraViewWidth() + marginX < scene._dims.x - 1)
		return 1;
	if (cursorX - scene._x < 47.0f && scene._x - marginX > 0.0f)
		return cursorY > 60.0f ? -1 : 0;
	return 0;
}

// CFPController::DefaultScroll
void defaultScroll(Scene &scene) {
	const AniObject *hero = g_ngi->_aniMan;
	if (!hero) {
		limitScroll(scene);
		return;
	}

	const Common::Point center = hero->getCenter();
	const float cursorX = g_ngi->_mouseScreenPos.x + scene._x;
	const float cursorY = g_ngi->_mouseScreenPos.y + scene._y;
	const bool free = scene._motionController && !g_ngi->_currSelectedInventoryItemId;
	const float marginX = cameraMarginX(scene);
	bool edge = false;

	const int border = checkBorders(scene, cursorX, cursorY);
	if (border == 1) {
		if (scene._x + cameraViewWidth() - marginX - center.x < 500.0f && free) {
			g_camera.targetX += 3.0f;
			if (g_camera.targetX + scene._x + cameraViewWidth() + marginX >= scene._dims.x)
				g_camera.targetX = 0;
		}
		edge = true;
	}
	if (border == -1) {
		if (center.x - scene._x + marginX < 500.0f && free) {
			g_camera.targetX -= 3.0f;
			if (g_camera.targetX + scene._x <= marginX)
				g_camera.targetX = 0;
		}
		limitScroll(scene);
		return;
	}
	if (edge) {
		limitScroll(scene);
		return;
	}

	if (g_camera.scrollX && isScrollXScene(scene)) {
		if (center.x >= scene._x - marginX + g_camera.marginX) {
			if (center.x > scene._x + cameraViewWidth() + marginX - g_camera.marginX)
				g_camera.targetX = center.x - (scene._x + cameraViewWidth() + marginX) + g_camera.offsetX;
		} else {
			g_camera.targetX = center.x - scene._x + marginX - g_camera.offsetX;
		}
	}
	if (g_camera.scrollY && isScrollYScene(scene)) {
		if (center.y >= scene._y + g_camera.marginY) {
			if (center.y > scene._y + cameraViewHeight() - g_camera.marginY)
				g_camera.targetY = center.y - (scene._y + cameraViewHeight()) + g_camera.offsetY;
		} else {
			g_camera.targetY = center.y - scene._y - g_camera.offsetY;
		}
	}
	limitScroll(scene);
}

// CFPController::TestScroll: at most 3 pixels towards the target, the camera stops at the ends of the scene
void testScroll(Scene &scene) {
	if (g_camera.targetX == 0.0f && g_camera.targetY == 0.0f)
		return;

	float dx = 0.0f;
	float dy = 0.0f;
	const float marginX = cameraMarginX(scene);
	if (g_camera.targetX > 0.0f) {
		if (scene._x + cameraViewWidth() + marginX == scene._dims.x)
			g_camera.targetX = 0;
		dx = g_camera.targetX;
		if (dx >= 3.0f) {
			dx = 3.0f;
			g_camera.targetX -= 3.0f;
		} else {
			g_camera.targetX = 0;
		}
	} else if (g_camera.targetX < 0.0f) {
		if (scene._x == marginX)
			g_camera.targetX = 0;
		dx = g_camera.targetX;
		if (dx <= -3.0f) {
			dx = -3.0f;
			g_camera.targetX += 3.0f;
		} else {
			g_camera.targetX = 0;
		}
	}

	if (g_camera.targetY > 0.0f) {
		if (scene._y + cameraViewHeight() == scene._dims.y)
			g_camera.targetY = 0;
		if (g_camera.targetY >= 3.0f) {
			dy = 3.0f;
			g_camera.targetY -= 3.0f;
		} else {
			g_camera.targetY = 0;
		}
	} else if (g_camera.targetY < 0.0f) {
		if (scene._y == 0)
			g_camera.targetY = 0;
		if (g_camera.targetY <= -3.0f) {
			dy = -3.0f;
			g_camera.targetY += 3.0f;
		} else {
			g_camera.targetY = 0;
		}
	}

	scene._x += static_cast<int>(dx);
	scene._y += static_cast<int>(dy);
}

} // End of anonymous namespace

// CFPController::OnShow, the camera part: a scene entered through an entrance starts at its top left corner, a scene wider than the game
// area at the widescreen margin (CRender +24, +28), so the whole screen is inside the scene
void sceneCamera_onShow(Scene &scene, int entranceId) {
	g_camera = Camera();
	if (entranceId) {
		scene._x = cameraMarginX(scene);
		scene._y = 0;
	}
	g_ngi->_sceneRect.moveTo(scene._x, scene._y);

	// CFPController::EnableArcadeButton(IsCheater): the "Arcade" button of scenes 4, 8 and 11 is only there for a cheater (there is no cheat mode here)
	if (PictureObject *button = scene.findPictureObjectById(PIC_SC8_ARCADENOW, 0))
		button->_flags &= ~4;
}

// CFPController::UpdateScroll: the camera follows the hero unless a scene controller took it over (no tutorial or dragging here)
void sceneCamera_updateScroll(Scene &scene) {
	if (g_camera.followHero)
		defaultScroll(scene);
}

// CFPController::OnUpdate, the camera part
void sceneCamera_update(Scene &scene, uint32 elapsed) {
	g_camera.elapsed += elapsed;
	const int oldX = scene._x;
	const int oldY = scene._y;
	while (g_camera.elapsed > 10) {
		g_camera.elapsed -= 10;
		// CFPController::UpdateScroll (virtual: CSc04Controller::UpdateScroll ...), then TestScroll
		if (scene._scrollHook)
			scene._scrollHook(scene);
		else
			sceneCamera_updateScroll(scene);
		testScroll(scene);
	}
	if (scene._x != oldX || scene._y != oldY) {
		debugC(2, kDebugSceneLogic, "camera %d -> %d (target %g, follow %d)", oldX, scene._x, g_camera.targetX, g_camera.followHero);
		g_ngi->_sceneRect.moveTo(scene._x, scene._y);
	}
}

// CFPController::OnMouseLKeyUp (a tap) of every scene of an XML project: an interaction of the object under the finger, else the hero
// walks to the point. The scene 1 queue and the upper pipe of scene 1 are the only scene specific parts.
bool sceneController_click(Common::Point pos) {
	Scene &scene = *g_ngi->_currentScene;
	AniObject *hero = g_ngi->_aniMan;
	if (!hero || hero->_messageQueueId || !scene._motionController)
		return false;
	for (const MessageQueue *queue : *g_ngi->_globalMessageQueueList)
		if (queue->_queueId == QU_SC1_ENTER && !queue->_isFinished)
			return false;
	if (scene._clickHook && scene._clickHook(pos))
		return true;
	pos += Common::Point(scene._x, scene._y);
	PictureObject *picture = scene.findPictureObjectAtPos(pos.x, pos.y);
	AniObject *actor = scene.findAniObjectAtPos(pos.x, pos.y);
	GameObject *target = picture;
	if (actor && (!picture || actor->_z < picture->_z))
		target = actor;
	debugC(2, kDebugSceneLogic, "sceneController_click: %d,%d picture %d (z %d) actor %d (z %d)", pos.x, pos.y, picture ? picture->_id : 0, picture ? picture->_z : 0,
		actor ? actor->_id : 0, actor ? actor->_z : 0);
	// CLift::OnButtonUp: the lift door and the areas GD_SC3_LIFT ... GD_SC38_LIFT open the panel of the lift buttons
	if (target && g_ngi->isAndroidFullPipe() && (target->_id == ANI_LIFT || (target->_id >= 23116 && target->_id <= 23125)) && g_ngi->lift_switchToBigView())
		return true;

	if (target) {
		uint32 upperPipe;
		if (g_ngi->_gameProject->_objectIds.findId("PIC_SC1_UTRUBA", upperPipe) && upperPipe == (uint16)target->_id)
			target = scene.findPictureObjectById(PIC_SC1_LADDER, 0);
		const int item = getGameLoaderInventory()->getCursorPictureId();
		if (target && canInteractAny(hero, target, item)) {
			if (target->_objtype == kObjTypePictureObject && g_ngi->getGameLoaderGameVar()->getSubVarAsInt("Scene1ExitsDisabled"))
				return false;
			return handleObjectInteraction(hero, target, item);
		}
	}
	// CFPController::TrySwipeMan (a tap): only while the hero is on the graph; when the point cannot be walked to, the nearest
	// point of the graph is tried
	MotionController *controller = scene._motionController.get();
	if (g_ngi->_gameVersion >= 201509 && !controller->checkPoint(hero->_x, hero->_y))
		return false;
	if (controller->startMove(hero, pos.x, pos.y, 0, 0))
		return true;
	if (g_ngi->_gameVersion < 201509)
		return false;
	const Common::Point nearest = controller->getNearestWalkPoint(pos.x, pos.y);
	if (nearest.x == -1 && nearest.y == -1)
		return false;
	return controller->startMove(hero, nearest.x, nearest.y, 0, 0) != nullptr;
}

// CFPController::OnRenderBottom
void renderSceneBottom(Scene &scene) {
	if (g_ngi->_tremble)
		g_ngi->_tremble->preRender();
}

// CFPController::OnRenderTop: the exit labels and the achievements (not implemented), black bars where the camera leaves the scene,
// then the tremble effect
void renderSceneTop(Scene &scene) {
	// CExitManager::OnRender draws the title of every exit that has one (CExit +64), none of the 2015 data sets it
	static bool warned = false;
	if (!warned) {
		warned = true;
		warning("STUB/untested: CAchievementsManager::OnRender (the achievement banner) is not drawn");
	}

	// two DrawQuad calls: [0, -scroll] and [sceneWidth - scroll, scroll], shifted by the margin
	Graphics::ManagedSurface &target = g_ngi->_backgroundSurface;
	const float scroll = scene._x;
	const int ofs = g_ngi->_wideOfs;
	if (scroll < 0.0f)
		target.fillRect(Common::Rect(ofs, 0, ofs + static_cast<int>(-scroll), target.h), 0);
	const int sceneWidth = scene._dims.x; // CScene::GetSceneDims
	if (static_cast<float>(sceneWidth - g_ngi->gameWidth()) < scroll)
		target.fillRect(Common::Rect(ofs + sceneWidth - static_cast<int>(scroll), 0, ofs + sceneWidth, target.h), 0);

	if (g_ngi->_tremble)
		g_ngi->_tremble->postRender();
}

} // End of namespace NGI
