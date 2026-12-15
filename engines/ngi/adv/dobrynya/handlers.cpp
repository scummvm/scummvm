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
#include "ngi/gameloader.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

enum {
	kCmdRemoveAllItems = 66,
	kMsgEntranceFlag = 50,
	kHiddenFlag = 0x80,
	kBusyFlag = 0x100,
	kPictureShownFlag = 4
};

bool isFree(AniObject *ani) {
	return ani->isIdle() && !(ani->_flags & kHiddenFlag) && !(ani->_flags & kBusyFlag);
}

// gameLoaderSetScene (43FC50): the third argument of GameLoader_setScene (442560) selects the
// queue of the entrance that a savegame starts (nIdFromSaveQue)
bool gameLoaderSetScene(int sceneId, int entranceId, int fromSave) {
	if (!g_ngi->_gameLoader)
		return false;

	return g_ngi->_gameLoader->setScene(sceneId, entranceId, fromSave != 0);
}

} // End of anonymous namespace

// global_messageHandler3 (43F3B0)
int global_messageHandler3(Command *cmd) {
	int started = 0;
	Scene *scene = g_ngi->_currentScene;

	if (cmd->_cmd == kCmdMessage) {
		switch (cmd->_messageNum) {
		case kMsgLButtonDown:
		case kMsgLButtonUp:
		case kMsgMouseMove:
		case 32:
		case kMsgKeyDown:
			if (g_ngi->_inputDisabled)
				cmd->_cmd = kCmdNone;
			break;
		default:
			break;
		}
	}

	switch (cmd->_cmd) {
	case kCmdMessage:
		switch (cmd->_messageNum) {
		case kMsgLButtonDown: {
			if (scene && scene->_dialogs && scene->_dialogs->isTalking(1))
				return started;

			InteractionController *interaction = g_ngi->_gameLoader->_interactionController;
			AniObject *hero = nullptr;
			VisibleObject *object = nullptr;
			VisibleObject *aniUnder = nullptr;
			VisibleObject *pictureUnder = nullptr;
			VisibleObject *gridUnder = nullptr;
			bool interact = false;

			if (interaction->_enabled && scene) {
				hero = scene->findAniObjectByCopy(g_ngi->_gameLoader->_heroId, -1);

				// the topmost of the objects under the pointer that take the interaction
				aniUnder = scene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

				if (aniUnder && canInteractAny(hero, aniUnder, cmd->_param))
					object = aniUnder;

				pictureUnder = scene->findPictureObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

				if (pictureUnder && canInteractAny(hero, pictureUnder, cmd->_param) && (!object || object->_z > pictureUnder->_z))
					object = pictureUnder;

				gridUnder = static_cast<Popovich::PopScene *>(scene)->findGridObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

				if (gridUnder && canInteractAny(hero, gridUnder, cmd->_param) && (!object || object->_z > gridUnder->_z))
					object = gridUnder;

				// an object under the pointer that is above the chosen one takes the click away
				interact = object && !((aniUnder && object->_z > aniUnder->_z) || (pictureUnder && object->_z > pictureUnder->_z)
						|| (gridUnder && object->_z > gridUnder->_z));
			}

			if (interact) {
				if (g_ngi->_msgObjectId2 == object->_id && g_ngi->_msgId == object->_copyId) {
					cmd->_cmd = kCmdNone;
				} else {
					handleObjectInteraction(hero, object, cmd->_param);
					started = 1;
				}
			} else {
				MctlCompound *compound = Popovich::getSc2MctlCompoundForCurrentScene();

				if (compound && compound->_isEnabled && cmd->_param <= 0) {
					started = Popovich::CursorController_adjustToBorderPoint(Popovich::inputController(g_ngi->_gameLoader.get()), cmd);

					const int x = cmd->_sceneClickX;
					const int y = cmd->_sceneClickY;

					if (g_ngi->_msgX == x && g_ngi->_msgY == y) {
						cmd->_cmd = kCmdNone;
					} else {
						AniObject *walker = scene->findAniObjectByCopy(g_ngi->_gameLoader->_heroId, -1);

						if (!walker || isFree(walker)) {
							started = startWalkTo(g_ngi->_gameLoader->_heroId, -1, x, y, 0);

							if (started) {
								Command *reset = new Command(g_ngi->_gameLoader->_heroId, kCmdMessage, kMsgResetDest, 0, 0, 0, 1, 0, 0, 0);

								reset->_x = x;
								reset->_excFlags |= 3;
								reset->_param = 1;
								reset->_y = y;
								reset->postMessage();
							}
						}
					}
				}
			}

			return started;
		}
		case kMsgEntranceFlag:
			// message 50 sets +376 of the GameLoader (_noEntranceQueue)
			if (g_ngi->_gameLoader)
				g_ngi->_gameLoader->_noEntranceQueue = 1;

			return 1;
		case kMsgPreloadScene:
			return Popovich::gameLoaderPreloadScene(cmd->_parentId, cmd->_param);
		case kMsgSetScene:
			return gameLoaderSetScene(cmd->_parentId, cmd->_param, cmd->_auxParam);
		case kMsgResetDest:
			if (scene && g_ngi->_msgObjectId2
					&& (!(cmd->_param & 4) || g_ngi->_msgObjectId2 != cmd->_z || g_ngi->_msgId != cmd->_invId)) {
				AniObject *ani = scene->findAniObjectByCopy(g_ngi->_msgObjectId2, g_ngi->_msgId);

				if (ani) {
					ani->_flags &= ~kHiddenFlag;
					ani->_flags &= 0xFEFF;
					ani->stopQueue();
				}
			}

			g_ngi->_msgX = 0;
			g_ngi->_msgY = 0;
			g_ngi->_msgObjectId2 = 0;
			g_ngi->_msgId = 0;

			if ((cmd->_param & 1) || (cmd->_param & 2)) {
				g_ngi->_msgX = cmd->_x;
				g_ngi->_msgY = cmd->_y;
			}

			if (cmd->_param & 4) {
				g_ngi->_msgObjectId2 = cmd->_z;
				g_ngi->_msgId = cmd->_invId;
			}

			return started;
		default:
			return started;
		}
	case kCmdStartWalkTo:
		return startWalkTo(cmd->_parentId, cmd->_param, cmd->_x, cmd->_y, cmd->_invId);
	case kCmdDoSomeAnimation:
		return doSomeAnimation(cmd->_parentId, cmd->_param, cmd->_invId);
	case kCmdDoSomeAnimation2:
		return doSomeAnimation2(cmd->_parentId, cmd->_param);
	case kCmdObjectInteraction:
		if (scene) {
			VisibleObject *object;

			if (!cmd->_z)
				object = scene->findPictureObjectById(cmd->_x, cmd->_y);
			else if (cmd->_z == 1)
				object = scene->findAniObjectByCopy(cmd->_x, cmd->_y);
			else
				object = static_cast<Popovich::PopScene *>(scene)->getGridObjectById(cmd->_x);

			if (object) {
				if (cmd->_z == 1 && scene->_dialogs)
					scene->_dialogs->stopTalk(object->_id);

				AniObject *subject = scene->findAniObjectByCopy(cmd->_parentId, cmd->_param);

				handleObjectInteraction(subject, object, cmd->_invId);

				return 1;
			}
		}

		return started;
	case kCmdAddInvItem:
		if (cmd->_auxParam) {
			AniObject *ani = scene ? scene->findAniObjectByCopy(cmd->_parentId, cmd->_param) : nullptr;

			if (ani) {
				getGameLoaderInventory()->addItem2(ani);
				started = 1;
				getGameLoaderInventory()->recalcItemPos();

				return started;
			}
		} else {
			started = 1;
			getGameLoaderInventory()->addItem(cmd->_parentId, 1);
		}

		getGameLoaderInventory()->recalcItemPos();

		return started;
	case kCmdRemoveInvItem:
		if (cmd->_auxParam) {
			if (cmd->_invId) {
				AniObject *hero = scene ? scene->findAniObjectByCopy(g_ngi->_gameLoader->_heroId, -1) : nullptr;

				if (hero) {
					getGameLoaderInventory()->removeItem2(scene, cmd->_parentId, hero->pivotX() + cmd->_x,
							hero->pivotY() + cmd->_y, hero->_z + cmd->_z);
				}
			} else {
				getGameLoaderInventory()->removeItem2(scene, cmd->_parentId, cmd->_x, cmd->_y, cmd->_z);
			}
		} else {
			getGameLoaderInventory()->removeItem(cmd->_parentId, 1);
		}

		getGameLoaderInventory()->recalcItemPos();

		return 1;
	case kCmdSetCursor:
		g_ngi->setCursor(cmd->_param);
		return started;
	case kCmdDisableInput:
		setInputDisabled(1);
		return started;
	case kCmdEnableInput:
		setInputDisabled(0);
		return started;
	case kCmdUser:
		if (cmd->_objtype == kObjTypeObjstateCommand) {
			ObjstateCommand *state = static_cast<ObjstateCommand *>(cmd);

			started = 1;

			if (cmd->_param == 1) {
				Popovich::logicVar_set(state->_objCommandName.c_str(), state->_value);
			} else if (cmd->_param == 5) {
				Popovich::logicVar_inc(state->_objCommandName.c_str());
				state->_value++;
			} else if (cmd->_param == 6) {
				Popovich::logicVar_dec(state->_objCommandName.c_str());
			} else {
				Popovich::logicVar_set(state->_objCommandName.c_str(), state->_value);
			}
		}

		return started;
	case kCmdRemoveAllItems:
		getGameLoaderInventory()->removeAllItems();
		getGameLoaderInventory()->recalcItemPos();

		return 1;
	default:
		return started;
	}
}

// global_messageHandler4, kind 1 (start movement): the movement -1 asks for a random one of the ani
void messageHandler4_pickRandomMovement(Command *cmd) {
	if (cmd->_messageNum == -1)
		cmd->_messageNum = behavior_pickRandomMoveForAni(static_cast<uint16>(cmd->_parentId));
}

// global_messageHandler4, kind 6 (hide) without an animation: the picture loses the shown flag
bool messageHandler4_hidePicture(Command *cmd) {
	PictureObject *picture = g_ngi->_currentScene->findPictureObjectById(static_cast<uint16>(cmd->_parentId), 0);

	if (!picture)
		return false;

	picture->_flags &= ~kPictureShownFlag;

	return true;
}

// global_messageHandler4, kinds 5 and 27 (show) without an animation: the picture is shown
bool messageHandler4_showPicture(Command *cmd) {
	PictureObject *picture = g_ngi->_currentScene->findPictureObjectById(static_cast<uint16>(cmd->_parentId), 0);

	if (!picture)
		return false;

	if (cmd->_z != -1)
		picture->_z = cmd->_z;

	picture->_flags |= kPictureShownFlag;
	picture->setPos(cmd->_x, cmd->_y);

	return true;
}

// global_messageHandler4_postQueueHead (43A9E0), kind 23: a queue command gets the queue first
bool messageHandler4_postQueueHead(Command *cmd) {
	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(cmd->_parentId, cmd->_param);

	if (!ani)
		return false;

	MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(ani->_messageQueueId);

	if (!queue)
		return false;

	Command *head = queue->getCommandByIndex(0);

	if (!head)
		return false;

	if (head->_cmd == kCmdQueue) {
		head->_excFlags |= 1;
		head->_parId = queue->_listId;
	}

	queue->removeCommand(0, false);
	head->postMessage();

	return true;
}

} // End of namespace Dobrynya

} // End of namespace NGI
