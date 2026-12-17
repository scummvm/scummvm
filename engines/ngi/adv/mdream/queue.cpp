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
#include "ngi/adv/mdream/dispatch_if.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

// Command_ctor (40A240)
Command *newCommand(int parentId, int kind, int messageNum, int x, int y, int z, int wait, int clickX, int clickY, int invId) {
	Command *cmd = new Command(parentId, kind, messageNum, x, y, z, wait, clickX, clickY, invId);

	cmd->_excFlags = 2;

	return cmd;
}

// Command_copyCtor (40A2B0)
Command *copyCommand(const Command *src) {
	Command *cmd = new Command(src->_parentId, src->_cmd, src->_messageNum, src->_x, src->_y, src->_z, src->_wait, src->_sceneClickX, src->_sceneClickY, src->_invId);

	cmd->_excFlags = 0;

	return cmd;
}

// MessageQueue_ctor (40A640)
MessageQueue *newQueue(int dataId) {
	return new MessageQueue(dataId);
}

// MessageQueue_copyCtor (40A700): the commands are the ones of src, the copy frees none of them
MessageQueue *copyQueue(MessageQueue *src, int parId) {
	MessageQueue *queue = new MessageQueue(src->_id);

	queue->_sharesCommands = true;
	queue->_parId = parId ? parId : src->_parId;
	queue->_field_14 = src->_field_14;

	for (uint i = 0; i < src->getCount(); i++)
		queue->addCommandToEnd(src->getCommandByIndex(i));

	g_ngi->_globalMessageQueueList->addMessageQueue(queue);

	return queue;
}

// MessageQueue_ctorFromMessage (40A310)
MessageQueue *queueFromMessage(Message *held, int parId) {
	MessageQueue *queue = new MessageQueue(0);

	queue->_field_14 = held;
	queue->_parId = parId;

	g_ngi->_globalMessageQueueList->addMessageQueue(queue);

	return queue;
}

// MessageQueue_addCommand (40AA60): a command without a parent takes the one of its neighbour
void queueAddCommand(MessageQueue *queue, int pos, Command *cmd) {
	Command *neighbour = pos >= 0 ? queue->getCommandByIndex(pos) : nullptr;

	if (neighbour) {
		if (!cmd->_parentId)
			cmd->_parentId = neighbour->_parentId;

		queue->addCommand(pos, cmd);
		return;
	}

	if (!cmd->_parentId) {
		Command *last = queue->getCount() ? queue->getCommandByIndex(queue->getCount() - 1) : nullptr;

		if (last)
			cmd->_parentId = last->_parentId;
		else if (cmd->_cmd != kCmdQueue)
			return;
	}

	queue->addCommandToEnd(cmd);
}

// MessageQueue_setParentIdAll (40AAF0)
void queueSetParentIdAll(MessageQueue *queue, int parentId) {
	for (uint i = 0; i < queue->getCount(); i++)
		queue->getCommandByIndex(i)->_parentId = parentId;
}

// MessageQueue_getCommandByIndex (40AA30)
Command *queueCommand(MessageQueue *queue, int index) {
	return index >= 0 ? queue->getCommandByIndex(index) : nullptr;
}

// Scene_getQueueById (4104A0)
MessageQueue *sceneQueue(NGI::Scene *scene, int id) {
	return scene->findMessageQueue(id);
}

// Scene_getAniObjectById (410460)
AniObject *sceneAniObject(NGI::Scene *scene, int id) {
	return scene->findAniObjectByCopy(id);
}

// Queue_execCommand (401A20)
bool execQueueCommand(MessageQueue *queue, Command *cmd) {
	NGI::Scene *scene = g_ngi->_currentScene;
	AniObject *ani = rt()->findAniObject(cmd->_parentId);
	const int speed = g_ngi->_scrollSpeed;
	// the queue waits for the movement or the scroll, or goes on
	bool skipWait = false;

	switch (cmd->_cmd) {
	case kCmdStartMovement:
		if (ani)
			aniStartMovement(ani, cmd->_messageNum, queue->_listId);
		break;

	case kCmdSetAniQueue:
		if (ani)
			aniTrySetQueue(ani, cmd->_messageNum, queue->_listId);
		break;

	case kCmdSetSceneY:
		scene->_y = cmd->_messageNum - cmd->_messageNum % speed;
		break;

	case kCmdSetSceneX:
		scene->_x = cmd->_messageNum - cmd->_messageNum % speed;
		break;

	case kCmdShow:
		if (ani) {
			ani->_z = cmd->_z;
			ani->show2(cmd->_x, cmd->_y, cmd->_messageNum, 0);
		}
		break;

	case kCmdHide:
		if (ani)
			ani->hide();
		break;

	case kCmdScrollScene:
		if (!scene->_pictureObjects.empty()) {
			const int left = speed * (cmd->_x / speed);
			const int top = speed * (cmd->_y / speed);

			if (cmd->_messageNum) {
				scene->_x = left - g_ngi->_sceneRect.left;
				scene->_y = top - g_ngi->_sceneRect.top;

				if (!cmd->_wait)
					skipWait = true;
				else
					scene->_messageQueueId = queue->_listId;
			} else {
				static_cast<Scene *>(scene)->setView(left, top);
			}
		}
		break;

	case kCmdStartAnimEx:
		if (ani)
			aniStartAnimEx(ani, cmd->_messageNum, queue->_listId);
		break;

	case kCmdUnused9:
		if (ani)
			aniSetStepMotion(ani, cmd->_x, cmd->_y, cmd->_messageNum, cmd->_z);
		break;

	case kCmdMessage: {
		Message *msg = new Message(cmd->_parentId, cmd->_messageNum, cmd->_x, cmd->_y, cmd->_z, cmd->_wait, cmd->_sceneClickX, cmd->_sceneClickY, cmd->_invId);

		// the exe of 1999 drops a message that nobody handles
		if (dispatch(msg, false) || czechRules()) {
			delete msg;
		} else {
			// the message was not handled: a queue keeps it and goes on at once
			queueFromMessage(msg, queue->_listId)->next();
		}
		break;
	}

	case kCmdQueue: {
		MessageQueue *source = sceneQueue(scene, cmd->_messageNum);

		if (source) {
			MessageQueue *copy = copyQueue(source, queue->_listId);

			copy->_flag1 = cmd->_wait ? 0 : 1;
			copy->next();
		}
		break;
	}

	case kCmdMoveToStatic: {
		MessageQueue *moving = ani ? aniMoveToStatic(ani, cmd->_messageNum) : nullptr;

		if (moving) {
			if (!queueCommand(moving, 0) && cmd->_wait && moving->_id == 3333) {
				queue->update();
			} else {
				moving->_flag1 = 0;
				moving->_parId = queue->_listId;
			}
		}
		break;
	}

	default:
		return false;
	}

	if (cmd->_wait && !skipWait)
		return true;

	switch (cmd->_cmd) {
	case kCmdStartMovement:
	case kCmdSetAniQueue:
	case kCmdShow:
	case kCmdHide:
	case kCmdScrollScene:
	case kCmdStartAnimEx:
	case kCmdUnused9:
	case kCmdMessage:
		queue->update();
		break;

	case kCmdSetSceneY:
	case kCmdSetSceneX:
	case kCmdQueue:
	case kCmdMoveToStatic:
		queue->next();
		break;

	default:
		break;
	}

	return true;
}

} // End of namespace Mdream

} // End of namespace NGI
