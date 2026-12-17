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

#include "common/hashmap.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/guimanager.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/sound.h"
#include "ngi/statics.h"
#include "ngi/adv/fullpipe/mobile/catalog.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/fpcontroller.h"
#include "ngi/adv/fullpipe/mobile/settings.h"

namespace NGI {

namespace Fullpipe {

// CCommand(CmdMsg, wait) with the parameters "msg" and "param"
Command *messageCommand(const char *name, int wait, int excFlags, const char *param) {
	Command *command = new Command(kCmdMessage, wait != 0);
	command->setParamString("msg", name);
	if (param)
		command->setParamString("param", param);
	command->_excFlags |= excFlags;
	return command;
}

Command *movementCommand(int aniId, int movementId, int copyId, bool mirror) {
	Command *command = new Command(aniId, kCmdStartMovement, movementId, 0, 0, 0, 1, 0, 0, 0);
	command->_param = copyId;
	command->_mirror = mirror;
	command->setMovementParams(aniId, movementId, copyId, false, mirror, false, -1, -1);
	command->_excFlags |= 2;
	return command;
}

Command *movementCommand(const AniObject *ani, int movementId) {
	return movementCommand(ani->_id, movementId, ani->_copyId);
}

Command *pauseCommand(int delay) {
	Command *command = new Command(0, kCmdPause, delay, 0, 0, 0, 1, 0, 0, 0);
	command->setParamInt("delay", delay);
	command->_excFlags |= 2;
	return command;
}

Command *hideCommand(int objectId, int copyId) {
	Command *command = new Command(objectId, kCmdHide, 0, 0, 0, 0, 0, 0, 0, 0);
	command->_param = copyId;
	command->setHideParams(objectId, copyId);
	command->_excFlags |= 2;
	return command;
}

Command *queueCommand(int queueId, const char *name, const char *interrupt) {
	Command *command = new Command(0, kCmdQueue, queueId, 0, 0, 0, 1, 0, 0, 0);
	command->_args["id"] = name;
	if (interrupt)
		command->_args["interupt"] = interrupt;
	command->_excFlags |= 2;
	return command;
}

Command *moveToStaticCommand(int aniId, int copyId, int staticId) {
	ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	Command *command = new Command(0, kCmdUser, 0, 0, 0, 0, 1, 0, 0, 0);
	command->_messageName = "MOVE_TO_STATIC";
	command->setParamString("type", "MOVE_TO_STATIC");
	command->setParamString("ani", ids.findName(aniId));
	command->setParamInt("copy", copyId);
	command->setParamString("static", ids.findName(staticId));
	command->_excFlags |= 2;
	return command;
}

Command *setSceneCommand(int sceneId, int entranceId, const char *scene, const char *entrance) {
	Command *command = new Command(sceneId, kCmdSetScene, entranceId, 0, 0, 0, 0, 0, 0, 0);
	command->_args["scene"] = scene;
	command->_args["entr"] = entrance;
	command->_excFlags = 2;
	return command;
}

bool isState(const char *object, const char *state) {
	return g_ngi->getState(object) == state;
}

bool isSoundPlayed(int soundId) {
	const Sound *sound = g_ngi->findSound(soundId);
	return sound && sound->isPlaying();
}

// CSoundManager::GetSound and CSound::Attenuate (124D40)
void attenuateSound(int soundId, float volume, float pan) {
	Sound *sound = g_ngi->findSound(soundId);
	if (sound)
		sound->attenuate(volume, pan);
}

MessageQueue *copyQueue(Scene *scene, int queueId) {
	MessageQueue *queue = scene->findMessageQueue(queueId);
	if (!queue)
		return nullptr;
	MessageQueue *copy = new MessageQueue(queue, 0, 0);
	copy->_scene = scene;
	return copy;
}

// CFPController::HideAction (1490B0): the visible bit is _objectFlags 1 and _flags 4 (D85)
void hideAction(Scene *scene, int objectId, int copyId) {
	AniObject *ani;
	do {
		ani = scene->findAniObjectById(objectId, copyId);
		if (ani) {
			ani->stopMovement();
			ani->_objectFlags &= ~1;
			ani->_flags &= ~4;
		}
		copyId++;
	} while (ani);
}

// CFPController::CreateMouseCommand (148FB4)
Command *createMouseCommand(Scene *scene, float x, float y, int objectId) {
	Command *command = new Command(kCmdUser);
	command->setParamString("type", "MOUSE");
	command->setParamInt("key", 100);
	command->setParamInt("obj", objectId);
	command->setParamFloat("x", x - scene->_x);
	command->setParamFloat("y", y - scene->_y);
	command->setParamFloat("scroll_x", static_cast<float>(scene->_x));
	command->setParamFloat("scroll_y", static_cast<float>(scene->_y));
	return command;
}

int projectId(const char *name) {
	uint32 id = 0;
	if (!g_ngi->_gameProject->_objectIds.findId(name, id))
		warning("projectId: unknown object '%s'", name);
	return (int)id;
}

void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

void doSetScene() {
	GameLoader *loader = g_ngi->_gameLoader.get();
	if (!loader->_preloadSceneId)
		return;
	if (!loader->setScene(loader->_preloadSceneId, loader->_preloadEntranceId)) {
		warning("doSetScene: could not enter the scene %d", loader->_preloadSceneId);
		loader->_preloadSceneId = loader->_preloadEntranceId = 0;
	}
}

void dimScreen(float opacity) {
	// drawAlphaRectangle takes the brightness that is left: the opposite of the opacity
	const Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;
	g_ngi->drawAlphaRectangle(0, 0, screen.w, screen.h, (int)(255.0f * (1.0f - opacity) + 0.5f));
}

// CBaseSettings::SetSaving (ED21E)
void setSaving(bool allowed) {
	g_ngi->settings().setSaving(allowed);
}

// CCatalogManager::UnlockItem
void unlockCatalogItem(const char *item) {
	g_ngi->_catalogManager->unlockItem(item);
}

// CGuiManager::GetElement (1469C6)
GuiElement *sceneGuiElement(Scene *scene, const char *id) {
	return scene && scene->_guiManager ? scene->_guiManager->getElement(id) : nullptr;
}

// CBehaviorController::EnableSound (F3696) of the scene of the caller: the current scene
void enableSound(int soundId, bool enable) {
	Scene *scene = g_ngi->getCurrentScene();
	if (scene && scene->_behaviorController)
		scene->_behaviorController->enableSound(soundId, enable);
}

Interact *findInteractionUnderCursor() {
	return getGameLoaderInteractionController()->findInteractionUnderCursor();
}

// CFPController::RunInteractionWithMouse of the controller of the scene of the interaction
void runInteractionWithMouse(const char *name, float x, float y) {
	Interact *interact = getGameLoaderInteractionController()->findInteractionByName(name);
	Scene *scene = interact ? g_ngi->findScene(interact->_sceneId) : nullptr;
	if (scene)
		sceneController(*scene).runInteractionWithMouse(name, x, y);
}

void setInteractionWeight(const char *name, int weight) {
	getGameLoaderInteractionController()->setVes(name, 0, 0, weight);
}

int interactionCommandNum(const char *name) {
	Interact *interact = getGameLoaderInteractionController()->findInteractionByName(name);
	return interact && interact->_messageQueue ? interact->_messageQueue->getCurCommandNum() : -1;
}

} // End of namespace Fullpipe

} // End of namespace NGI
