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

#ifndef NGI_FULLPIPE_CONTROLLERHELPERS_H
#define NGI_FULLPIPE_CONTROLLERHELPERS_H

namespace NGI {

class AniObject;
class Command;
class GuiElement;
class Interact;
class MessageQueue;
class Scene;

namespace Fullpipe {


/** Helpers shared by the CScNNController ports: queue and mouse commands, STUB placeholders */

// queue commands (excFlags 2 = run by the queue)
Command *messageCommand(const char *name, int wait = 0, int excFlags = 2, const char *param = nullptr);
Command *movementCommand(int aniId, int movementId, int copyId = 0, bool mirror = false);
Command *movementCommand(const AniObject *ani, int movementId);
Command *pauseCommand(int delay);
Command *hideCommand(int objectId, int copyId);
Command *queueCommand(int queueId, const char *name, const char *interrupt);
/** MOVE_TO_STATIC of the copy of the object */
Command *moveToStaticCommand(int aniId, int copyId, int staticId);
/** SETSC with the scene and the entrance (the ids of the project) */
Command *setSceneCommand(int sceneId, int entranceId, const char *scene, const char *entrance);

/** The state of the object is the named one (CStateManager::GetState == string) */
bool isState(const char *object, const char *state);
/** CSoundManager::IsPlayed */
bool isSoundPlayed(int soundId);
void attenuateSound(int soundId, float volume, float pan);
/** FindQueue + CMessageQueue::CMessageQueue(CMessageQueue *): the copy of the queue of the scene */
MessageQueue *copyQueue(Scene *scene, int queueId);

/** CFPController::HideAction (1490B0): stops and hides the copies from copyId on */
void hideAction(Scene *scene, int objectId, int copyId);
/** CFPController::CreateMouseCommand (148FB4): the user command MOUSE (not handled yet) */
Command *createMouseCommand(Scene *scene, float x, float y, int objectId);
/** the object id in the game project (Android obj.h differs from constants.h, e.g. ST_LBN_*) */
int projectId(const char *name);

/** CGame::DoSetScene: the scene that SetScene asked for is entered now, not at the frame end */
void doSetScene();
/** CRender::DrawQuad: a black quad over the whole screen, the wide margins too */
void dimScreen(float opacity);

/** CGuiManager::GetElement (1469C6) of the scene; null when missing (crash guard, D1601) */
GuiElement *sceneGuiElement(Scene *scene, const char *id);

/** CBehaviorController::EnableSound (F3696) of the behavior controller of the current scene */
void enableSound(int soundId, bool enable);

// placeholders of subsystems that are not ported
void warnOnce(const char *what);
void setSaving(bool allowed); // CBaseSettings::SetSaving
void unlockCatalogItem(const char *item); // CCatalogManager::UnlockItem
Interact *findInteractionUnderCursor(); // CInteractionController (106D94)
void runInteractionWithMouse(const char *name, float x, float y); // CFPController (14D5E0)
void setInteractionWeight(const char *name, int weight); // CInteractionController::SetVes (106DC8)
int interactionCommandNum(const char *name); // CInteractionController::FindInteraction(name)

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_CONTROLLERHELPERS_H
