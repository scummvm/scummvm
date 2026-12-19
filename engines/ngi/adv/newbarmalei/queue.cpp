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
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

// the moves of the queue of the sound animation
static const int kSoundQueueId = 0xF115;

// the length of a sound in ms, -1 without such a sound
int Game::soundDurationMs(int soundId) {
	warning("STUB/untested: the length of the sound %d (the sound lists are not there)", soundId);

	return -1;
}

// heroGroup_fadeOut (47DE40)
void Game::heroGroupFadeOut(int groupId) {
	warning("STUB/untested: the sounds of the group %d fade out", groupId);
}

// heroGroup_setFlag (47E170)
void Game::heroGroupSetFlag(int groupId, bool flag) {
	warning("STUB/untested: the flag of the group %d is %d", groupId, flag);
}

// ExCommand_handle (47C840)
bool Game::handleCommand(Command *cmd, MessageQueue *queue) {
	const int id = cmd->_parentId & 0xFFFF;
	AniObject *ani = _scene ? _scene->aniById(id, cmd->_param) : nullptr;
	const int step = g_ngi->_scrollSpeed;
	const int queueId = queue->_listId;

	switch (cmd->_cmd) {
	case 1:
		if (ani)
			Ani::startAnim(ani, cmd->_messageNum, queueId);
		break;

	case 2:
		if (ani)
			Ani::trySetMessageQueue(ani, cmd->_messageNum, queueId);
		break;

	case 3:
		if (_scene)
			_scene->_y = cmd->_messageNum - cmd->_messageNum % step;
		break;

	case 4:
		if (_scene)
			_scene->_x = cmd->_messageNum - cmd->_messageNum % step;
		break;

	case 5:
		if (ani) {
			ani->_z = cmd->_z;

			if (!Ani::setStaticsAt(ani, cmd->_x, cmd->_y, cmd->_messageNum, queueId))
				queue->update();
		}
		break;

	case 6:
		if (ani)
			Ani::hide(ani);
		break;

	case 7:
		if (_scene && !_scene->_pictureObjects.empty()) {
			Common::Rect &view = g_ngi->_sceneRect;
			const int x = step * (cmd->_x / step);
			const int y = step * (cmd->_y / step);

			if (cmd->_messageNum) {
				_scene->_x = x - view.left;
				_scene->_y = y - view.top;

				if (cmd->_wait)
					_scene->_messageQueueId = queueId;
				else
					queue->update();

				return true;
			}

			view.translate(x - view.left, y - view.top);
			_scene->_x = 0;
			_scene->_y = 0;
			_scene->clampView();
		}
		break;

	case 8:
		if (ani)
			Ani::startAnimEx(ani, cmd->_messageNum, queueId);
		break;

	case 9:
		if (ani)
			Ani::setStepMove(ani, cmd->_x, cmd->_y, cmd->_messageNum, cmd->_z);
		break;

	case 10:
		if (ani) {
			ani->_z = cmd->_z;
			Ani::startMovementAt(ani, cmd->_x, cmd->_y, cmd->_messageNum, queueId);
		}
		break;

	case 11:
		if (ani)
			startSoundAnimation(cmd, queue, ani);
		break;

	case 12: {
		PictureObject *picture = _scene ? _scene->pictureById(id, 0) : nullptr;

		if (picture) {
			picture->_z = cmd->_z;
			picture->setPos(cmd->_x, cmd->_y);
		}
		break;
	}

	case 17: {
		Message *message = new Message(id, cmd->_messageNum, cmd->_x, cmd->_y, cmd->_z, cmd->_wait,
			cmd->_sceneClickX, cmd->_sceneClickY, cmd->_invId);

		message->_param = cmd->_param;
		post(message);
		break;
	}

	case 18: {
		MessageQueue *source = _scene ? _scene->queueById(cmd->_messageNum) : nullptr;

		if (!source) {
			warning("Newbarmalei::Game::handleCommand: the queue %d is not in the scene", cmd->_messageNum);
			break;
		}

		MessageQueue *copy = new MessageQueue(source, queueId, 0);

		copy->_flag1 = cmd->_wait == 0;
		copy->next();
		break;
	}

	case 19:
		if (ani) {
			MessageQueue *walk = Ani::moveToStaticOrIdle(ani, static_cast<uint16>(cmd->_messageNum));
			const bool busy = walk->getCommandByIndex(0) != nullptr;

			if (!busy && cmd->_wait && walk->_id == 3333 && !(ani->_flags & 1)) {
				delete walk;
				queue->update();
			} else if (walk->_id != 3333 || busy || (ani->_flags & 1)) {
				walk->_parId = queueId;
				walk->_flag1 = cmd->_wait == 0;
			} else {
				delete walk;
			}
		}
		break;

	default:
		return false;
	}

	if (!cmd->_wait)
		queue->update();

	return true;
}

// the part of ExCommand_handle (47C840) that plays an animation as long as a sound
void Game::startSoundAnimation(Command *cmd, MessageQueue *queue, AniObject *ani) {
	const int id = cmd->_parentId & 0xFFFF;
	int count = 1;
	const int duration = soundDurationMs(cmd->_z);
	Movement *movement = ani->getMovement(cmd->_messageNum);

	if (duration >= 0 && movement && movement->calcDuration() > 0) {
		const double ratio = static_cast<double>(duration) / static_cast<double>(movement->calcDuration());

		count = static_cast<int>(ratio + (ratio < 0.0 ? -0.5 : 0.5));
	}

	count /= ani->_initialCounter + 1;

	if (count < 1)
		count = 1;

	heroGroupFadeOut(id);
	post(new Message(0, cmd->_z, 0, 0, 0, 1, 0, 0, 0));

	MessageQueue *sounds = new MessageQueue(kSoundQueueId);

	for (int i = 0; i < count; i++) {
		Command *start = new Command(id, 1, cmd->_messageNum, 0, 0, 0, 1, 0, 0, 0);

		start->_param = cmd->_param;
		sounds->addCommandToEnd(start);
	}

	Command *end = new Command(id, 17, 17608, 0, 0, 0, 1, 0, 0, 0);

	end->_wait = 0;
	sounds->addCommandToEnd(end);
	sounds->_parId = queue->_listId;
	sounds->_flag1 = cmd->_wait == 0;
	g_ngi->_globalMessageQueueList->addMessageQueue(sounds);
	sounds->next();
	heroGroupSetFlag(id, true);
}

}

}
