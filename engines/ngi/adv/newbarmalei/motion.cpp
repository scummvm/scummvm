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
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/ngi32.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

namespace Ani {

namespace {

// the loops of the original that wait for a walk to end give up after this many turns
const int kWaitLimit = 10000;

// the offset of the first point of the phase (the words at +84, +88)
Common::Point anchor(const Phase *phase) {
	return phase ? Common::Point(phase->_someX, phase->_someY) : Common::Point();
}

Common::Point currentAnchor(Movement *movement) {
	return anchor(movement->getPhase(movement->_curFrame));
}

void send(Message *message) {
	Game *game = activeGame();

	if (game)
		game->post(message);
	else
		delete message;
}

// the message of the object about its movement (1011 start, 1012 stop)
void sendMovementMessage(AniObject *ani, int kind, int movementId) {
	Message *message = new Message(ani->_id, kind, 0, 0, movementId, 1, 0, 0, 0);

	message->_param = ani->_copyId;
	send(message);
}

// AniObject_makeRunQueue (4752F0)
MessageQueue *makeRunQueue(AniObject *ani, int staticsId) {
	warning("STUB/untested: the queue of the walk of object %d to the statics %d is not made", ani->_id, staticsId);

	return nullptr;
}

// the movement runs to its last frame and stands where the run ends
void runToEnd(Movement *movement, int x) {
	movement->setLast();
	movement->setPos(x, movement->pivotY());
}

// the object follows the movement that has run to its end
void followMovement(AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (!movement)
		return;

	runToEnd(movement, movement->pivotX());
	ani->setPos(movement->pivotX(), movement->pivotY());
}

// the picture of the object as it shows now (turned over when reversed) and where its corner is
bool objectPicture(AniObject *ani, Dib16 &dib, Common::Array<byte> &turned, Common::Point &corner) {
	Movement *movement = ani->currMovement();
	Statics *statics = ani->currStatics();
	Texture *texture = nullptr;
	bool reversed = false;
	Common::Point anchorPoint;
	Common::Point pivot(ani->pivotX(), ani->pivotY());

	if (movement) {
		Phase *phase = movement->getPhase(movement->_curFrame);

		texture = phase ? phase->getTexture() : nullptr;
		reversed = movement->_currMovement != nullptr;
		anchorPoint = anchor(phase);
		pivot = Common::Point(movement->pivotX(), movement->pivotY());
	} else if (statics) {
		texture = statics->getTexture();
		reversed = static_cast<uint16>(statics->_id) & 0x4000;
		anchorPoint = statics->getSomeXY();
	}

	// crash guard: an object without a picture does not meet any
	if (!texture || !makeDib(texture->getPixelData(), dib))
		return false;

	if (reversed) {
		ngiReverseDib(dib, dib._size, turned);
		dib._data = turned.data();
		dib._size = turned.size();
	}

	corner = Common::Point(pivot.x - anchorPoint.x, pivot.y - anchorPoint.y);

	return true;
}

bool hasCommands(MessageQueue *queue) {
	return queue && queue->getCommandByIndex(0);
}

}

// updateGlobalMessageQueue (4733E0)
void updateQueue(int queueId, int aniId) {
	MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(queueId);

	if (queue)
		queue->update();
}

// AniObject_deleteQueue (473FE0)
void deleteQueue(AniObject *ani) {
	GlobalMessageQueueList *list = g_ngi->_globalMessageQueueList.get();

	while (ani->_messageQueueId) {
		if (list->getMessageQueueById(ani->_messageQueueId))
			list->deleteQueueById(static_cast<uint16>(ani->_messageQueueId));
		else
			ani->_messageQueueId = 0;
	}
}

// AniObject_reset (476FE0)
void reset(AniObject *ani) {
	ani->_flags = 0;
	deleteQueue(ani);
	ani->setCurMovement(nullptr);
	ani->setCurStatics(nullptr);
	ani->_animExFlag = 0;
	ani->_counter = 0;
	ani->_stepLimitX = 0;
	ani->_stepLimitY = 0;
	ani->_stepX = 0;
	ani->_stepY = 0;
}

// AniObject_startAnim (473470)
bool startAnim(AniObject *ani, int movementId, int queueId) {
	Movement *movement = ani->_messageQueueId ? nullptr : ani->getMovement(movementId);

	if (!movement) {
		updateQueue(queueId, ani->_id);
		return false;
	}

	if (movement == ani->currMovement()) {
		ani->_flags |= 1;
		ani->_messageQueueId = queueId;
		return true;
	}

	int x = ani->pivotX();
	int y = ani->pivotY();
	Movement *current = ani->currMovement();

	if (current) {
		const Common::Point point = currentAnchor(current);

		x -= point.x;
		y -= point.y;
	} else if (Statics *statics = ani->currStatics()) {
		const Common::Point point = statics->getSomeXY();

		x -= point.x;
		y -= point.y;
	}

	ani->setCurMovement(movement);

	if (ani->_flags & 0x40)
		movement->setLast();
	else
		movement->gotoFirstFrame();

	if (!(ani->_flags & 0x40) && movement->_prevStatic == ani->currStatics()) {
		x += movement->_prevStepX;
		y += movement->_prevStepY;
	}

	Phase *phase = movement->getPhase(movement->_curFrame);
	const Common::Point point = anchor(phase);

	ani->setPos(point.x + x, point.y + y);

	if (movement->_nextStatic && (movement->_nextStatic->_id & 0x4000))
		ani->_flags |= 8;
	else
		ani->_flags &= ~8;

	ani->_flags |= 1;
	ani->_messageQueueId = queueId;

	if (phase)
		phase->_countdown = phase->_delay;

	ani->_counter = ani->_initialCounter;
	sendMovementMessage(ani, 1011, movementId);

	return true;
}

// AniObject_startAnimEx (473760)
bool startAnimEx(AniObject *ani, int movementId, int queueId) {
	const bool result = startAnim(ani, movementId, queueId);

	if (result)
		ani->_animExFlag = 1;

	return result;
}

// AniObject_setStepMove (473790)
void setStepMove(AniObject *ani, int limitX, int limitY, int stepX, int stepY) {
	ani->_stepLimitX = limitX;
	ani->_stepLimitY = limitY;
	ani->_stepX = stepX;
	ani->_stepY = stepY;
}

// AniObject_stopAnim (4737C0)
void stopAnim(AniObject *ani) {
	if (!(ani->_flags & 1))
		return;

	const int queueId = static_cast<uint16>(ani->_messageQueueId);
	const int animEx = ani->_animExFlag;
	int movementId = 0;
	Movement *movement = ani->currMovement();

	ani->_flags ^= 1;

	if (movement) {
		ani->setPos(movement->pivotX(), movement->pivotY());

		// the movement that was played backwards ends at its first frame
		if ((ani->_flags & 0x40) && !movement->_curFrame) {
			ani->setCurStatics(movement->_prevStatic);

			Statics *statics = ani->currStatics();
			const Common::Point point = currentAnchor(movement);
			int x = ani->pivotX() - point.x - movement->_prevStepX;
			int y = ani->pivotY() - point.y - movement->_prevStepY;

			if (statics) {
				const Common::Point anchorPoint = statics->getSomeXY();

				if (movement->_currMovement)
					x = x - anchorPoint.x + statics->getDimensions().x;
				else
					x += anchorPoint.x;

				y += anchorPoint.y;
			}

			ani->setPivotX(x);
			ani->setPivotY(y);
		} else {
			ani->setCurStatics(movement->_nextStatic);
		}

		Statics *statics = ani->currStatics();

		if (statics) {
			const Common::Point anchorPoint = statics->getSomeXY();

			statics->_x = ani->pivotX() - anchorPoint.x;
			statics->_y = ani->pivotY() - anchorPoint.y;
		}

		movementId = movement->_id;
		ani->setCurMovement(nullptr);
		sendMovementMessage(ani, 1012, movementId);
	}

	if (animEx) {
		const int oldQueue = static_cast<uint16>(ani->_messageQueueId);

		ani->_messageQueueId = 0;

		if (startAnim(ani, movementId, oldQueue))
			ani->_animExFlag = 1;
	} else if (ani->_messageQueueId == queueId) {
		ani->_messageQueueId = 0;

		if (ani->_queueReleaseMode == 1)
			updateQueue(queueId, ani->_id);
	}
}

// AniObject_stopAnimPlain (473AC0)
void stopAnimPlain(AniObject *ani) {
	ani->_animExFlag = 0;
	stopAnim(ani);
}

// AniObject_setStaticsAt (4730B0)
bool setStaticsAt(AniObject *ani, int x, int y, int movementId, int queueId) {
	if (movementId == -1) {
		ani->_flags |= 4;
		return true;
	}

	if (ani->_messageQueueId)
		return false;

	Movement *movement = ani->getMovement(movementId);

	if (!movement || !movement->_prevStatic)
		return false;

	ani->setPos(x, y);

	Statics *statics = movement->_prevStatic;
	const Common::Point point = statics->getSomeXY();

	ani->setCurStatics(statics);
	statics->_x = x - point.x;
	statics->_y = y - point.y;
	statics->_countdown = statics->_delay;
	ani->_flags |= 4;
	ani->setPivotX(x);
	ani->setPivotY(y);
	ani->setCurMovement(nullptr);

	if (movement->_currMovement)
		ani->_flags |= 8;
	else
		ani->_flags &= ~8;

	ani->_flags &= ~1;
	ani->_messageQueueId = queueId;

	return true;
}

// AniObject_startMovementAt (4731D0)
bool startMovementAt(AniObject *ani, int x, int y, int movementId, int queueId) {
	if (movementId == -1) {
		ani->_flags |= 4;
		return true;
	}

	if (ani->_messageQueueId)
		return false;

	ani->_messageQueueId = queueId;

	Movement *movement = ani->getMovement(movementId);

	if (!movement)
		return false;

	ani->setCurMovement(movement);
	ani->setCurStatics(movement->_prevStatic);

	movement->setLast();
	movement->setPos(x, y);
	movement->gotoFirstFrame();

	const Common::Point point = currentAnchor(movement);
	Statics *statics = ani->currStatics();

	if (statics) {
		statics->_x = movement->pivotX() - movement->_prevStepX - point.x;
		statics->_y = movement->pivotY() - movement->_prevStepY - point.y;

		const Common::Point anchorPoint = statics->getSomeXY();

		ani->setPivotX(statics->_x + anchorPoint.x);
		ani->setPivotY(statics->_y + anchorPoint.y);
	}

	ani->_flags |= 4;

	if (movement->_currMovement)
		ani->_flags |= 8;
	else
		ani->_flags &= ~8;

	ani->_flags &= ~1;
	ani->_flags |= 0x20;

	return true;
}

// AniObject_hide (473360)
void hide(AniObject *ani) {
	if (!ani->_messageQueueId)
		ani->_flags &= ~4;
}

// AniObject_setDraw2 (473380)
void setReflection(AniObject *ani, bool state) {
	if (state)
		ani->_flags |= 0x10;
	else
		ani->_flags &= ~0x10;
}

// AniObject_setFlags40 (4733B0)
void setFlags40(AniObject *ani, bool state) {
	if (state)
		ani->_flags |= 0x40;
	else
		ani->_flags &= ~0x40;
}

// AniObject_enableStaticsPhases (472FD0): the statics of the movement goes in front of its phases
void enableStaticsPhases(AniObject *ani) {
	for (uint i = 0; i < ani->_movements.size(); i++) {
		Movement *movement = ani->_movements[i];

		if (!movement->_updateFlag1) {
			if (!movement->_currMovement) {
				movement->_phases.insert_at(0, movement->_prevStatic);

				if (!movement->_framePosOffsets.empty())
					movement->_framePosOffsets.insert_at(0, movement->_framePosOffsets[0]);
			}

			movement->_curFrame++;
		}

		movement->_updateFlag1 = 1;
	}
}

// AniObject_disableStaticsPhases (473040): the first phase of the flagged movements goes
void disableStaticsPhases(AniObject *ani) {
	for (uint i = 0; i < ani->_movements.size(); i++) {
		Movement *movement = ani->_movements[i];

		if (movement->_updateFlag1)
			movement->removeFirstPhase();
	}
}

// AniObject_pixelOverlap (474BE0)
bool pixelOverlap(AniObject *ani, AniObject *other) {
	if (!(ani->_flags & 4) || !(other->_flags & 4))
		return false;

	Dib16 dib;
	Dib16 otherDib;
	Common::Array<byte> turned;
	Common::Array<byte> otherTurned;
	Common::Point corner;
	Common::Point otherCorner;

	if (!objectPicture(ani, dib, turned, corner) || !objectPicture(other, otherDib, otherTurned, otherCorner))
		return false;

	return dibOverlap(dib, otherDib, corner.x, corner.y, otherCorner.x, otherCorner.y, nullptr);
}

// AniObject_getMirrorMovementId (4752A0)
int mirrorMovementId(AniObject *ani, int movementId) {
	const uint16 id = movementId;

	for (uint i = 0; i < ani->_movements.size(); i++) {
		Movement *movement = ani->_movements[i];
		Movement *mirror = movement->_currMovement;

		if (!mirror)
			continue;

		if (static_cast<uint16>(movement->_id) == id)
			return static_cast<uint16>(mirror->_id);

		if (static_cast<uint16>(mirror->_id) == id)
			return static_cast<uint16>(movement->_id);
	}

	return 0;
}

// AniObject_getMovementIdByEndStatics (4770A0)
int movementIdByEndStatics(AniObject *ani, int staticsId) {
	for (uint i = 0; i < ani->_movements.size(); i++) {
		Movement *movement = ani->_movements[i];

		if (movement->_nextStatic && static_cast<uint16>(movement->_nextStatic->_id) == static_cast<uint16>(staticsId))
			return static_cast<uint16>(movement->_id);
	}

	return 0;
}

// AniObject_getMovementIdByStartStatics (4770E0)
int movementIdByStartStatics(AniObject *ani, int staticsId) {
	for (uint i = 0; i < ani->_movements.size(); i++) {
		Movement *movement = ani->_movements[i];

		if (movement->_prevStatic && static_cast<uint16>(movement->_prevStatic->_id) == static_cast<uint16>(staticsId))
			return static_cast<uint16>(movement->_id);
	}

	return 0;
}

// AniObject_gotoMovementEnd (474920)
void gotoMovementEnd(AniObject *ani) {
	followMovement(ani);
}

// AniObject_trySetMessageQueue (4749C0)
bool trySetMessageQueue(AniObject *ani, int messageNum, int queueId) {
	if (ani->_messageQueueId || !messageNum) {
		updateQueue(queueId, ani->_id);
		return false;
	}

	ani->_flags |= 2;
	ani->_messageNum = messageNum;
	ani->_messageQueueId = queueId;

	return true;
}

// AniObject_queueMessageQueue (474020)
void queueMessageQueue(AniObject *ani, MessageQueue *queue) {
	const int oldQueue = ani->_messageQueueId;

	deleteQueue(ani);

	ani->_messageQueueId = oldQueue;
	ani->_messageNum = 0;

	if (ani->_flags & 2) {
		ani->_messageQueueId = 0;
		ani->_flags ^= 2;
	}

	if (!queue) {
		ani->_messageQueueId = 0;
		return;
	}

	ani->_animExFlag = 0;

	if (ani->_messageQueueId)
		ani->_messageQueueId = queue->_listId;
	else
		queue->next();
}

// AniObject_moveToStatic (473AD0)
MessageQueue *moveToStatic(AniObject *ani, int staticsId) {
	ani->_animExFlag = 0;

	if (ani->_flags & 1) {
		Movement *movement = ani->currMovement();

		if (movement)
			ani->setCurStatics((ani->_flags & 0x40) ? movement->_prevStatic : movement->_nextStatic);
	}

	Statics *statics = ani->currStatics();
	MessageQueue *queue = nullptr;

	if (!statics || static_cast<uint16>(statics->_id) != static_cast<uint16>(staticsId))
		queue = makeRunQueue(ani, staticsId);

	if (!queue)
		return nullptr;

	deleteQueue(ani);
	g_ngi->_globalMessageQueueList->addMessageQueue(queue);

	if (ani->_flags & 1) {
		ani->_messageQueueId = queue->_listId;
		return queue;
	}

	if (queue->getCount()) {
		ani->_flags &= ~2;
		ani->_messageQueueId = 0;
		queue->next();
	}

	return queue;
}

// AniObject_moveToStaticOrIdle (473BB0)
MessageQueue *moveToStaticOrIdle(AniObject *ani, int staticsId) {
	MessageQueue *queue = moveToStatic(ani, staticsId);

	if (!queue) {
		queue = new MessageQueue(0xD05);

		g_ngi->_globalMessageQueueList->addMessageQueue(queue);

		if (ani->_flags & 1)
			ani->_messageQueueId = queue->_listId;
	}

	return queue;
}

// AniObject_moveToStaticWait (473E20)
void moveToStaticWait(AniObject *ani, int staticsId) {
	deleteQueue(ani);

	MessageQueue *queue = moveToStaticOrIdle(ani, staticsId);

	if (!hasCommands(queue)) {
		delete queue;
		ani->_messageQueueId = 0;
	}

	for (int turns = 0; (ani->_flags & 1) && turns < kWaitLimit; turns++)
		update(ani);
}

// AniObject_setStatic (473C40)
void setStatic(AniObject *ani, int staticsId) {
	ani->_animExFlag = 0;
	deleteQueue(ani);

	if (ani->_flags & 1) {
		followMovement(ani);
		update(ani);
	}

	for (int turns = 0; turns < kWaitLimit; turns++) {
		Statics *statics = ani->currStatics();

		if (statics && static_cast<uint16>(statics->_id) == static_cast<uint16>(staticsId))
			break;

		followMovement(ani);
		moveToStatic(ani, staticsId);
		update(ani);
	}

	ani->_flags &= ~1;
	deleteQueue(ani);
	ani->setCurMovement(nullptr);
	ani->_messageQueueId = 0;
}

// sub_473EB0
MessageQueue *startMovementQueue(AniObject *ani, int movementId) {
	Movement *movement = ani->getMovement(movementId);

	if (!movement || !movement->_prevStatic)
		return nullptr;

	MessageQueue *queue = moveToStatic(ani, movement->_prevStatic->_id);

	if (!queue) {
		queue = new MessageQueue(0xD05);

		g_ngi->_globalMessageQueueList->addMessageQueue(queue);

		if (ani->_flags & 1)
			ani->_messageQueueId = queue->_listId;
	}

	Command *command = new Command(ani->_id, 1, movementId, 0, 0, 0, 1, 0, 0, 0);

	command->_param = ani->_copyId;
	queue->addCommandToEnd(command);

	if (queue->getCount() == 1 && !(ani->_flags & 1))
		queue->next();

	return queue;
}

// Hero_isWalkMovement (436820)
bool isWalk(AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (!movement) {
		Statics *statics = ani->currStatics();

		return statics && (static_cast<uint16>(statics->_id) == 113 || static_cast<uint16>(statics->_id) == 138);
	}

	const uint16 id = movement->_id;

	if (id <= 0x7A)
		return id == 122 || id == 112;

	if (id > 0x187) {
		switch (id) {
		case 0x194:
		case 0x196:
		case 0x197:
		case 0x199:
		case 0x1B7:
		case 0x1B8:
			return true;

		default:
			return false;
		}
	}

	return id >= 0x185 || (id >= 0x8C && id <= 0x8D);
}

// Hero_isWalkMovementNoTurn (436910)
bool isWalkNoTurn(AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (!isWalk(ani))
		return false;

	if (movement) {
		const uint16 id = movement->_id;

		if (id == 140 || (id > 0x184 && id <= 0x187))
			return false;
	}

	return true;
}

// AniObject_getCurrDimensions (474A00)
Common::Point currentSize(AniObject *ani) {
	Texture *texture = nullptr;
	Movement *movement = ani->currMovement();

	if (movement) {
		Phase *phase = movement->getPhase(movement->_curFrame);

		texture = phase ? phase->getTexture() : nullptr;
	} else if (ani->currStatics()) {
		texture = ani->currStatics()->getTexture();
	}

	return texture ? texture->getDimensions() : Common::Point(0, 0);
}

// MessageQueue_setObjectCopyForId (46E0B0)
void setQueueObject(MessageQueue *queue, int id, int copy) {
	for (uint i = 0; i < queue->getCount(); i++) {
		Command *command = queue->getCommandByIndex(i);

		command->_parentId = id;
		command->_param = copy;
	}
}

// AniObject_update (4740B0)
void update(AniObject *ani) {
	if (ani->_flags & 2) {
		ani->_messageNum--;

		if (!ani->_messageNum) {
			const int queueId = ani->_messageQueueId;

			ani->_messageQueueId = 0;
			ani->_flags ^= 2;
			updateQueue(queueId, ani->_id);
		}

		return;
	}

	Movement *movement = ani->currMovement();

	if (!movement) {
		Statics *statics = ani->currStatics();

		if (!statics || !ani->_messageQueueId)
			return;

		if (statics->_countdown) {
			statics->_countdown--;
			return;
		}

		const int queueId = ani->_messageQueueId;

		ani->_messageQueueId = 0;
		updateQueue(queueId, ani->_id);
		return;
	}

	if (!(ani->_flags & 1)) {
		if (ani->_flags & 0x20) {
			ani->_flags ^= 0x20;
			ani->_flags |= 1;
			movement->gotoFirstFrame();

			const Common::Point point = currentAnchor(movement);
			const Common::Point statics = ani->currStatics() ? ani->currStatics()->getSomeXY() : Common::Point();

			movement->setPos(movement->_prevStepX + point.x + ani->pivotX() - statics.x,
				movement->_prevStepY + point.y + ani->pivotY() - statics.y);
		}

		return;
	}

	if (ani->_counter) {
		ani->_counter--;
		return;
	}

	// the message of the phase comes when it has just started (the word at +80)
	Phase *current = movement->getPhase(movement->_curFrame);

	if (current && current->_delay == current->_countdown && current->_messageNum) {
		Message *message = new Message(ani->_id, current->_messageNum, 0, 0, 0, 1, 0, 0, 0);

		message->_param = ani->_copyId;
		send(message);
		movement = ani->currMovement();
	}

	if (!movement)
		return;

	// the second message of the phase (the word at +76)
	current = movement->getPhase(movement->_curFrame);

	if (current && current->_delay == current->_countdown && current->_secondMessage) {
		Message *message = new Message(ani->_id, current->_secondMessage, 0, 0, 0, 1, 0, 0, 0);

		message->_param = ani->_copyId;
		send(message);
		movement = ani->currMovement();
	}

	if (!movement)
		return;

	if (movement->setNext(ani->_callback1, ani->_callback2)) {
		ani->setPos(movement->pivotX(), movement->pivotY());
		ani->_counter = ani->_initialCounter;
	} else {
		stopAnim(ani);
	}

	if (!ani->_stepX && !ani->_stepY)
		return;

	movement = ani->currMovement();

	if (!movement || (movement->_flipFlag && !ani->_stepY))
		return;

	ani->setPos(movement->pivotX(), movement->pivotY());

	const int x = ani->pivotX();
	const Phase *phase = movement->getPhase(movement->_curFrame);
	const int y = ani->pivotY() - (phase ? phase->_someY : 0) + (phase ? phase->getDimensions().y : 0);
	const int stepX = ani->_stepX;
	const int stepY = ani->_stepY;
	const int remainX = ani->_stepLimitX - x;
	const int remainY = ani->_stepLimitY - y;
	const bool moveX = stepX && (stepX <= 0 || remainX >= stepX) && (stepX >= 0 || remainX <= stepX);
	const bool moveY = stepY && (stepY <= 0 || remainY >= stepY) && (stepY >= 0 || remainY <= stepY);

	if (!ani->_stepLimitX || !ani->_stepLimitY || moveX || moveY) {
		if (ani->_flags & 1)
			ani->setPos(stepX + ani->pivotX(), stepY + ani->pivotY());

		return;
	}

	ani->_stepX = 0;
	ani->_stepLimitX = 0;
	ani->_stepY = 0;
	ani->_stepLimitY = 0;

	if (ani->_queueReleaseMode == 2) {
		const int queueId = ani->_messageQueueId;

		ani->_messageQueueId = 0;
		updateQueue(queueId, ani->_id);
	}
}

// AniObject_addStatics (472C00): the picture stays, the name of its file is not made again
void addStatics(AniObject *ani, Statics *statics) {
	ani->_staticsList.push_back(statics);
}

// sub_472D30
void removeStatics(AniObject *ani, Statics *statics) {
	for (uint i = 0; i < ani->_staticsList.size(); i++) {
		if (ani->_staticsList[i] == statics) {
			ani->_staticsList.remove_at(i);

			return;
		}
	}
}

// AniObject_addMovement (472B60): dword_4E1A98 stays -1, nothing calls its setter
void addMovement(AniObject *ani, Movement *movement) {
	Common::Array<Movement *> &list = ani->_movements;

	if (list.empty() || movement->_currMovement) {
		list.push_back(movement);

		return;
	}

	// after the last plain movement; the reversed ones that end the list stay behind it
	int index = list.size() - 1;

	while (index >= 0 && list[index]->_currMovement)
		index--;

	list.insert_at(index + 1, movement);
}

// AniObject_removeMovement (472C90)
void removeMovement(AniObject *ani, Movement *movement) {
	Common::Array<Movement *> &list = ani->_movements;
	uint index = 0;

	while (index < list.size() && list[index] != movement)
		index++;

	if (index == list.size())
		return;

	if (!movement->_currMovement) {
		const uint16 id = static_cast<uint16>(movement->_id);
		int counterpart = 0;

		for (uint i = 0; i < list.size(); i++) {
			Movement *item = list[i];

			if (!item->_currMovement)
				continue;

			if (static_cast<uint16>(item->_id) == id) {
				counterpart = static_cast<uint16>(item->_currMovement->_id);
				break;
			}

			if (static_cast<uint16>(item->_currMovement->_id) == id) {
				counterpart = static_cast<uint16>(item->_id);
				break;
			}
		}

		if (counterpart) {
			Movement *other = nullptr;

			for (uint i = 0; i < list.size() && !other; i++) {
				if (static_cast<uint16>(list[i]->_id) == counterpart)
					other = list[i];
			}

			if (other && other != movement)
				removeMovement(ani, other);
		}
	}

	for (index = 0; index < list.size(); index++) {
		if (list[index] == movement) {
			list.remove_at(index);

			return;
		}
	}
}

// Movement_getOriginOffset (472010)
Common::Point originOffset(Movement *movement, bool keepFrame, bool toStart) {
	const float x = movement->_x;
	const float y = movement->_y;
	const int frame = movement->_curFrame;

	movement->setPos(0, 0);

	if (!keepFrame) {
		movement->_curFrame = 0;

		// the original takes the phase of the frame each time, the port keeps a pointer to it
		if (Phase *phase = movement->getPhase(0))
			movement->_curPhase = phase;
	}

	const Common::Point first = currentAnchor(movement);

	movement->setPos(first.x, first.y);

	if (toStart) {
		while (movement->gotoPrevFrame())
			;

		while (movement->_curFrame)
			movement->gotoPrevFrame();
	} else {
		while (movement->setNext(nullptr, nullptr))
			;
	}

	const Common::Point last = currentAnchor(movement);
	const Common::Point result(movement->pivotX() - last.x, movement->pivotY() - last.y);

	movement->_curFrame = frame;
	movement->_curPhase = movement->getPhase(frame);
	movement->_x = x;
	movement->_y = y;

	return result;
}

// AniObject_getQueueDisplacement (476E40)
Common::Point queueDisplacement(AniObject *ani, MessageQueue *queue) {
	Common::Point sum;
	Movement *previous = nullptr;

	for (uint i = 0; i < queue->getCount(); i++) {
		Command *command = queue->getCommandByIndex(i);

		if (command->_cmd != 1 || static_cast<uint16>(command->_parentId) != static_cast<uint16>(ani->_id))
			continue;

		Movement *movement = ani->getMovement(static_cast<uint16>(command->_messageNum));
		Movement *before = previous;

		previous = movement;

		if (!movement)
			continue;

		const Common::Point offset = originOffset(movement, false, false);

		sum.x += offset.x;
		sum.y += offset.y;

		if (before && movement->_prevStatic == before->_nextStatic) {
			sum.x += movement->_prevStepX;
			sum.y += movement->_prevStepY;
		}
	}

	return sum;
}

// AniObject_getChainOffset (476F10)
Common::Point chainOffset(AniObject *ani, MessageQueue *first, MessageQueue *second) {
	if (!first || !second || !first->getCount() || !second->getCount())
		return Common::Point();

	Command *last = first->getCommandByIndex(first->getCount() - 1);
	Command *head = second->getCommandByIndex(0);
	const uint16 id = static_cast<uint16>(ani->_id);

	if (last->_cmd != 1 && head->_cmd != 1 && static_cast<uint16>(last->_parentId) != id && static_cast<uint16>(head->_parentId) != id)
		return Common::Point();

	Movement *before = ani->getMovement(static_cast<uint16>(last->_messageNum));
	Movement *after = ani->getMovement(static_cast<uint16>(head->_messageNum));

	if (before && after && before->_nextStatic == after->_prevStatic)
		return Common::Point(after->_prevStepX, after->_prevStepY);

	return Common::Point();
}

}

}

}
