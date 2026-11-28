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
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/taskmanager.h"
#include "ngi/tremble.h"

namespace NGI {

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

// CFPController::ExecCmdScroll
static void execScroll(Scene *scene, Command *cmd) {
	if (scene->_pictureObjects.empty())
		return;

	float x = floatArg(cmd, "x", 0.0f);
	float y = floatArg(cmd, "y", 0.0f);
	const Dims sceneSize = scene->_dims;
	const int viewWidth = g_ngi->_backgroundSurface.w;
	const int viewHeight = g_ngi->_backgroundSurface.h;

	// Same order as the original; its render offsets (CRender 24 and 28, not identified yet) are taken as 0
	if (viewWidth < sceneSize.x) {
		if (x < 0.0f)
			x = 0.0f;
		if (y < 0.0f)
			y = 0.0f;
		if (x > sceneSize.x - viewWidth)
			x = sceneSize.x - viewWidth;
		if (y > sceneSize.y - viewHeight)
			y = sceneSize.y - viewHeight;
	}

	// With scroll=1 the original scrolls smoothly (CFPController::UpdateScroll); the camera jumps here
	scene->_x = (int)x;
	scene->_y = (int)y;
	if (scene == g_ngi->_currentScene)
		g_ngi->_sceneRect.moveTo((int)x, (int)y);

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

	Graphics::ManagedSurface &target = g_ngi->_backgroundSurface;
	const float scroll = scene._x;
	if (scroll < 0.0f)
		target.fillRect(Common::Rect(0, 0, MIN<int>(-scroll, target.w), target.h), 0);
	const int sceneWidth = scene._dims.x; // CScene::GetSceneDims
	if (static_cast<float>(sceneWidth - target.w) < scroll)
		target.fillRect(Common::Rect(sceneWidth - static_cast<int>(scroll), 0, target.w, target.h), 0);

	if (g_ngi->_tremble)
		g_ngi->_tremble->postRender();
}

} // End of namespace NGI
