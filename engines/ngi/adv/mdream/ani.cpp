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
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

namespace {

// the queue goes on (the queue of the object, or none)
void updateQueueById(int queueId) {
	MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(queueId);

	if (queue)
		queue->update();
}

void postMessage(int parentId, int kind, int z) {
	dispatch(new Message(parentId, kind, 0, 0, z, 1, 0, 0, 0), true);
}

// AniObject_gotoMovementEnd (4140C0): to the last frame, the x of the movement stays
void runToLastFrame(Movement *mov) {
	const int x = mov->_x;
	const uint count = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();
	const uint last = count - 1;

	// a movement without phases has no last frame
	if (!count)
		return;

	while (static_cast<uint>(mov->_curFrame) != last)
		mov->setNext(nullptr, nullptr);

	mov->_x = x;
}

} // End of namespace

// motion_reachedX (4020F0)
bool motionReachedX(int x, int unusedY, int targetX, int unusedTargetY, int step) {
	return ABS(step / 2) + 1 > ABS(x - targetX);
}

// AniObject_startMovement (413280)
bool aniStartMovement(AniObject *ani, int movementId, int queueId) {
	Movement *mov = ani->_messageQueueId ? nullptr : ani->getMovement(movementId);

	// a queue runs already or the movement is not there: the queue of the command goes on
	if (!mov) {
		updateQueueById(queueId);
		return false;
	}

	Movement *current = ani->currMovement();

	if (mov == current && !current->_curFrame) {
		ani->_flags |= 1;
		ani->_messageQueueId = queueId;
		return true;
	}

	int x = ani->pivotX();
	int y = ani->pivotY();

	if (current) {
		const Common::Point point = current->getCurrDynamicPhaseXY();

		x -= point.x;
		y -= point.y;
	} else if (ani->currStatics()) {
		const Common::Point point = ani->currStatics()->getSomeXY();

		x -= point.x;
		y -= point.y;
	}

	ani->setCurMovement(mov);
	mov->gotoFirstFrame();

	if (mov->_prevStatic == ani->currStatics()) {
		x += mov->_prevStepX;
		y += mov->_prevStepY;
	}

	const Common::Point point = mov->getCurrDynamicPhaseXY();

	ani->setPos(x + point.x, y + point.y);

	if (mov->_flipFlag)
		ani->_flags ^= 8;

	ani->_flags |= 1;
	ani->_messageQueueId = queueId;

	postMessage(ani->_id, 1011, movementId);

	return true;
}

// AniObject_startAnimEx (413640)
bool aniStartAnimEx(AniObject *ani, int movementId, int queueId) {
	const bool result = aniStartMovement(ani, movementId, queueId);

	if (result)
		ani->_animExFlag = 1;

	return result;
}

// AniObject_setStepMotion (413670)
void aniSetStepMotion(AniObject *ani, int limitX, int limitY, int stepX, int stepY) {
	ani->_stepLimitX = limitX;
	ani->_stepLimitY = limitY;
	ani->_stepX = stepX;
	ani->_stepY = stepY;
}

// AniObject_stopMovement (4136B0)
void aniStopMovement(AniObject *ani) {
	if (!(ani->_flags & 1))
		return;

	ani->_flags ^= 1;

	Movement *mov = ani->currMovement();

	if (mov) {
		ani->setPos(mov->pivotX(), mov->pivotY());
		ani->setCurStatics(mov->_nextStatic);

		postMessage(ani->_id, 1012, mov->_id);
	}

	if (ani->_animExFlag) {
		const int queueId = ani->_messageQueueId;

		ani->_messageQueueId = 0;

		// the movement can be gone when the message was handled
		if (ani->currMovement() && aniStartMovement(ani, ani->currMovement()->_id, queueId))
			ani->_animExFlag = 1;
	} else {
		const int queueId = ani->_messageQueueId;

		ani->_messageQueueId = 0;

		if (ani->_queueReleaseMode == 1)
			updateQueueById(queueId);
	}
}

// AniObject_stopMovementClearAnimEx (413810)
void aniStopMovementClearAnimEx(AniObject *ani) {
	ani->_animExFlag = 0;
	aniStopMovement(ani);
}

// AniObject_moveToStatic (413820)
MessageQueue *aniMoveToStatic(AniObject *ani, int staticsId) {
	if ((ani->_flags & 1) && ani->currMovement())
		ani->setCurStatics(ani->currMovement()->_nextStatic);

	// the statics of the object is tested as the original does, without a statics there is no queue
	if (!ani->currStatics())
		return nullptr;

	MessageQueue *queue;

	if (ani->currStatics()->_id == staticsId)
		queue = newQueue(3333);
	else
		queue = aniGetLinkedMovements(ani, 0, 0, 0, 0, staticsId);

	if (queue) {
		g_ngi->_globalMessageQueueList->deleteQueueById(ani->_messageQueueId);
		g_ngi->_globalMessageQueueList->addMessageQueue(queue);

		if (ani->_flags & 1)
			ani->_messageQueueId = queue->_listId;
		else if (queue->getCount())
			queue->next();
	}

	return queue;
}

// AniObject_moveToStaticChain (413910)
void aniMoveToStaticChain(AniObject *ani, int staticsId) {
	if (ani->_flags & 1) {
		Movement *mov = ani->currMovement();

		if (mov) {
			runToLastFrame(mov);
			ani->setCurStatics(mov->_nextStatic);
		}
	}

	while (ani->currStatics() && ani->currStatics()->_id != staticsId) {
		if (ani->currMovement())
			runToLastFrame(ani->currMovement());

		// the chain does not end when there is no way to the statics
		if (!aniMoveToStatic(ani, staticsId))
			break;

		aniUpdate(ani);
	}
}

// AniObject_setMessageQueue (413A40)
void aniSetQueue(AniObject *ani, MessageQueue *queue) {
	g_ngi->_globalMessageQueueList->deleteQueueById(ani->_messageQueueId);
	ani->_messageNum = 0;

	if (ani->_flags & 2) {
		ani->_messageQueueId = 0;
		ani->_flags ^= 2;
	}

	if (queue) {
		if (ani->_messageQueueId)
			ani->_messageQueueId = queue->_listId;
		else
			queue->next();
	} else {
		ani->_messageQueueId = 0;
	}
}

// AniObject_trySetMessageQueue (414140)
bool aniTrySetQueue(AniObject *ani, int frames, int queueId) {
	if (ani->_messageQueueId || !frames) {
		updateQueueById(queueId);
		return false;
	}

	ani->_flags |= 2;
	ani->_messageNum = frames;
	ani->_messageQueueId = queueId;

	return true;
}

// AniObject_update (413AA0)
void aniUpdate(AniObject *ani) {
	if (ani->_flags & 2) {
		ani->_messageNum--;

		if (!ani->_messageNum) {
			const int queueId = ani->_messageQueueId;

			ani->_flags ^= 2;
			ani->_messageQueueId = 0;
			updateQueueById(queueId);
		}

		return;
	}

	Movement *mov = ani->currMovement();

	if (!mov)
		return;

	if (ani->_flags & 1) {
		int counter = ani->_counter;

		if (counter) {
			counter--;
		} else {
			const Phase *phase = mov->getPhase(mov->_curFrame);

			if (phase && phase->_messageNum) {
				postMessage(ani->_id, phase->_messageNum, 0);

				if (!ani->currMovement())
					return;
			}

			mov = ani->currMovement();

			if (mov->setNext(nullptr, nullptr)) {
				ani->setPos(mov->pivotX(), mov->pivotY());
				counter = ani->_initialCounter;
			} else {
				aniStopMovement(ani);
				counter = ani->_initialCounter;
			}
		}

		ani->_counter = counter;
	}

	if (!ani->_stepX && !ani->_stepY)
		return;

	mov = ani->currMovement();

	if (!mov)
		return;

	ani->setPos(mov->pivotX(), mov->pivotY());

	const Common::Point offset = mov->getCurrDynamicPhaseXY();
	const Phase *phase = mov->getPhase(mov->_curFrame);
	const int x = mov->pivotX();
	const int y = mov->pivotY() - offset.y + (phase ? phase->getDimensions().y : 0);
	const int stepX = ani->_stepX;
	const int stepY = ani->_stepY;
	const int remainX = ani->_stepLimitX - x;
	const int remainY = ani->_stepLimitY - y;
	const bool moveX = stepX && (stepX <= 0 || remainX >= stepX) && (stepX >= 0 || remainX <= stepX);
	const bool moveY = stepY && (stepY <= 0 || remainY >= stepY) && (stepY >= 0 || remainY <= stepY);

	if (moveX || moveY) {
		if (ani->_flags & 1)
			ani->setPos(ani->pivotX() + stepX, ani->pivotY() + stepY);
	} else {
		ani->_stepX = 0;
		ani->_stepY = 0;
		ani->_stepLimitX = 0;
		ani->_stepLimitY = 0;

		if (ani->_queueReleaseMode == 2) {
			const int queueId = ani->_messageQueueId;

			ani->_messageQueueId = 0;
			updateQueueById(queueId);
		}
	}
}

// AniObject_gotoMovementEnd (4140C0)
void aniGotoMovementEnd(AniObject *ani) {
	if (ani->currMovement())
		runToLastFrame(ani->currMovement());
}

// AniObject_reset (4159B0)
void aniReset(AniObject *ani) {
	ani->_flags = 0;
	ani->_messageQueueId = 0;
	ani->setCurMovement(nullptr);
	ani->setCurStatics(nullptr);
}

// AniObject_setFlags10 (413260)
void aniSetFlags10(AniObject *ani, bool state) {
	if (state)
		ani->_flags |= 0x10;
	else
		ani->_flags &= ~0x10;
}

// AniObject_getMirrorMovementId (4149F0)
int aniGetMirrorMovementId(AniObject *ani, int movementId) {
	for (uint i = 0; i < ani->_movements.size(); i++) {
		const Movement *mov = ani->_movements[i];

		if (!mov->_currMovement)
			continue;

		if (mov->_id == movementId)
			return mov->_currMovement->_id;

		if (mov->_currMovement->_id == movementId)
			return mov->_id;
	}

	return 0;
}

// AniObject_getQueueMoveOffset (415780)
Common::Point aniGetQueueMoveOffset(AniObject *ani, MessageQueue *queue) {
	int totalX = 0;
	int totalY = 0;
	Movement *previous = nullptr;
	Movement *mov = nullptr;

	for (uint i = 0; i < queue->getCount(); i++) {
		Command *cmd = queue->getCommandByIndex(i);

		previous = mov;

		if (cmd->_cmd != kCmdStartMovement || cmd->_parentId != ani->_id)
			continue;

		mov = ani->getMovement(cmd->_messageNum);

		if (!mov)
			continue;

		// the movement runs to its end from the origin, the position and the frame come back
		const float savedX = mov->_x;
		const float savedY = mov->_y;
		const int savedFrame = mov->_curFrame;

		mov->_x = 0;
		mov->_y = 0;
		mov->_curFrame = 0;
		mov->updateCurrDynamicPhase();

		while (mov->setNext(nullptr, nullptr)) {
		}

		const int dx = static_cast<int>(mov->_x);
		const int dy = static_cast<int>(mov->_y);

		mov->_x = savedX;
		mov->_y = savedY;
		mov->_curFrame = savedFrame;
		mov->updateCurrDynamicPhase();

		totalX += dx;
		totalY += dy;

		if (previous && mov->_prevStatic == previous->_nextStatic) {
			totalX += mov->_prevStepX;
			totalY += mov->_prevStepY;
		}
	}

	return Common::Point(totalX, totalY);
}

// AniObject_getStepBetween (4158C0)
Common::Point aniGetStepBetween(AniObject *ani, MessageQueue *first, MessageQueue *second) {
	if (!first || !first->getCount() || !second || !second->getCount())
		return Common::Point(0, 0);

	const Command *last = first->getCommandByIndex(first->getCount() - 1);
	const Command *head = second->getCommandByIndex(0);

	if (last->_cmd != kCmdStartMovement && head->_cmd != kCmdStartMovement && last->_parentId != ani->_id && head->_parentId != ani->_id)
		return Common::Point(0, 0);

	const Movement *from = ani->getMovement(last->_messageNum);
	const Movement *to = ani->getMovement(head->_messageNum);

	// the original reads both without a test
	if (from && to && to->_prevStatic == from->_nextStatic)
		return Common::Point(to->_prevStepX, to->_prevStepY);

	return Common::Point(0, 0);
}

namespace {

uint16 staticsIdOf(const Statics *statics) {
	return statics ? statics->_id : 0xFFFF;
}

} // End of namespace

// AniObject_getLinkedMovements (414A50): a search over the movements, forward from the statics
// of the object (i = 1) and backward from the statics that is wanted (i = 0)
MessageQueue *aniGetLinkedMovements(AniObject *ani, int x, int y, int movementId1, int movementId2, int staticsId) {
	int posX = ani->pivotX();
	int posY = ani->pivotY();
	MessageQueue *queues[2] = { nullptr, nullptr };
	uint16 goals[2] = { 0, 0 };
	uint16 curStatics = 0xFFFF;

	if ((ani->_flags & 1) && ani->currMovement())
		curStatics = staticsIdOf(ani->currMovement()->_nextStatic);
	else
		curStatics = staticsIdOf(ani->currStatics());

	const uint count = ani->_movements.size();
	Common::Array<Movement *> &movements = ani->_movements;

	Common::Array<uint16> goalOf(count);
	Common::Array<int> depth(count);
	Common::Array<int> parent(count);
	Common::Array<uint16> path(count + 2);

	if (!movementId1 && !movementId2) {
		movementId1 = 0;

		for (uint k = 0; k < count; k++) {
			if (staticsIdOf(movements[k]->_prevStatic) == staticsId) {
				movementId1 = movements[k]->_id;
				break;
			}
		}
	}

	for (int i = 1; i >= 0; i--) {
		if (!movementId2 && !i)
			continue;

		uint16 start = 0;

		for (uint k = 0; k < count; k++) {
			const bool match = i ? staticsIdOf(movements[k]->_nextStatic) == curStatics : staticsIdOf(movements[k]->_prevStatic) == staticsId;

			if (match) {
				start = movements[k]->_id;
				break;
			}
		}

		int root = -1;

		for (uint k = 0; k < count; k++) {
			if (movements[k]->_id == start)
				root = k;
		}

		// the original goes on with an undefined start
		if (root < 0)
			continue;

		for (uint k = 0; k < count; k++) {
			goalOf[k] = 0;
			depth[k] = -1;
			parent[k] = -1;
		}

		depth[root] = 0;

		int level = 0;
		int added;
		bool found = false;

		do {
			if (found)
				break;

			added = 0;

			for (uint node = 0; node < count; node++) {
				if (depth[node] != level)
					continue;

				for (uint k = 0; k < count; k++) {
					const Movement *cand = movements[k];

					if (!cand->_link || parent[k] != -1)
						continue;

					const bool linked = i ? cand->_prevStatic == movements[node]->_nextStatic : movements[node]->_prevStatic == cand->_nextStatic;

					if (!linked)
						continue;

					parent[k] = node;
					depth[k] = level + 1;
					added++;

					if (cand->_id == movementId1 || cand->_id == movementId2) {
						found = true;
						goalOf[node] = cand->_id;
					}
				}
			}

			level++;
		} while (added);

		if (!found)
			continue;

		const Movement *first = ani->getMovement(movementId1);
		const bool mirrored = first && first->_currMovement;
		int best = -1;
		int bestNode = 0;

		for (uint node = 0; node < count; node++) {
			if (!goalOf[node])
				continue;

			int matches = 0;
			int cur = node;

			for (int j = level - 2; j >= 0 && cur >= 0; j--) {
				if ((movements[cur]->_currMovement != nullptr) == mirrored)
					matches++;

				cur = parent[cur];
			}

			if (best < matches) {
				bestNode = node;
				best = matches;
				goals[i == 0] = goalOf[node];
			}
		}

		MessageQueue *queue = newQueue(i + 556);

		queues[i == 0] = queue;

		int cur = bestNode;

		if (i == 0) {
			for (int j = 1; j < level && cur >= 0; j++) {
				path[j] = movements[cur]->_id;
				cur = parent[cur];
			}
		} else {
			for (int j = level - 2; j >= 0 && cur >= 0; j--) {
				path[j] = movements[cur]->_id;
				cur = parent[cur];
			}
		}

		for (int j = i == 0 ? 1 : 0; j < level - i; j++)
			queue->addCommandToEnd(newCommand(ani->_id, kCmdStartMovement, path[j], 0, 0, 0, 1, 0, 0, 0));
	}

	if (queues[0]) {
		if (goals[1] == goals[0] && goals[1])
			queues[0]->addCommandToEnd(newCommand(ani->_id, kCmdStartMovement, goals[0], 0, 0, 0, 1, 0, 0, 0));

		const Common::Point offset = aniGetQueueMoveOffset(ani, queues[0]);

		posX += offset.x;
		posY += offset.y;
	}

	if (queues[1]) {
		const Common::Point offset = aniGetQueueMoveOffset(ani, queues[1]);

		x -= offset.x;
		y -= offset.y;
	}

	int stepX = 0;
	int stepY = 0;
	MessageQueue *between = newQueue(0);

	if (movementId2) {
		if (goals[0] && goals[1]) {
			if (goals[1] == goals[0]) {
				goals[1] = goals[0] == movementId1 ? movementId2 : movementId1;

				between->addCommandToEnd(newCommand(ani->_id, kCmdStartMovement, goals[1], 0, 0, 0, 1, 0, 0, 0));
				between->addCommandToEnd(newCommand(ani->_id, kCmdStartMovement, goals[0], 0, 0, 0, 1, 0, 0, 0));
			} else {
				between->addCommandToEnd(newCommand(ani->_id, kCmdStartMovement, goals[0], 0, 0, 0, 1, 0, 0, 0));
				between->addCommandToEnd(newCommand(ani->_id, kCmdStartMovement, goals[1], 0, 0, 0, 1, 0, 0, 0));
			}
		} else {
			between->addCommandToEnd(newCommand(ani->_id, kCmdStartMovement, movementId1, 0, 0, 0, 1, 0, 0, 0));
			between->addCommandToEnd(newCommand(ani->_id, kCmdStartMovement, movementId2, 0, 0, 0, 1, 0, 0, 0));
		}

		const Common::Point step = aniGetQueueMoveOffset(ani, between);

		stepX = step.x;
		stepY = step.y;

		const Movement *mov1 = ani->getMovement(movementId1);
		const Movement *mov2 = ani->getMovement(movementId2);

		if (mov1 && mov2 && mov2->_nextStatic == mov1->_prevStatic) {
			stepX += mov1->_prevStepX;
			stepY += mov1->_prevStepY;
		}
	}

	MessageQueue *result = newQueue(555);

	for (int w = 0; w < 2; w++) {
		MessageQueue *source = queues[w];

		if (source) {
			for (uint k = 0; k < source->getCount(); k++)
				result->addCommandToEnd(copyCommand(source->getCommandByIndex(k)));
		}

		if (w == 0 && movementId2 && stepX * (x - posX) > 0) {
			const Common::Point gap = aniGetStepBetween(ani, queues[0], queues[1]);

			if (!motionReachedX(posX + gap.x, posY + gap.y, x, y, stepX)) {
				const Common::Point gap2 = aniGetStepBetween(ani, queues[0], between);

				posY += gap2.y;
				posX += gap2.x;

				for (; !motionReachedX(posX, posY, x, y, stepX); posY += stepY) {
					for (uint k = 0; k < between->getCount(); k++)
						result->addCommandToEnd(copyCommand(between->getCommandByIndex(k)));

					posX += stepX;
				}
			}
		}

		delete source;
	}

	delete between;

	return result;
}

namespace {

// the picture of a phase as palette indices, the key (white) is where nothing is drawn
void renderIndices(Graphics::ManagedSurface &surface, Movement *mov, Phase *phase, int white) {
	Common::ScopedPtr<Bitmap> bitmap(phase->getPixelData()->reverseImage(mov->_currMovement != nullptr));

	surface.create(bitmap->_width, bitmap->_height, Graphics::PixelFormat::createFormatCLUT8());
	surface.clear(white);
	bitmap->putDib8To(surface, 0, 0, white);
}

int whiteIndex() {
	for (int i = 0; i < 256; i++) {
		if ((g_ngi->_globalPalette->pal[i] & 0xFFFFFF) == 0xFFFFFF)
			return i;
	}

	return 0;
}

// gfx_dibsOverlap (418720): the rectangles lose their last column and row
bool dibsOverlap(const Graphics::ManagedSurface &a, int ax, int ay, const Graphics::ManagedSurface &b, int bx, int by, const Common::Rect *source, int white) {
	if (a.w < 2 || a.h < 2 || b.w < 2 || b.h < 2)
		return false;

	Common::Rect rectA;

	if (source) {
		rectA = *source;
		rectA.translate(ax, ay);
	} else {
		rectA = Common::Rect(ax, ay, ax + a.w - 1, ay + a.h - 1);
	}

	const Common::Rect rectB(bx, by, bx + b.w - 1, by + b.h - 1);
	const Common::Rect area = rectA.findIntersectingRect(rectB);

	if (area.isEmpty())
		return false;

	const int offsetAX = area.left - rectA.left + (source ? source->left : 0);
	const int offsetAY = area.top - rectA.top + (source ? source->top : 0);

	for (int i = 0; i < area.height(); i++) {
		for (int j = 0; j < area.width(); j++) {
			const int pxA = offsetAX + j;
			const int pyA = offsetAY + i;
			const int pxB = area.left - bx + j;
			const int pyB = area.top - by + i;

			if (pxA < 0 || pyA < 0 || pxA >= a.w || pyA >= a.h || pxB < 0 || pyB < 0 || pxB >= b.w || pyB >= b.h)
				continue;

			if (*static_cast<const byte *>(a.getBasePtr(pxA, pyA)) != white && *static_cast<const byte *>(b.getBasePtr(pxB, pyB)) != white)
				return true;
		}
	}

	return false;
}

Phase *currentPhase(Movement *mov) {
	Phase *phase = mov->getPhase(mov->_curFrame);

	return phase ? phase : mov->_curPhase;
}

} // End of namespace

// AniObject_pixelOverlap (4143B0)
bool aniPixelOverlap(AniObject *ani, AniObject *other) {
	Movement *mine = ani->currMovement();
	Movement *theirs = other->currMovement();

	if (!mine || !theirs)
		return false;

	Phase *phaseA = currentPhase(mine);
	Phase *phaseB = currentPhase(theirs);

	if (!phaseA || !phaseB)
		return false;

	const int white = whiteIndex();
	Graphics::ManagedSurface pictureA;
	Graphics::ManagedSurface pictureB;

	renderIndices(pictureA, mine, phaseA, white);
	renderIndices(pictureB, theirs, phaseB, white);

	const Common::Point pointB = theirs->getCurrDynamicPhaseXY();
	const Common::Point pointA = mine->getCurrDynamicPhaseXY();

	return dibsOverlap(pictureA, mine->pivotX() - pointA.x, mine->pivotY() - pointA.y, pictureB, theirs->pivotX() - pointB.x, theirs->pivotY() - pointB.y, nullptr, white);
}

// AniObject_pixelOverlapGrid (414540)
bool aniPixelOverlapGrid(AniObject *ani, AniObject *other, int16 *cell) {
	Movement *mine = ani->currMovement();
	Movement *theirs = other->currMovement();

	if (!mine || !theirs)
		return false;

	Phase *phaseA = currentPhase(mine);
	Phase *phaseB = currentPhase(theirs);

	if (!phaseA || !phaseB)
		return false;

	const int white = whiteIndex();
	Graphics::ManagedSurface pictureA;
	Graphics::ManagedSurface pictureB;

	renderIndices(pictureA, mine, phaseA, white);
	renderIndices(pictureB, theirs, phaseB, white);

	const Dims size = phaseA->getDimensions();
	const int scale = g_ngi->_pictureScale;
	const Common::Point pointB = theirs->getCurrDynamicPhaseXY();
	const Common::Point pointA = mine->getCurrDynamicPhaseXY();
	const int ax = mine->pivotX() - pointA.x;
	const int ay = mine->pivotY() - pointA.y;
	const int bx = theirs->pivotX() - pointB.x;
	const int by = theirs->pivotY() - pointB.y;

	for (int col = 0; col < size.x / scale; col++) {
		for (int row = 0; row < size.y / scale; row++) {
			*cell = phaseA->getTexture()->getPixelAtPosEx(col, row);

			if (!*cell)
				continue;

			const Common::Rect part(scale * col, scale * row, scale * (col + 1) - 1, scale * (row + 1) - 1);

			if (dibsOverlap(pictureA, ax, ay, pictureB, bx, by, &part, white))
				return true;
		}
	}

	return false;
}

} // End of namespace Mdream

} // End of namespace NGI
