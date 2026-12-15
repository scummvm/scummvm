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
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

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

// SET_FLAGS of the animation or the object: the flag in the message and in z
Command *newSetFlags(int objectId, int copyId, int flag, bool messageNumZero) {
	Command *cmd = new Command(objectId, kCmdSetFlags, flag, 0, 0, 0, 1, 0, 0, 0);

	cmd->_param = copyId;
	cmd->_z = flag;

	if (messageNumZero)
		cmd->_messageNum = 0;

	cmd->_excFlags = 3;

	return cmd;
}

// the position of the interaction target for the hero: the offset of the interaction and the object
// at the position of its statics (CInteraction +24, +28)
void targetPosition(const Interact *inter, VisibleObject *object, int &x, int &y) {
	PicAniInfo info;
	// a grid object has no state to keep, the put-back (444F90) is silent for it
	const bool kept = object->getPicAniInfo(info);

	AniObject *ani = asAni(object);

	if (inter->_objectStaticId && ani) {
		ani->_messageQueueId = 0;
		ani->setStatic(inter->_objectStaticId);
	}

	x = inter->_heroOffsetX + object->pivotX();
	y = heroYOffset + inter->_heroOffsetY + object->pivotY();

	if (kept)
		object->setPicAniInfo(info);
}

} // End of anonymous namespace

// interaction_canInteract (4509F0)
bool interaction_canInteract(AniObject *subject, VisibleObject *object, int invId) {
	return canInteractAny(subject, object, invId);
}

// InteractionController_sortInteractions (452090)
void InteractionController_sortInteractions(InteractionController *controller, int sceneId) {
	InteractionController::InteractionList &list = controller->interactions();
	Common::Array<Interact *> items;

	for (InteractionController::InteractionList::iterator i = list.begin(); i != list.end(); ++i)
		items.push_back(*i);

	bool swapped;

	do {
		swapped = false;

		for (int i = 0; i < static_cast<int>(items.size()) - 1; i++) {
			Interact *cur = items[i];
			Interact *next = items[i + 1];
			const int curScene = cur->_sceneId;
			const int nextScene = next->_sceneId;
			bool swap = false;

			if (nextScene < curScene) {
				if (curScene != sceneId)
					swap = true;
			} else if (nextScene != curScene) {
				if (curScene > 0 && nextScene == sceneId)
					swap = true;
			} else {
				const uint16 nextObject = next->_objectId;
				const uint16 curObject = cur->_objectId;

				if (nextObject < curObject) {
					swap = true;
				} else if (nextObject == curObject) {
					const int16 nextCursor = next->_cursorObjectId;
					const int16 curCursor = cur->_cursorObjectId;

					if (nextCursor != -1) {
						if (nextCursor == -2) {
							if (curCursor == -1)
								swap = true;
						} else if (curCursor == -1 || curCursor == -2) {
							swap = true;
						}
					}

					if (!swap && nextCursor == curCursor) {
						const uint64 nextState = (static_cast<uint64>(static_cast<uint32>(next->_objectState2)) << 32) | static_cast<uint32>(next->_objectState1);
						const uint64 curState = (static_cast<uint64>(static_cast<uint32>(cur->_objectState2)) << 32) | static_cast<uint32>(cur->_objectState1);

						if (nextState > curState)
							swap = true;
					}
				}
			}

			if (swap) {
				items[i] = next;
				items[i + 1] = cur;
				swapped = true;
			}
		}
	} while (swapped);

	list.clear();

	for (uint i = 0; i < items.size(); i++)
		list.push_back(items[i]);
}

// InteractionController_handleInteraction (4510A0)
int InteractionController_handleInteraction(InteractionController *controller, AniObject *subject, VisibleObject *object, int invId) {
	InteractionController::InteractionList &list = controller->interactions();
	const int16 inventoryId = invId;
	MctlCompound *compound = g_ngi->_currentScene ? getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId) : nullptr;
	AniObject *ani = asAni(object);

	if (subject && (!subject->isIdle() || (subject->_flags & 0x100)))
		return 0;

	Interact *inter = nullptr;
	Interact *previous = nullptr;
	int minDuration = 0xFFFF;

	if (list.empty())
		return 0;

	for (InteractionController::InteractionList::iterator it = list.begin(); it != list.end(); ++it) {
		Interact *candidate = *it;

		if (!candidate->canRun(subject, object, inventoryId))
			continue;

		if ((inter || candidate->_heroId) && (!object || static_cast<uint16>(candidate->_cursorObjectId) != static_cast<uint16>(object->_id))) {
			int duration;

			// guard: the original reads the object and the hero without a test
			if (!object || !subject)
				return 0;

			if (candidate->_messageQueue)
				candidate->_messageQueue->calcDuration(subject);

			int x;
			int y;

			targetPosition(candidate, object, x, y);

			if (ABS(x - subject->pivotX()) > 1 || ABS(y - subject->pivotY() - heroYOffset) > 1) {
				// guard: the scene has a compound
				MessageQueue *mq = compound ? compound->makeQueue(subject, x, y, 1, candidate->_heroStaticId) : nullptr;

				if (mq) {
					duration = mq->calcDuration(subject);
					delete mq;
				} else {
					duration = 0x10000;
				}

				inter = previous;
			} else {
				duration = 0;
			}

			if (duration < minDuration && (!inter || (inter->_objectState2 == candidate->_objectState2 && inter->_objectState1 == candidate->_objectState1))) {
				inter = candidate;
				minDuration = duration;
				previous = candidate;
			}
		} else {
			inter = candidate;
			break;
		}
	}

	if (!inter)
		return 0;

	if (inter->_heroId) {
		if (object) {
			if (!subject)
				return 1;

			if (static_cast<uint16>(inter->_cursorObjectId) != static_cast<uint16>(object->_id)) {
				if (inter->isOverlapping(subject, object)) {
					if (ani) {
						ani->setQueue(nullptr);

						if (inter->_objectStaticId)
							ani->setStatic(inter->_objectStaticId);

						if (!(inter->_flags & 0x10000))
							object->_flags |= 0x80;
					}

					if (!inter->_messageQueue)
						return 0;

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

				if (ABS(x - subject->pivotX()) > 1 || ABS(y - subject->pivotY() - heroYOffset) > 1
						|| (inter->_heroStaticId != 0 && staticsIdOf(subject) != inter->_heroStaticId)) {
					// guard: the scene has a compound
					MessageQueue *mq = compound ? compound->startMove(subject, x, y, 1, inter->_heroStaticId) : nullptr;

					if (!mq)
						return 0;

					Command *cmd = new Command(subject->_id, kCmdObjectInteraction, 0, 0, 0, 0, 1, 0, 0, 0);

					cmd->_x = object->_id;
					cmd->_y = object->_copyId;
					cmd->_param = subject->_copyId;
					cmd->_excFlags = 3;
					cmd->_z = objectKind(object);
					cmd->_invId = static_cast<uint16>(inventoryId);
					mq->addCommandToEnd(cmd);
					walks = true;

					cmd = new Command(subject->_id, kCmdMessage, kMsgResetDest, 0, 0, 0, 1, 0, 0, 0);
					cmd->_excFlags |= 3;
					cmd->_x = x;
					cmd->_y = y;
					cmd->_param = 6;
					cmd->_z = object->_id;
					cmd->_invId = object->_copyId;
					cmd->postMessage();
				}

				if (inter->_objectStaticId == 0 || !(inter->_flags & 1))
					return 1;

				// guard: the statics of an object that is no animation
				if (!ani || !ani->isIdle())
					return 0;

				if (ani->getMessageQueue())
					ani->setQueue(nullptr);

				if (ani->currStatics() && staticsIdOf(ani) == inter->_objectStaticId && !ani->currMovement()) {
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

				Command *cmd = new Command(subject->_id, kCmdObjectInteraction, 0, 0, 0, 0, 1, 0, 0, 0);

				cmd->_x = object->_id;
				cmd->_y = object->_copyId;
				cmd->_param = subject->_copyId;
				cmd->_excFlags = 2;
				cmd->_z = objectKind(object);
				cmd->_invId = static_cast<uint16>(inventoryId);
				mq->addCommandToEnd(cmd);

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

		if (ani->currMovement() || !ani->currStatics() || staticsIdOf(ani) != inter->_objectStaticId) {
			MessageQueue *mq = ani->moveToStatic(inter->_objectStaticId);

			if (!mq)
				return 0;

			Command *cmd = new Command(subject ? subject->_id : 0, kCmdObjectInteraction, 0, 0, 0, 0, 1, 0, 0, 0);

			cmd->_x = object->_id;
			cmd->_y = object->_copyId;
			cmd->_param = subject ? subject->_copyId : 0;
			cmd->_excFlags = 3;
			cmd->_z = objectKind(object);
			cmd->_invId = static_cast<uint16>(inventoryId);
			mq->addCommandToEnd(cmd);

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

// MctlCompound_startMove (44FD60)
MessageQueue *MctlCompound_startMove(MctlCompound *compound, AniObject *ani, float x, float y, int fuzzyMatch, int staticsId) {
	// guard: a compound without a controller
	if (!compound->getNumChildren())
		return nullptr;

	return compound->getChild(0)->startMove(ani, x, y, fuzzyMatch, staticsId);
}

// MctlCompound_makeQueue (44FD90)
MessageQueue *MctlCompound_makeQueue(MctlCompound *compound, AniObject *ani, float x, float y, int fuzzyMatch, int staticsId) {
	const int xpos = static_cast<int>(x);
	const int ypos = static_cast<int>(y);
	Common::Array<MctlItem *> &items = compound->_motionControllers;
	int start = -1;
	int target = -1;

	if (!ani)
		return nullptr;

	// one controller without a react region takes every walk
	if (items.size() == 1 && !items[0]->_movGraphReactObj)
		return items[0]->_motionControllerObj->makeQueue(ani, x, y, fuzzyMatch, staticsId);

	for (uint i = 0; i < items.size(); i++) {
		if (items[i]->_movGraphReactObj && items[i]->_movGraphReactObj->hitTest(ani->pivotX(), ani->pivotY())) {
			start = i;
			break;
		}
	}

	for (uint i = 0; i < items.size(); i++) {
		if (items[i]->_movGraphReactObj && items[i]->_movGraphReactObj->hitTest(xpos, ypos)) {
			target = i;
			break;
		}
	}

	if (start == -1 || target == -1)
		return nullptr;

	if (start == target)
		return items[start]->_motionControllerObj->makeQueue(ani, x, y, fuzzyMatch, staticsId);

	double distance;
	MctlConnectionPoint *point = compound->getNextPoint(ani->pivotX(), ani->pivotY(), start, xpos, ypos, target, &distance);

	if (!point)
		return nullptr;

	MessageQueue *mq = items[start]->_motionControllerObj->makeQueue(ani, point->_x, point->_y, 1, point->_mirror);

	if (!mq)
		return nullptr;

	for (uint i = 0; i < point->_messageQueueObj->getCount(); i++) {
		Command *cmd = new Command(point->_messageQueueObj->getCommandByIndex(i));

		cmd->_excFlags |= 2;
		mq->addCommandToEnd(cmd);
	}

	Command *cmd = new Command(ani->_id, kCmdStartWalkTo, 0, xpos, ypos, 0, 1, 0, 0, 0);

	cmd->_invId = fuzzyMatch;
	cmd->_param = ani->_copyId;
	cmd->_excFlags |= 2;
	mq->addCommandToEnd(cmd);

	return mq;
}

// MctlCompound_getMotionController (450650)
MotionController *MctlCompound_getMotionController(MctlCompound *compound, int index) {
	return compound->getChild(index);
}

} // End of namespace Popovich

} // End of namespace NGI
