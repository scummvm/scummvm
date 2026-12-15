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

#include "common/scummsys.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

// the z of the interaction command: 0 for a picture, 1 for an animation, 2 for the other objects
int objectKind(const VisibleObject *object) {
	if (object->_objtype == kObjTypePictureObject)
		return 0;

	if (object->_objtype == kObjTypeStaticANIObject)
		return 1;

	return 2;
}

AniObject *asAni(VisibleObject *object) {
	if (object && object->_objtype == kObjTypeStaticANIObject)
		return static_cast<AniObject *>(object);

	return nullptr;
}

int staticsIdOf(AniObject *ani) {
	const Statics *statics = ani->currStatics();

	return statics ? static_cast<uint16>(statics->_id) : 0;
}

// SET_FLAGS of the animation or the object: the flag in z
Command *newSetFlags(int objectId, int copyId, int flag, bool messageNumZero) {
	Command *cmd = new Command(objectId, kCmdSetFlags, flag, 0, 0, 0, 1, 0, 0, 0);

	cmd->_param = copyId;
	cmd->_z = flag;

	if (messageNumZero)
		cmd->_messageNum = 0;

	cmd->_excFlags = 3;

	return cmd;
}

// the target of the hero: the object takes the statics of the interaction for a while
void targetPosition(const Interact *inter, VisibleObject *object, int &x, int &y) {
	PicAniInfo info;
	// a grid object has no state to keep, the base setPicAniInfo would warn
	const bool kept = object->getPicAniInfo(info);

	AniObject *ani = asAni(object);

	if (inter->_objectStaticId && ani) {
		ani->_messageQueueId = 0;
		ani->setStatic(inter->_objectStaticId);
	}

	x = inter->_heroOffsetX + object->pivotX();
	y = Popovich::heroYOffset + inter->_heroOffsetY + object->pivotY();

	if (kept)
		object->setPicAniInfo(info);
}

// the command that runs the interaction when the walk is over
Command *newObjectInteraction(AniObject *subject, VisibleObject *object, int invId, int excFlags) {
	Command *cmd = new Command(subject ? subject->_id : 0, kCmdObjectInteraction, 0, 0, 0, 0, 1, 0, 0, 0);

	cmd->_x = object->_id;
	cmd->_y = object->_copyId;
	cmd->_param = subject ? subject->_copyId : 0;
	cmd->_excFlags = excFlags;
	cmd->_z = objectKind(object);
	cmd->_invId = static_cast<uint16>(invId);

	return cmd;
}

} // End of anonymous namespace

// Interact_needsWalk (4490E0): true when the hero still has to walk to the point
bool Interact_isNear(AniObject *hero, int x, int y, const Interact *inter) {
	Common::Point point(x, y);

	if (hero->_flags & 0x400)
		point = perspectiveGrid_unprojectToIntBack(hero->_id, x, y);

	const Common::Point pos = hero->getPos();

	if (ABS(point.x - pos.x) <= 1 && ABS(point.y - pos.y - Popovich::heroYOffset) <= 1) {
		if (!inter)
			return false;

		const int16 staticsId = inter->_heroStaticId;

		if (!staticsId)
			return false;

		if (hero->currStatics() && static_cast<int16>(hero->currStatics()->_id) == staticsId)
			return false;
	}

	return true;
}

// Interact_canStartAt (4493E0)
bool Interact_canStartAt(const Interact *inter, AniObject *hero, VisibleObject *object) {
	const int16 heroStatics = inter->_heroStaticId;

	if (heroStatics && (!hero->currStatics() || static_cast<int16>(hero->currStatics()->_id) != heroStatics))
		return false;

	const int16 objectStatics = inter->_objectStaticId;

	if (objectStatics && (inter->_flags & 1)) {
		// guard: the original reads the statics of an object that may be no animation
		AniObject *ani = asAni(object);

		if (!ani || !ani->currStatics() || static_cast<int16>(ani->currStatics()->_id) != objectStatics)
			return false;
	}

	return true;
}

// InteractionController_handleInteraction (448470)
int InteractionController_handleInteraction(InteractionController *controller, AniObject *subject, VisibleObject *object, int invId) {
	InteractionController::InteractionList &list = controller->interactions();
	const uint16 inventoryId = invId;
	MctlCompound *compound = Popovich::getSc2MctlCompoundForCurrentScene();
	AniObject *ani = asAni(object);

	if (subject && (!subject->isIdle() || (subject->_flags & 0x100)))
		return 0;

	Interact *inter = nullptr;
	int minDuration = 0xFFFF;

	if (list.empty())
		return 0;

	for (InteractionController::InteractionList::iterator it = list.begin(); it != list.end(); ++it) {
		Interact *candidate = *it;

		if (!candidate->canRun(subject, object, static_cast<int16>(inventoryId)))
			continue;

		if ((inter || static_cast<uint16>(candidate->_heroId)) && (!object || static_cast<uint16>(candidate->_cursorObjectId) != static_cast<uint16>(object->_id))) {
			// guard: the original reads the object and the hero without a test
			if (!object || !subject)
				return 0;

			if (candidate->_messageQueue)
				candidate->_messageQueue->calcDuration(subject);

			int x;
			int y;

			targetPosition(candidate, object, x, y);

			int duration;

			if (Interact_isNear(subject, x, y, nullptr)) {
				// guard: the scene has a compound
				MessageQueue *mq = compound ? compound->makeQueue(subject, x, y, 1, static_cast<int16>(candidate->_heroStaticId)) : nullptr;

				if (mq) {
					duration = mq->calcDuration(subject);
					delete mq;
				} else {
					duration = 0x10000;
				}
			} else {
				duration = 0;
			}

			if (duration < minDuration && (!inter || (inter->_objectState2 == candidate->_objectState2 && inter->_objectState1 == candidate->_objectState1))) {
				inter = candidate;
				minDuration = duration;
			}
		} else {
			inter = candidate;
			break;
		}
	}

	if (!inter)
		return 0;

	if (static_cast<uint16>(inter->_heroId)) {
		if (object) {
			if (!subject)
				return 1;

			if (static_cast<uint16>(inter->_cursorObjectId) != static_cast<uint16>(object->_id)) {
				if (!Interact_isNear(subject, inter->_heroOffsetX + object->pivotX(), Popovich::heroYOffset + inter->_heroOffsetY + object->pivotY(), inter)
						&& Interact_canStartAt(inter, subject, object)) {
					if (ani) {
						ani->setQueue(nullptr);

						if (inter->_objectStaticId)
							ani->setStatic(inter->_objectStaticId);

						if (!(inter->_flags & 0x10000))
							object->_flags |= 0x80;
					}

					if (!inter->_messageQueue)
						return 0;

					if (!(subject->_flags & 0x400))
						subject->setPos(inter->_heroOffsetX + object->pivotX(), inter->_heroOffsetY + object->pivotY());

					MessageQueue *mq = new MessageQueue(inter->_messageQueue, 0, 1);

					mq->setObjectCopyForId(object->_id, -1, object->_copyId);
					mq->setFlags(mq->getFlags() | 1);

					if (!(inter->_flags & 0x10000))
						mq->addCommandToEnd(newSetFlags(object->_id, object->_copyId, 128, true));

					mq->addCommandToEnd(newSetFlags(object->_id, object->_copyId, 256, true));
					mq->addCommandToEnd(newSetFlags(subject->_id, subject->_copyId, 256, true));

					Command *cmd = new Command(subject->_id, kCmdMessage, kMsgResetDest, 0, 0, 0, 1, 0, 0, 0);

					cmd->_excFlags |= 3;
					cmd->_param = 0;
					mq->addCommandToEnd(cmd);

					if (!mq->run(subject)) {
						delete mq;

						return 0;
					}

					subject->_flags |= 0x100;
					object->_flags |= 0x100;

					return 1;
				}

				bool walks = false;
				int x;
				int y;

				targetPosition(inter, object, x, y);

				if (Interact_isNear(subject, x, y, inter)) {
					// guard: the scene has a compound
					MessageQueue *mq = compound ? compound->startMove(subject, x, y, 1, static_cast<int16>(inter->_heroStaticId)) : nullptr;

					if (!mq)
						return 0;

					mq->addCommandToEnd(newObjectInteraction(subject, object, inventoryId, 3));
					walks = true;

					Command *cmd = new Command(subject->_id, kCmdMessage, kMsgResetDest, 0, 0, 0, 1, 0, 0, 0);

					cmd->_excFlags |= 3;
					cmd->_x = x;
					cmd->_y = y;
					cmd->_param = 6;
					cmd->_z = object->_id;
					cmd->_invId = object->_copyId;
					cmd->postMessage();
				}

				if (!static_cast<uint16>(inter->_objectStaticId) || !(inter->_flags & 1))
					return 1;

				// guard: the statics of an object that is no animation
				if (!ani || !ani->isIdle())
					return 0;

				if (ani->getMessageQueue())
					ani->setQueue(nullptr);

				if (ani->currStatics() && staticsIdOf(ani) == static_cast<uint16>(inter->_objectStaticId) && !ani->currMovement()) {
					object->_flags |= 0x100;

					if (!(inter->_flags & 0x10000))
						object->_flags |= 0x80;

					return 1;
				}

				MessageQueue *mq = ani->moveToStatic(inter->_objectStaticId);

				if (!mq)
					return 0;

				if (walks) {
					if (!(inter->_flags & 0x10000)) {
						if (mq->_isFinished)
							ani->_flags |= 0x80;
						else
							mq->addCommandToEnd(newSetFlags(ani->_id, ani->_copyId, 128, false));
					}

					mq->addCommandToEnd(newSetFlags(ani->_id, ani->_copyId, 256, false));

					return 1;
				}

				mq->addCommandToEnd(newObjectInteraction(subject, object, inventoryId, 2));

				if (!mq->_isFinished)
					return 1;

				mq->_isFinished = 0;
				ani->setQueue(mq);

				return 1;
			}
		}

		if (subject && inter->_messageQueue && subject->isIdle()) {
			MessageQueue *mq = new MessageQueue(inter->_messageQueue, 0, 1);

			if (!mq->run(subject)) {
				delete mq;

				return 0;
			}
		}

		return 1;
	}

	// guard: the object of an interaction without a hero exists
	if (!object)
		return 0;

	// an object that is no animation is always idle
	if ((ani && !ani->isIdle()) || (object->_flags & 0x100))
		return 0;

	if (inter->_objectStaticId != 0 && (inter->_flags & 1)) {
		// guard: the statics of an object that is no animation
		if (!ani)
			return 0;

		if (ani->currMovement() || !ani->currStatics() || staticsIdOf(ani) != static_cast<uint16>(inter->_objectStaticId)) {
			MessageQueue *mq = ani->moveToStatic(inter->_objectStaticId);

			if (!mq)
				return 0;

			mq->addCommandToEnd(newObjectInteraction(subject, object, inventoryId, 3));

			if (!mq->_isFinished)
				return 1;

			mq->_isFinished = 0;
			ani->setQueue(mq);

			return 1;
		}

		if (ani->getMessageQueue())
			ani->setQueue(nullptr);
	}

	if (inter->_messageQueue) {
		MessageQueue *mq = new MessageQueue(inter->_messageQueue, 0, 1);

		mq->setObjectCopyForId(object->_id, -1, object->_copyId);

		if (!mq->run(nullptr))
			return 0;
	}

	return 1;
}

// MctlCompound_startMove (449C90): the walk across the grids of the scene, vtable +44
MessageQueue *MctlCompound_startMove(MctlCompound *compound, AniObject *ani, float xPos, float yPos, int fuzzyMatch, int staticsId) {
	const int x = static_cast<int>(xPos);
	const int y = static_cast<int>(yPos);
	Common::Array<MctlItem *> &items = compound->_motionControllers;

	if (items.empty() || !ani)
		return nullptr;

	// the click offset of the first grid
	Popovich::MctlGrid *firstGrid = dynamic_cast<Popovich::MctlGrid *>(items[0]->_motionControllerObj.get());
	const int clickOffset = firstGrid ? firstGrid->_clickOffsetY : 0;
	const Common::Point pos = ani->getPos();
	const int startX = pos.x;
	const int startY = clickOffset + pos.y;
	int start = -1;
	int target = -1;

	for (uint i = 0; i < items.size(); i++) {
		Popovich::MctlGrid *grid = dynamic_cast<Popovich::MctlGrid *>(items[i]->_motionControllerObj.get());

		if (!grid || grid->_records.empty() || static_cast<uint16>(ani->_id) != grid->_records[0]._objectId)
			continue;

		const Common::Point startCell = grid->pointToCell(startX, startY);

		if (startCell.x != -1 || startCell.y != -1)
			start = i;

		Common::Point targetCell;
		MctlPerspectiveGrid *perspective = dynamic_cast<MctlPerspectiveGrid *>(grid);

		if (perspective) {
			const Common::Point point = perspective->unprojectToInt(x, y, 1);

			targetCell = grid->pointToCell(point.x, point.y);
		} else {
			targetCell = grid->pointToCell(x, y);
		}

		if ((targetCell.x != -1 || targetCell.y != -1) && !grid->getCell(targetCell.x, targetCell.y))
			target = i;
	}

	if (start == -1 || target == -1)
		return nullptr;

	if (start == target) {
		MotionController *controller = items[start]->_motionControllerObj.get();
		MctlPerspectiveGrid *perspective = dynamic_cast<MctlPerspectiveGrid *>(controller);
		Common::Point point(x, y);

		if (perspective)
			point = perspective->unprojectToInt(x, y, 1);

		return controller->startMove(ani, point.x, point.y, fuzzyMatch, staticsId);
	}

	// the target is behind another grid: to the middle of the end of the first one
	MctlPerspectiveGrid *perspective = dynamic_cast<MctlPerspectiveGrid *>(items[start]->_motionControllerObj.get());

	if (!perspective)
		perspective = dynamic_cast<MctlPerspectiveGrid *>(items[target]->_motionControllerObj.get());

	// guard: the original takes the pixels of a grid that has none
	if (!perspective)
		return nullptr;

	const Common::Point top = perspective->getTopPixel();
	const Common::Point bottomRight = perspective->getBottomRightPixel();
	const int middleX = (top.x + bottomRight.x) / 2;
	int edgeY = bottomRight.y;
	int direction;

	if (y <= edgeY) {
		direction = 1;
		edgeY++;
	} else {
		direction = -1;
	}

	Common::Point point(middleX, edgeY);

	if (dynamic_cast<MctlPerspectiveGrid *>(items[start]->_motionControllerObj.get()))
		point = perspective->unprojectToInt(middleX, edgeY, 1);

	MessageQueue *queue = items[start]->_motionControllerObj->makeQueue(ani, point.x, point.y, 1, staticsId);

	if (!queue)
		return nullptr;

	int messageNum = 0;
	int z = 0;
	int lastX = middleX;
	int lastY = edgeY - (clickOffset + direction);

	if (dynamic_cast<MctlPerspectiveGrid *>(items[target]->_motionControllerObj.get())) {
		const Common::Point point2 = perspective->unprojectToInt(lastX, lastY, 1);

		lastX = point2.x;
		lastY = point2.y;
		messageNum = 1024;
	} else {
		z = 1024;
	}

	Command *last = queue->getCommandByIndex(queue->getCount() - 1);

	last->_x = lastX;
	last->_y = lastY;

	Command *cmd = new Command(ani->_id, kCmdSetFlags, 0, 0, 0, 0, 1, 0, 0, 0);

	cmd->_param = ani->_copyId;
	cmd->_messageNum = messageNum;
	cmd->_z = z;
	cmd->_wait = 0;
	queue->addCommandToEnd(cmd);

	cmd = new Command(ani->_id, kCmdStartWalkTo, 0, x, y, 0, 1, 0, 0, 0);
	cmd->_invId = fuzzyMatch;
	cmd->_param = ani->_copyId;
	cmd->_excFlags |= 2;
	queue->addCommandToEnd(cmd);

	if (!compound->_isEnabled || queue->run(ani))
		return queue;

	delete queue;

	return nullptr;
}

// MctlCompound_makeQueue (44A150): the walk without running it
MessageQueue *MctlCompound_makeQueue(MctlCompound *compound, AniObject *ani, float x, float y, int fuzzyMatch, int staticsId) {
	compound->deactivate();

	for (uint i = 0; i < compound->_motionControllers.size(); i++)
		compound->_motionControllers[i]->_motionControllerObj->deactivate();

	MessageQueue *queue = compound->startMove(ani, x, y, fuzzyMatch, staticsId);

	compound->activate();

	for (uint i = 0; i < compound->_motionControllers.size(); i++)
		compound->_motionControllers[i]->_motionControllerObj->activate();

	return queue;
}

} // End of namespace Dobrynya

} // End of namespace NGI
