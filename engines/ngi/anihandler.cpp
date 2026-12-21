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

#include "common/algorithm.h"

#include "ngi/ngi.h"

#include "ngi/utils.h"
#include "ngi/statics.h"
#include "ngi/motion.h"
#include "ngi/messages.h"

namespace NGI {

// CMovement::GetMovementSize (2015): center to center, floats
static Vector2 moveSize(Movement *mov, int idx, int dynidx) {
	if (g_ngi->_gameVersion >= 201501)
		return mov->getCenterMovementSizeF(idx, dynidx);
	const Common::Point point = mov->getMovementSize(idx, dynidx);
	Vector2 size;
	size.x = point.x;
	size.y = point.y;
	return size;
}

// the phases of a movement; the Windows ones count through the dynamic movement
static int phaseCount(Movement *mov) {
	if (g_ngi->_gameVersion < 201501 && mov->_currMovement)
		return mov->_currMovement->_phases.size();
	return mov->_phases.size();
}

void AniHandler::detachAllObjects() {
	_items.clear();
}

// CMctrlMessageQueue(scene, 1, 1) in 201509, the Windows queue gets a global id
MessageQueue *AniHandler::newQueue() {
	if (g_ngi->_gameVersion >= 201501)
		return new MctrlMessageQueue(_scene, true, 1);
	return new MessageQueue(g_ngi->_globalMessageQueueList->compact());
}

MessageQueue *AniHandler::makeQueue(AniObject *ani, int staticsIndex, int staticsId, int *resStatId, Common::Point **) {
	debugC(4, kDebugPathfinding, "AniHandler::makeQueue(*%d, %d, id, res, point)", ani->_id, staticsIndex);

	if (g_ngi->_gameVersion >= 201501)
		return makeQueueAndroid(ani, staticsIndex, staticsId, resStatId, nullptr);

	int idx = getIndex(ani->_id);

	if (idx == -1)
		return nullptr;

	int stid = staticsId;

	if (!staticsId) {
		if (ani->currMovement()) {
			stid = ani->currMovement()->_nextStatic->_id;
		} else {
			if (!ani->currStatics())
				return nullptr;

			stid = ani->currStatics()->_id;
		}
	}

	if (stid == staticsIndex)
		return newQueue();

	int startidx = getStaticIndex(idx, stid);
	int endidx = getStaticIndex(idx, staticsIndex);
	int subidx = startidx + endidx * _items[idx].statics.size();

	if (!_items[idx].transitions[subidx].movement) {
		clearVisitsList(idx);
		seekWay(idx, startidx, endidx, 0, 1);
	}

	if (!_items[idx].transitions[subidx].movement)
		return nullptr;

	MessageQueue *mq = newQueue();
	Common::Point point;
	Command *ex;

#if 0
	int i = 0;
#endif

	do {
		subidx = startidx + endidx * _items[idx].statics.size();

		point = _items[idx].transitions[subidx].movement->getMovementSize(0, -1);

#if 0
		if (pointArr) {
			int sz;

			if (_items[idx].transitions[subidx].movement->_currMovement)
				sz = _items[idx].transitions[subidx].movement->_currMovement->_phases.size();
			else
				sz = _items[idx].transitions[subidx].movement->_phases.size();

			ex = new ExCommand2(kCmdStartSliding, ani->_id, &pointArr[i], sz);

			ex->_messageNum = _items[idx].transitions[subidx].movement->_id;
		} else {
#endif
			ex = new Command(ani->_id, kCmdStartMovement, _items[idx].transitions[subidx].movement->_id, 0, 0, 0, 1, 0, 0, 0);
#if 0
		}
#endif

		ex->_param = ani->_copyId;
		ex->setMovementParams(ani->_id, _items[idx].transitions[subidx].movement->_id, ani->_copyId, false, false, false, -1, -1);
		ex->_freeWithQueue = 1;
		ex->_wait = 1;

		mq->addCommandToEnd(ex);

#if 0
		if (resStatId)
			*resStatId = _items[idx].transitions[subidx].movement->_id;
#endif

		startidx = _items[idx].transitions[subidx].staticsIndex;

#if 0
		uint step;

		if (_items[idx].transitions[subidx].movement->_currMovement)
			step = _items[idx].transitions[subidx].movement->_currMovement->_phases.size();
		else
			step = _items[idx].transitions[subidx].movement->_phases.size();

		i += step;
#endif
	} while (startidx != endidx);

	return mq;
}

// CAniHandler::MakeQueue (1A8548)
MessageQueue *AniHandler::makeQueueAndroid(AniObject *ani, int staticsIndex, int staticsId, int *resStatId, const Vector2 *pointArr) {
	const int idx = getIndex(ani->_id);
	if (idx == -1)
		return nullptr;

	int startStatic = staticsId;
	if (startStatic == 0)
		startStatic = ani->currMovement() ? ani->currMovement()->_nextStaticId : ani->getStaticsId();
	if (startStatic == staticsIndex)
		return newQueue();

	int startIdx = getStaticIndex(idx, startStatic);
	const int endIdx = getStaticIndex(idx, staticsIndex);
	const uint staticsCount = _items[idx].statics.size();
	uint subIdx = startIdx + endIdx * staticsCount;

	if (!_items[idx].transitions[subIdx].movement) {
		clearVisitsList(idx);
		seekWay(idx, startIdx, endIdx, false, true);
	}
	if (!_items[idx].transitions[subIdx].movement)
		return nullptr;

	MessageQueue *mq = newQueue();
	uint step = 0;
	do {
		subIdx = startIdx + endIdx * staticsCount;
		const MGMSubItem &sub = _items[idx].transitions[subIdx];

		// the result is not used, the call moves the movement (Start, SetCurFrame, Stop)
		moveSize(sub.movement, 0, -1);

		Command *command = new Command(kCmdStartMovement, true);
		command->setParamInt("aniId", ani->_id);
		if (pointArr) {
			command->setParamFloat("stepX", pointArr[step].x);
			// (unsigned)float: a negative value saturates to 0 on ARM
			command->setParamInt("stepY", pointArr[step].y > 0.0f ? static_cast<int>(pointArr[step].y) : 0);
		}
		command->setParamInt("moveId", sub.movement->_id);
		command->setParamInt("copy", static_cast<uint16>(ani->_copyId));
		mq->addCommandToEnd(command);

		if (resStatId)
			*resStatId = sub.movement->_id;
		startIdx = sub.staticsIndex;
		step += sub.movement->_phases.size();
	} while (startIdx != endIdx);

	return mq;
}

MGMItem::MGMItem() {
	objId = 0;
}

MGMSubItem::MGMSubItem() {
	movement = nullptr;
	staticsIndex = 0;
	movementCount = 0;
	frameCount = 0;
	x = 0;
	y = 0;
}

void AniHandler::attachObject(int objId) {
	debugC(4, kDebugPathfinding, "AniHandler::addItem(%d)", objId);

	// the 2005 build: AniHandler_attachObjectById (43E370)
	if (g_ngi->usesEngine2005()) {
		AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(objId, -1);

		if (ani)
			attachObject(ani);
		return;
	}

	if (getIndex(objId) == -1) {
		_items.push_back(MGMItem());
		_items.back().objId = objId;
	}
	resetData(objId);
}

void AniHandler::attachIfMissing(int objId) {
	const int idx = getIndex(objId);

	if (idx < 0 || _items[idx].statics.empty())
		attachObject(objId);
}

void AniHandler::resetData(int objId) {
	int idx = getIndex(objId);

	if (idx == -1)
		return;

	debugC(3, kDebugPathfinding, "AniHandler::resetData. (1) movements sz: %d visitedMovements sz: %d", _items[idx].movements.size(), _items[idx].visitedMovements.size());

	_items[idx].transitions.clear();
	_items[idx].statics.clear();
	_items[idx].movements.clear();
	_items[idx].visitedMovements.clear();

	AniObject *obj;
	if (g_ngi->_gameVersion >= 201501) {
		// FindAni (F7A08) in the scene of the handler (+8), copy 0
		if (!_scene) {
			warning("STUB/untested: CAniHandler::ResetData: the handler has no scene yet (the original reads it unchecked)");
			return;
		}
		obj = _scene->findAniObjectById(objId, 0);
	} else {
		obj = g_ngi->_currentScene->findAniObjectByCopy(objId);
	}

	if (!obj)
		return;

	debugC(1, kDebugPathfinding, "WWW rebuild. idx: %d, size: %d", idx, obj->_staticsList.size() * obj->_staticsList.size());
	Common::Array<Statics *> staticsList(obj->_staticsList);
	Common::Array<Movement *> movements(obj->_movements);
	if (g_ngi->_gameVersion >= 201501) {
		// CAniObject keeps both in a std::map<id, ...> and CAniHandler::ResetData walks them in id order;
		// seekWay keeps the first of two equal chains, so the order decides which movements are used
		Common::sort(staticsList.begin(), staticsList.end(), [](Statics *a, Statics *b) { return (uint16)a->_id < (uint16)b->_id; });
		Common::sort(movements.begin(), movements.end(), [](Movement *a, Movement *b) { return (uint16)a->_id < (uint16)b->_id; });
	}

	for (uint i = 0; i < staticsList.size(); i++) {
		_items[idx].statics.push_back(staticsList[i]);

		for (uint j = 0; j < staticsList.size(); j++) // Yes, square
			_items[idx].transitions.push_back(MGMSubItem());
	}

	for (uint i = 0; i < movements.size(); i++) {
		_items[idx].movements.push_back(movements[i]);
		_items[idx].visitedMovements.push_back(0);
	}

	debugC(3, kDebugPathfinding, "AniHandler::resetData. (2) movements sz: %d visitedMovements sz: %d", _items[idx].movements.size(), _items[idx].visitedMovements.size());
}

int AniHandler::getIndex(int objId) {
	for (uint i = 0; i < _items.size(); i++)
		if (_items[i].objId == objId)
			return i;

	return -1;
}

MessageQueue *AniHandler::makeRunQueue(MakeQueueStruct *mkQueue) {
	debugC(4, kDebugPathfinding, "AniHandler::makeRunQueue(*%d)", mkQueue->ani ? mkQueue->ani->_id : -1);

	if (!mkQueue->ani)
		return nullptr;

	if (g_ngi->_gameVersion >= 201501)
		return makeRunQueueAndroid(mkQueue);

	Movement *mov = mkQueue->ani->currMovement();

	if (!mov && !mkQueue->ani->currStatics())
		return nullptr;

	if (!(mkQueue->flags & 1)) {
		if (mov)
			mkQueue->staticsId1 = mov->_nextStatic->_id;
		else
			mkQueue->staticsId1 = mkQueue->ani->currStatics()->_id;
	}

	Common::Point point;

	if (!(mkQueue->flags & 0x10) || !(mkQueue->flags & 0x20)) {
		int nx = mkQueue->ani->pivotX();
		int ny = mkQueue->ani->pivotY();

		if (mkQueue->ani->currMovement()) {
			mkQueue->ani->calcNextStep(&point);

			nx += point.x;
			ny += point.y;
		}

		if (!(mkQueue->flags & 0x10))
			mkQueue->x2 = nx;

		if (!(mkQueue->flags & 0x20))
			mkQueue->y2 = ny;
	}

	mov = mkQueue->ani->getMovement(mkQueue->movementId);

	if (!mov)
		return nullptr;


	int itemIdx = getIndex(mkQueue->ani->_id);
	if (itemIdx == -1) {
		warning("STUB/untested: CAniHandler::MakeRunQueue: object %d is not attached to the handler (the original reads garbage)!", mkQueue->ani->_id);
		return nullptr;
	}
	int subIdx = getStaticIndex(itemIdx, mkQueue->staticsId1);
	int st2idx = getStaticIndex(itemIdx, mov->_prevStatic->_id);
	int st1idx = getStaticIndex(itemIdx, mov->_nextStatic->_id);
	int subOffset = getStaticIndex(itemIdx, mkQueue->staticsId2);

	debugC(3, kDebugPathfinding, "AniHandler::genMovement. (1) movements sz: %d visitedMovements sz: %d", _items[itemIdx].movements.size(), _items[itemIdx].visitedMovements.size());

	clearVisitsList(itemIdx);
	seekWay(itemIdx, subIdx, st2idx, 0, 1);
	clearVisitsList(itemIdx);
	seekWay(itemIdx, st1idx, subOffset, 0, 1);

	const MGMSubItem &sub1 = _items[itemIdx].transitions[subIdx + st2idx * _items[itemIdx].statics.size()];
	const MGMSubItem &sub2 = _items[itemIdx].transitions[st1idx + subOffset * _items[itemIdx].statics.size()];

	if (subIdx != st2idx && !sub1.movement)
		return nullptr;

	if (st1idx != subOffset && !sub2.movement)
		return nullptr;

	int n1x = mkQueue->x1 - mkQueue->x2 - sub1.x - sub2.x;
	int n1y = mkQueue->y1 - mkQueue->y2 - sub1.y - sub2.y;

	const Common::Point point1 = mov->getMovementSize(0, -1);

	int n2x = point1.x;
	int n2y = point1.y;
	int mult;
	int len = -1;

	if (mkQueue->flags & 0x40) {
		mult = static_cast<int>(mkQueue->cycleCount);
		len = -1;
		n2x *= mult;
		n2y *= mult;
	} else {
		point = getNumCycles(mov, n1x, n1y, &mult, &len, 1);
		n2x = point.x;
		n2y = point.y;
	}

	if (!(mkQueue->flags & 2)) {
		len = -1;
		n2x = mult * point1.x;
		n1x = mult * point1.x;
		mkQueue->x1 = mkQueue->x2 + mult * point1.x + sub1.x + sub2.x;
	}

	if (!(mkQueue->flags & 4)) {
		n2y = mult * point1.y;
		n1y = mult * point1.y;
		len = -1;
		mkQueue->y1 = mkQueue->y2 + mult * point1.y + sub1.y + sub2.y;
	}

	int px = 0;
	int py = 0;

	if (sub1.movement) {
		px = getFramesCount(itemIdx, subIdx, st2idx, 1);
		py = getFramesCount(itemIdx, subIdx, st2idx, 2);
	}

	if (mult > 1) {
		px += (mult - 1) * mov->countPhasesWithFlag(-1, 1);
		py += (mult - 1) * mov->countPhasesWithFlag(-1, 2);
	}

	if (mult > 0) {
		px += mov->countPhasesWithFlag(len, 1);
		py += mov->countPhasesWithFlag(len, 2);
	}

	if (sub2.movement) {
		px += getFramesCount(itemIdx, st1idx, subOffset, 1);
		py += getFramesCount(itemIdx, st1idx, subOffset, 2);
	}

	int dx1 = n1x - n2x;
	int dy1 = n1y - n2y;
	int x1, y1;

	if (px) {
		x1 = (int)((double)dx1 / (double)px);
	} else {
		x1 = 0;
	}

	if (py) {
		y1 = (int)((double)dy1 / (double)py);
	} else {
		y1 = 0;
	}

	Common::Point x2, y2;

	y2.x = dx1 - px * x1;
	y2.y = dy1 - py * y1;

	if (n1x - n2x == px * x1)
		x2.x = 0;
	else
		x2.x = (dx1 - px * x1) / abs(dx1 - px * x1);

	if (dy1 == py * y1)
		x2.y = 0;
	else
		x2.y = (dy1 - py * y1) / abs(dy1 - py * y1);

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
	ExCommand2 *ex2;

	for (int i = subIdx; i != st2idx;) {
		const MGMSubItem &s = _items[itemIdx].transitions[i + st2idx * _items[itemIdx].statics.size()];

		ex2 = createCommand(s.movement, mkQueue->ani->_id, x1, y1, x2, y2, -1);
		ex2->_parId = mq->_listId;
		ex2->_param = mkQueue->ani->_copyId;

		mq->addCommandToEnd(ex2);

		i = s.staticsIndex;
	}

	for (int i = 0; i < mult; ++i) {
		int plen;

		if (i == mult - 1)
			plen = len;
		else
			plen = -1;

		ex2 = createCommand(mov, mkQueue->ani->_id, x1, y1, x2, y2, plen);
		ex2->_parId = mq->_listId;
		ex2->_param = mkQueue->ani->_copyId;

		mq->addCommandToEnd(ex2);
	}

	for (int j = st1idx; j != subOffset;) {
		const MGMSubItem &s = _items[itemIdx].transitions[j + subOffset * _items[itemIdx].statics.size()];

		ex2 = createCommand(s.movement, mkQueue->ani->_id, x1, y1, x2, y2, -1);
		ex2->_parId = mq->_listId;
		ex2->_param = mkQueue->ani->_copyId;

		mq->addCommandToEnd(ex2);

		j = s.staticsIndex;
	}

	Command *ex = new Command(mkQueue->ani->_id, kCmdShow, -1, mkQueue->x1, mkQueue->y1, 0, 1, 0, 0, 0);

	ex->_z = mkQueue->destZ;
	ex->_param = mkQueue->ani->_copyId;
	ex->_wait = 0;
	ex->_excFlags |= 3;

	mq->addCommandToEnd(ex);

	debugC(3, kDebugPathfinding, "AniHandler::genMovement. (2) movements sz: %d visitedMovements sz: %d", _items[itemIdx].movements.size(), _items[itemIdx].visitedMovements.size());

	return mq;
}

int AniHandler::getFramesCount(int idx, int subIdx, int endIdx, int flag) {
	int res = 0;

	if (endIdx < 0)
		return 0;

	while (subIdx != endIdx) {
		if (subIdx < 0)
			break;

		res += _items[idx].transitions[subIdx + endIdx * _items[idx].statics.size()].movement->countPhasesWithFlag(0xffffffff, flag);

		subIdx = _items[idx].transitions[subIdx + endIdx * _items[idx].statics.size()].staticsIndex;
	}

	return res;
}
void AniHandler::putObjectToStatic(AniObject *ani, int staticsId) {
	debugC(4, kDebugPathfinding, "AniHandler::putObjectToStatic(*%d, %d)", ani->_id, staticsId);

	if (getIndex(ani->_id) == -1)
		return;

	if (ani->currMovement()) {
		ani->setQueue(nullptr);
		ani->currMovement()->setLast();
		ani->setCurStatics(ani->currMovement()->_nextStatic);

		int x = ani->currMovement()->_x;
		int y = ani->currMovement()->_y;

		ani->setCurMovement(nullptr);

		ani->setPos(x, y);
	}

	if (ani->currStatics()) {
		const Vector2 size = getTransitionSize(ani->_id, ani->currStatics()->_id, staticsId);

		ani->setPos(ani->pivotX() + static_cast<int>(size.x), ani->pivotY() + static_cast<int>(size.y));

		ani->setCurStatics(ani->getStatic(staticsId));
	}
}

// CAniHandler::GetTransitionSize (1A7FA4)
Vector2 AniHandler::getTransitionSize(int objectId, int staticsId1, int staticsId2) {
	debugC(4, kDebugPathfinding, "AniHandler::getTransitionSize(%d, %d, %d)", objectId, staticsId1, staticsId2);

	Vector2 size;
	size.x = 0.0f;
	size.y = 0.0f;

	int idx = getIndex(objectId);

	if (idx == -1) {
		size.x = -1.0f;
		size.y = -1.0f;
		return size;
	}

	int st1idx = getStaticIndex(idx, staticsId1);
	int st2idx = getStaticIndex(idx, staticsId2);

	if (st1idx == st2idx)
		return size;

	int subidx = st1idx + st2idx * _items[idx].statics.size();

	if (!_items[idx].transitions[subidx].movement) {
		clearVisitsList(idx);
		// the 2005 builds pass allowReverse in both calls (43CF6F)
		seekWay(idx, st1idx, st2idx, g_ngi->usesEngine2005(), true);

		if (!_items[idx].transitions[subidx].movement) {
			clearVisitsList(idx);
			seekWay(idx, st1idx, st2idx, true, false);
		}
	}

	const MGMSubItem &sub = _items[idx].transitions[subidx];

	if (!sub.movement)
		return size;

	size.x = sub.x;
	size.y = sub.y;
	return size;
}

int AniHandler::getStaticIndex(int idx, int16 id) {
	if (!_items[idx].statics.size())
		return -1;

	for (uint i = 0; i < _items[idx].statics.size(); i++) {
		if (_items[idx].statics[i]->_id == id)
			return i;
	}

	return -1;
}

int AniHandler::getStaticIndex(int idx, Statics *st) {
	if (!_items[idx].statics.size())
		return -1;

	for (uint i = 0; i < _items[idx].statics.size(); i++) {
		if (_items[idx].statics[i] == st)
			return i;
	}

	return -1;
}

void AniHandler::clearVisitsList(int idx) {
	debugC(2, kDebugPathfinding, "AniHandler::clearVisitsList(%d)", idx);

	for (uint i = 0; i < _items[idx].visitedMovements.size(); i++)
		_items[idx].visitedMovements[i] = 0;

	debugC(3, kDebugPathfinding, "AniHandler::clearVisitsList. movements sz: %d visitedMovements sz: %d", _items[idx].movements.size(), _items[idx].visitedMovements.size());
}

int AniHandler::seekWay(int idx, int st1idx, int st2idx, bool allowReverse, bool linkedOnly) {
	MGMItem &item = _items[idx];
	int subIdx = st1idx + st2idx * item.statics.size();

	debugC(2, kDebugPathfinding, "AniHandler::seekWay(%d, %d, %d, %d, %d)", idx, st1idx, st2idx, allowReverse, linkedOnly);

	if (st1idx == st2idx) {
		item.transitions[subIdx].reset();
		return 0;
	}

	if (item.transitions[subIdx].movement)
		return item.transitions[subIdx].movementCount;

	Vector2 point;

	debugC(3, kDebugPathfinding, "AniHandler::seekWay. movements sz: %d visitedMovements sz: %d", item.movements.size(), item.visitedMovements.size());

	for (uint i = 0; i < item.movements.size(); i++) {
		Movement *mov = item.movements[i];

		// the 2005 builds skip a movement that ends in its own statics (43C740)
		if (g_ngi->usesEngine2005() && mov->_prevStatic == mov->_nextStatic)
			continue;

		if (mov->_prevStatic == item.statics[st1idx]) {
			if (item.visitedMovements[i] || (linkedOnly && !mov->_link))
				continue;

			item.visitedMovements[i] = 1;

			int stidx = getStaticIndex(idx, mov->_nextStatic);
			int recalc = seekWay(idx, stidx, st2idx, allowReverse, linkedOnly);
			int sz = phaseCount(mov);
			debugC(1, kDebugPathfinding, "AniHandler::seekWay, want idx: %d, off: %d (%d + %d), sz: %d", idx, stidx + st2idx * _items[idx].statics.size(), stidx, st2idx, item.transitions.size());

			int newsz = sz + item.transitions[stidx + st2idx * _items[idx].statics.size()].frameCount;

			if (recalc < 0)
				continue;

			if (!item.transitions[subIdx].movement || item.transitions[subIdx].movementCount > recalc + 1 ||
				(item.transitions[subIdx].movementCount == recalc + 1 && item.transitions[subIdx].frameCount > newsz)) {
				item.transitions[subIdx].movement = mov;
				item.transitions[subIdx].staticsIndex = stidx;
				item.transitions[subIdx].movementCount = recalc + 1;
				item.transitions[subIdx].frameCount = newsz;

				point = moveSize(mov, 0, -1);

				item.transitions[subIdx].x = item.transitions[stidx + st2idx * _items[idx].statics.size()].x + point.x;
				item.transitions[subIdx].y = item.transitions[stidx + st2idx * _items[idx].statics.size()].y + point.y;
			}
		} else if (allowReverse) {
			if (mov->_nextStatic != item.statics[st1idx])
				continue;

			if (item.visitedMovements[i] || (linkedOnly && !mov->_link))
				continue;

			item.visitedMovements[i] = 1;

			int stidx = getStaticIndex(idx, mov->_prevStatic);
			int recalc = seekWay(idx, stidx, st2idx, allowReverse, linkedOnly);

			if (recalc < 0)
				continue;

			if (!item.transitions[subIdx].movement || item.transitions[subIdx].movementCount > recalc + 1) {
				item.transitions[subIdx].movement = mov;
				item.transitions[subIdx].staticsIndex = stidx;
				item.transitions[subIdx].movementCount = recalc + 1;

				int sz = phaseCount(mov);

				item.transitions[subIdx].frameCount = sz + item.transitions[stidx + st2idx * _items[idx].statics.size()].frameCount;

				point = moveSize(mov, 0, -1);

				item.transitions[subIdx].x = item.transitions[stidx + st2idx * _items[idx].statics.size()].x - point.x;
				item.transitions[subIdx].y = item.transitions[stidx + st2idx * _items[idx].statics.size()].y - point.y;
			}
		}
	}

	if (item.transitions[subIdx].movement)
		return item.transitions[subIdx].movementCount;

	return -1;
}

int AniHandler::getNumMovements(int objectId, int idx1, int idx2) {
	debugC(4, kDebugPathfinding, "AniHandler::getNumMovements(%d, %d, %d)", objectId, idx1, idx2);

	int idx = getIndex(objectId);

	if (idx != -1) {
		int from = getStaticIndex(idx, idx1);
		int to = getStaticIndex(idx, idx2);

		// the original reads before the table for a statics that is not there
		if (from < 0 || to < 0)
			return -1;

		debugC(1, kDebugPathfinding, "WWW 6, want idx: %d, off: %d", idx, from + to * _items[idx].statics.size());
		const MGMSubItem &sub = _items[idx].transitions[from + to * _items[idx].statics.size()];

		if (sub.movement) {
			idx = sub.movementCount;
		} else {
			clearVisitsList(idx);
			idx = seekWay(idx, from, to, 0, 1);
		}
	}

	return idx;
}

Common::Point AniHandler::getNumCycles(Movement *mov, int x, int y, int *mult, int *len, int flag) {
	auto size = [&](int idx, int dynidx) {
		return mov->getMovementSize(idx, dynidx);
	};

	Common::Point point = size(0, -1);
	int p1x = point.x;
	int p1y = point.y;

	int newmult = 0;

	if (abs(p1y) > abs(p1x)) {
		if (size(0, -1).y)
			newmult = (int)((double)y / size(0, -1).y);
	} else if (size(0, -1).x) {
		newmult = (int)((double)x / size(0, -1).x);
	}

	if (newmult < 0)
		newmult = 0;

	*mult = newmult;

	int phase = 1;
	int sz;

	if (flag) {
		if (abs(p1y) > abs(p1x)) {
			while (abs(p1y * newmult + size(0, phase).y) < abs(y)) {
				sz = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();

				if (phase >= sz)
					break;

				phase++;
			}
		} else {
			while (abs(p1x * newmult + size(0, phase).x) < abs(x)) {
				sz = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();

				if (phase >= sz)
					break;

				phase++;
			}
		}

		*len = phase - 1;
	} else {
		*len = -1;
	}

	int p2x = 0;
	int p2y = 0;

	if (!*len)
		*len = -1;

	if (*len > 0) {
		++*mult;

		point = size(0, *len);
		p2x = point.x;
		p2y = point.y;

		if (abs(p1y) > abs(p1x))
			p2x = p1x;
		else
			p2y = p1y;
	}

	return Common::Point(p2x + p1x * newmult, p2y + p1y * newmult);
}

// CAniHandler::GetNumCycles (1A816E)
Vector2 AniHandler::getNumCyclesF(Movement *mov, float x, float y, int *mult, int *len, bool flag, bool mirror) {
	const Vector2 size = mov->getCenterMovementSizeF(0, -1);
	const bool vertical = fabsf(size.y) > fabsf(size.x);
	const int phases = phaseCount(mov);

	int cycles = 0;
	if (vertical) {
		if (size.y != 0.0f)
			cycles = MAX((int)fabsf(y / size.y), 0);
	} else if (size.x != 0.0f) {
		cycles = MAX((int)fabsf(x / size.x), 0);
	}

	*mult = cycles;
	*len = -1;

	if (flag) {
		int i = 0;
		for (;; ++i) {
			// i >= phases ends the loop anyway; the original reads the size of a frame past the end first
			if (i >= phases)
				break;
			const Vector2 part = mov->getCenterMovementSizeF(0, i);
			const float reached = vertical ? fabsf(part.y) + fabsf((float)cycles * size.y) : fabsf(part.x) + fabsf((float)cycles * size.x);
			if (reached >= (vertical ? fabsf(y) : fabsf(x)))
				break;
		}
		*len = i - 1;
	}

	float restX = 0.0f;
	float restY = 0.0f;
	if (*len > 0) {
		++*mult;
		const Vector2 part = mov->getCenterMovementSizeF(0, *len);
		restX = part.x;
		restY = part.y;
		if (vertical)
			restX = size.x;
		else
			restY = size.y;
	}

	Vector2 result;
	result.x = size.x * (float)cycles + restX;
	result.y = size.y * (float)cycles + restY;
	if (mirror)
		result.x = -result.x;
	return result;
}

// CAniHandler::CreateCommand (1A8410)
Command *AniHandler::createCommand(Movement *mov, bool mirror, int aniId, float stepX, float stepY, int stopFrame) {
	Command *command = new Command(kCmdStartSliding, true);
	command->setParamInt("aniId", aniId);
	command->setParamInt("moveId", mov->_id);
	command->setParamBool("cycled", false);
	command->setParamBool("mirror", mirror);
	command->setParamFloat("stepX", stepX);
	command->setParamFloat("stepY", stepY);
	command->setParamInt("stopFrame", stopFrame);
	return command;
}

// CAniHandler::createCommand (43F9D0, dobrynya 43DC80): slide extra pixels every slide steps
ExCommand2 *AniHandler::createCommand(Movement *mov, int objId, int x1, int y1, Common::Point &x2, Common::Point &y2, int len, int slide) {
	debugC(2, kDebugPathfinding, "AniHandler::createCommand(mov, %d, %d, %d, [%d, %d], [%d, %d], %d)", objId, x1, y1, x2.x, x2.y, y2.x, y2.y, len);

	uint cnt;

	if (mov->_currMovement)
		cnt = mov->_currMovement->_phases.size();
	else
		cnt = mov->_phases.size();

	if (len > 0 && cnt > (uint)len)
		cnt = len;

	PointList points(cnt);

	int slideX = 0;
	int slideY = 0;
	int stepX = 1;
	int stepY = 1;
	int absY = ABS(y2.y);
	int absX = ABS(y2.x);

	if (absY >= absX) {
		if (absY > absX)
			slideY = slide;
	} else {
		slideX = slide;
	}

	for (uint i = 0; i < cnt; i++) {
		int flags = mov->getPhase(i)->getDynFlags();

		if (flags & 1) {
			points[i].x = x1;

			if (stepX == slideX) {
				stepX = 1;

				if (y2.x > 0) {
					points[i].x = x1 + 1;
					y2.x--;
				} else if (y2.x < 0) {
					points[i].x = x1 - 1;
					y2.x++;
				}
			} else if (slideX) {
				stepX++;
			}

			points[i].x += x2.x;

			bool done = y2.x == x2.x;

			y2.x -= x2.x;

			if (done) {
				x2.x = 0;
				slideX = 0;
			}
		}

		if (flags & 2) {
			points[i].y = y1;

			if (stepY == slideY) {
				stepY = 1;

				if (y2.y > 0) {
					points[i].y = y1 + 1;
					y2.y--;
				} else if (y2.y < 0) {
					points[i].y = y1 - 1;
					y2.y++;
				}
			} else if (slideY) {
				stepY++;
			}

			points[i].y += x2.y;

			y2.y -= x2.y;

			if (!y2.y) {
				x2.y = 0;
				slideY = 0;
			}
		}
	}

	ExCommand2 *ex = new ExCommand2(kCmdStartSliding, objId, points);
	ex->_excFlags = 2;
	ex->_messageNum = mov->_id;
	ex->_z = len;
	ex->_wait = 1;
	ex->_param = -1;

	return ex;
}

// CAniHandler::MakeRunQueue (1A8874)
MessageQueue *AniHandler::makeRunQueueAndroid(MakeQueueStruct *mkQueue) {
	AniObject *ani = mkQueue->ani;

	debugC(4, kDebugPathfinding, "CAniHandler::MakeRunQueue-: Src=(%d,%d),Dest=(%d,%d)", (int)mkQueue->x2, (int)mkQueue->y2, (int)mkQueue->x1, (int)mkQueue->y1);

	if (!(mkQueue->flags & 1))
		mkQueue->staticsId1 = ani->currMovement() ? ani->currMovement()->_nextStaticId : ani->getStaticsId();

	if ((mkQueue->flags & 0x30) != 0x30) {
		Vector2 center = ani->getCenterF();
		if (ani->currMovement()) {
			const Vector2 left = ani->getMovementSizeLeft();
			center.x += left.x;
			center.y += left.y;
		}
		if (!(mkQueue->flags & 0x10))
			mkQueue->x2 = center.x;
		if (!(mkQueue->flags & 0x20))
			mkQueue->y2 = center.y;
	}

	debugC(4, kDebugPathfinding, "CAniHandler::MakeRunQueue--: Src=(%d,%d),Dest=(%d,%d)", (int)mkQueue->x2, (int)mkQueue->y2, (int)mkQueue->x1, (int)mkQueue->y1);

	Movement *mov = ani->getMovement(mkQueue->movementId);
	if (!mov)
		return nullptr;

	const int itemIdx = getIndex(ani->_id);
	if (itemIdx == -1) {
		warning("STUB/untested: CAniHandler::MakeRunQueue: object %d is not attached to the handler (the original reads garbage)!", ani->_id);
		return nullptr;
	}
	int startIdx = getStaticIndex(itemIdx, mkQueue->staticsId1);
	const int movePrevIdx = getStaticIndex(itemIdx, mov->_prevStatic->_id);
	int moveNextIdx = getStaticIndex(itemIdx, mov->_nextStatic->_id);
	const int endIdx = getStaticIndex(itemIdx, mkQueue->staticsId2);

	clearVisitsList(itemIdx);
	seekWay(itemIdx, startIdx, movePrevIdx, false, true);
	clearVisitsList(itemIdx);
	seekWay(itemIdx, moveNextIdx, endIdx, false, true);

	const uint staticsCount = _items[itemIdx].statics.size();
	const MGMSubItem &sub1 = _items[itemIdx].transitions[startIdx + movePrevIdx * staticsCount];
	const MGMSubItem &sub2 = _items[itemIdx].transitions[moveNextIdx + endIdx * staticsCount];

	if (startIdx != movePrevIdx && !sub1.movement)
		return nullptr;
	if (moveNextIdx != endIdx && !sub2.movement)
		return nullptr;

	float distX = (mkQueue->x1 - mkQueue->x2 - sub1.x) - sub2.x;
	float distY = (mkQueue->y1 - mkQueue->y2 - sub1.y) - sub2.y;

	const Vector2 size = mov->getCenterMovementSizeF(0, -1);
	int cycles;
	int stopFrame;
	float cyclesX;
	float cyclesY;
	if (mkQueue->flags & 0x40) {
		cycles = static_cast<int>(mkQueue->cycleCount);
		stopFrame = -1;
		cyclesX = size.x * (float)cycles;
		cyclesY = size.y * (float)cycles;
	} else {
		const Vector2 cycled = getNumCyclesF(mov, distX, distY, &cycles, &stopFrame, true, false);
		cyclesX = cycled.x;
		cyclesY = cycled.y;
	}

	if (!(mkQueue->flags & 2)) {
		stopFrame = -1;
		cyclesX = size.x * (float)cycles;
		mkQueue->x1 = ((sub1.x + mkQueue->x2) + cyclesX) + sub2.x;
		distX = cyclesX;
	}
	if (!(mkQueue->flags & 4)) {
		stopFrame = -1;
		cyclesY = size.y * (float)cycles;
		mkQueue->y1 = ((sub1.y + mkQueue->y2) + cyclesY) + sub2.y;
		distY = cyclesY;
	}

	int framesX = 0;
	int framesY = 0;
	if (sub1.movement) {
		framesX = getFramesCount(itemIdx, startIdx, movePrevIdx, 1);
		framesY = getFramesCount(itemIdx, startIdx, movePrevIdx, 2);
	}
	if (cycles > 1) {
		framesX += mov->countPhasesWithFlag(-1, 1) * (cycles - 1);
		framesY += mov->countPhasesWithFlag(-1, 2) * (cycles - 1);
	}
	if (cycles > 0) {
		framesX += mov->countPhasesWithFlag(stopFrame, 1);
		framesY += mov->countPhasesWithFlag(stopFrame, 2);
	}
	if (sub2.movement) {
		framesX += getFramesCount(itemIdx, moveNextIdx, endIdx, 1);
		framesY += getFramesCount(itemIdx, moveNextIdx, endIdx, 2);
	}

	const float restX = distX - cyclesX;
	const float restY = distY - cyclesY;
	const float stepX = framesX != 0 ? restX / (float)framesX : 0.0f;
	const float stepY = framesY != 0 ? restY / (float)framesY : 0.0f;

	debugC(4, kDebugPathfinding, "CAniHandler::MakeRunQueue---: nYOfs=%d,nSteps=%d,nStopPhase=%d,csOfs=(%d,%d),csOfsPerFrame=(%d,%d)", framesY, cycles, stopFrame, (int)restX, (int)restY, (int)stepX, (int)stepY);

	MessageQueue *mq = newQueue();
	const int copy = ani->_copyId;

	while (startIdx != movePrevIdx) {
		const MGMSubItem &sub = _items[itemIdx].transitions[startIdx + movePrevIdx * staticsCount];
		Command *command = createCommand(sub.movement, false, ani->_id, stepX, stepY, -1);
		command->setParamInt("copy", copy);
		mq->addCommandToEnd(command);
		startIdx = sub.staticsIndex;
	}

	for (int i = 0; i < cycles; i++) {
		Command *command = createCommand(mov, false, ani->_id, stepX, stepY, i == cycles - 1 ? stopFrame : -1);
		command->setParamInt("copy", copy);
		mq->addCommandToEnd(command);
	}

	while (moveNextIdx != endIdx) {
		const MGMSubItem &sub = _items[itemIdx].transitions[moveNextIdx + endIdx * staticsCount];
		Command *command = createCommand(sub.movement, false, ani->_id, stepX, stepY, -1);
		command->setParamInt("copy", copy);
		mq->addCommandToEnd(command);
		moveNextIdx = sub.staticsIndex;
	}

	Command *show = new Command(kCmdShow);
	show->setParamInt("aniId", ani->_id);
	show->setParamInt("copy", copy);
	if (mkQueue->x1 != -1.0f)
		show->setParamFloat("x", mkQueue->x1);
	if (mkQueue->y1 != -1.0f)
		show->setParamFloat("y", mkQueue->y1);
	if (static_cast<float>(mkQueue->destZ) != -1.0f)
		show->setParamFloat("z", static_cast<float>(mkQueue->destZ));
	mq->addCommandToEnd(show);

	return mq;
}

} // End of namespace NGI
