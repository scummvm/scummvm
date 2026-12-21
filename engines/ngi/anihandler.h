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

#ifndef NGI_ANIHANDLER_H
#define NGI_ANIHANDLER_H

#include "ngi/vector2.h"

namespace NGI {

class Command;
class ExCommand2;
class Movement;
class Statics;

struct MGMSubItem {
	Movement *movement;
	int staticsIndex;
	int movementCount;
	int frameCount;
	/** CAniHandler: +16, +20, the sum of the center displacements of the way (floats from 201501) */
	float x;
	float y;

	MGMSubItem();

	void reset() {
		movement = nullptr;
		staticsIndex = 0;
		movementCount = 0;
		frameCount = 0;
		x = 0;
		y = 0;
	}
};

struct MGMItem {
	int16 objId;
	Common::Array<MGMSubItem> transitions;
	Common::Array<Statics *> statics;
	Common::Array<Movement *> movements;
	Common::Array<int> visitedMovements;

	MGMItem();
};

struct MakeQueueStruct {
	AniObject *ani;
	int staticsId1;
	int staticsId2;
	int movementId;
	/** +16: a float in the original, read as an int */
	float cycleCount;
	float x1;
	float y1;
	int destZ;
	float x2;
	float y2;
	int flags;

	MakeQueueStruct() { reset(); }

	void reset() {
		ani = nullptr;
		staticsId1 = 0;
		staticsId2 = 0;
		movementId = 0;
		cycleCount = 0;
		x1 = 0;
		y1 = 0;
		destZ = 0;
		x2 = 0;
		y2 = 0;
		flags = 0;
	}
};

class AniHandler : public CObject {
protected:
	Common::Array<MGMItem> _items;

public:
	Scene *_scene = nullptr; // CAniHandler +8, set by CFPController::OnShow

	void detachAllObjects();
	void attachObject(int objId);
	/** AniHandler_attachObject (popovich 43FD20): the object itself, not an id in the current scene */
	void attachObject(AniObject *ani);
	void resetData(int objId);
	/** AniHandler_resetData (popovich 43FB60): the lists come from the object itself */
	void resetData(int idx, AniObject *ani);
	int getIndex(int objId);
	/** CAniHandler::IsObjectAttached */
	bool isObjectAttached(int objId) { return getIndex(objId) >= 0; }
	/** attaches an object that is missing or was reset without finding its animation (D6511) */
	void attachIfMissing(int objId);

	MessageQueue *makeRunQueue(MakeQueueStruct *mkQueue);
	void putObjectToStatic(AniObject *ani, int staticsId);
	/** CAniHandler::GetTransitionSize (1A7FA4); (-1, -1) for an unknown object */
	Vector2 getTransitionSize(int aniId, int staticsId1, int staticsId2);
	int getStaticIndex(int idx, int16 id);
	int getStaticIndex(int idx, Statics *st);
	void clearVisitsList(int idx);
	int seekWay(int idx, int st1idx, int st2idx, bool allowReverse, bool linkedOnly);
	Common::Point getNumCycles(Movement *mov, int x, int y, int *mult, int *len, int flag);
	/** CAniHandler::GetNumCycles (1A816E) */
	Vector2 getNumCyclesF(Movement *mov, float x, float y, int *mult, int *len, bool flag, bool mirror);
	ExCommand2 *createCommand(Movement *mov, int objId, int x1, int y1, Common::Point &x2, Common::Point &y2, int len, int slide = 0);
	/** CAniHandler::CreateCommand (1A8410): START_SLIDING with one step vector (>= 201501) */
	Command *createCommand(Movement *mov, bool mirror, int aniId, float stepX, float stepY, int stopFrame);
	/** CAniHandler::MakeRunQueue (1A8874), run by makeRunQueue from 201501 on */
	MessageQueue *makeRunQueueAndroid(MakeQueueStruct *mkQueue);
	MessageQueue *newQueue();
	MessageQueue *makeQueue(AniObject *ani, int staticsIndex, int staticsId, int *resStatId, Common::Point **pointArr);
	/** CAniHandler::MakeQueue (1A8548), run by makeQueue from 201509; pointArr: a step per phase */
	MessageQueue *makeQueueAndroid(AniObject *ani, int staticsIndex, int staticsId, int *resStatId, const Vector2 *pointArr);
	int getFramesCount(int idx, int subIdx, int subOffset, int flag);
	int getNumMovements(int objectId, int idx1, int idx2);
};

} // End of namespace NGI

#endif /* NGI_ANIHANDLER_H */
