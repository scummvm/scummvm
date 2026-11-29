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
class Interact;
class Scene;

/** Helpers shared by the CScNNController ports: queue and mouse commands, STUB placeholders */

// queue commands (excFlags 2 = run by the queue)
Command *messageCommand(const char *name, int wait = 0, int excFlags = 2, const char *param = nullptr);
Command *movementCommand(int aniId, int movementId, int copyId = 0, bool mirror = false);
Command *movementCommand(const AniObject *ani, int movementId);
Command *pauseCommand(int delay);
Command *hideCommand(int objectId, int copyId);
Command *queueCommand(int queueId, const char *name, const char *interrupt);

/** CFPController::HideAction (1490B0): stops and hides the copies from copyId on */
void hideAction(Scene *scene, int objectId, int copyId);
/** CFPController::CreateMouseCommand (148FB4): the user command MOUSE (not handled yet) */
Command *createMouseCommand(Scene *scene, float x, float y, int objectId);
/** the object id in the game project (Android obj.h differs from constants.h, e.g. ST_LBN_*) */
int projectId(const char *name);

// placeholders of subsystems that are not ported
void warnOnce(const char *what);
void setSaving(bool allowed); // CBaseSettings::SetSaving
void showHint(); // CHintManager::ShowHint
void hideHint(); // CHintManager::HideHint
void setHideHintCondition(); // CHintManager::SetHideCondition
void enableSound(int soundId, bool enable); // CBehaviorController::EnableSound
void blockActivatingCounter(); // CAchievementsManager::BlockActivatingCounter
void addActivatingCounter(); // CAchievementsManager::AddActivatingCounter
Interact *findInteractionUnderCursor(); // CInteractionController (106D94)
void runInteractionWithMouse(const char *name, float x, float y); // CFPController (14D5E0)
void setInteractionWeight(const char *name, int weight); // CInteractionController::SetVes (106DC8)
int interactionCommandNum(const char *name); // CInteractionController::FindInteraction(name)

} // End of namespace NGI

#endif // NGI_FULLPIPE_CONTROLLERHELPERS_H
