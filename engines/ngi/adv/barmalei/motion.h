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

#ifndef NGI_BARMALEI_MOTION_H
#define NGI_BARMALEI_MOTION_H

#include "ngi/ngi.h"

namespace NGI {

class Statics;
class Movement;

namespace Barmalei {

/** The animations of New Barmaley: the movements, the statics and the queue that waits for them */
namespace Ani {

/** updateGlobalMessageQueue (4733E0): the queue goes on */
void updateQueue(int queueId, int aniId);
/** AniObject_deleteQueue (473FE0): the queue of the object goes */
void deleteQueue(AniObject *ani);
/** AniObject_reset (476FE0) */
void reset(AniObject *ani);

/** AniObject_startAnim (473470): false when the object is busy or has no such movement */
bool startAnim(AniObject *ani, int movementId, int queueId);
/** AniObject_startAnimEx (473760): the movement starts again when it is over */
bool startAnimEx(AniObject *ani, int movementId, int queueId);
/** AniObject_setStepMove (473790) */
void setStepMove(AniObject *ani, int limitX, int limitY, int stepX, int stepY);
/** AniObject_stopAnim (4737C0) and AniObject_stopAnimPlain (473AC0) */
void stopAnim(AniObject *ani);
void stopAnimPlain(AniObject *ani);
/** AniObject_setStaticsAt (4730B0): the object stands at the start of the movement */
bool setStaticsAt(AniObject *ani, int x, int y, int movementId, int queueId);
/** AniObject_startMovementAt (4731D0) */
bool startMovementAt(AniObject *ani, int x, int y, int movementId, int queueId);
/** AniObject_hide (473360), AniObject_setDraw2 (473380), AniObject_setFlags40 (4733B0) */
void hide(AniObject *ani);
void setReflection(AniObject *ani, bool state);
void setFlags40(AniObject *ani, bool state);
/** AniObject_enableStaticsPhases (472FD0): the movements get the phase of their statics */
void enableStaticsPhases(AniObject *ani);
/** AniObject_disableStaticsPhases (473040) */
void disableStaticsPhases(AniObject *ani);
/** AniObject_overlapsTiled (475150): a cell of the grid that has an id meets the other object */
bool overlapsTiled(AniObject *ani, AniObject *other, int &objectId);

/** AniObject_getMirrorMovementId (4752A0): the id of the one that runs back, or 0 */
int mirrorMovementId(AniObject *ani, int movementId);
/** AniObject_getMovementIdByEndStatics (4770A0): the first one that ends there, or 0 */
int movementIdByEndStatics(AniObject *ani, int staticsId);
/** AniObject_getMovementIdByStartStatics (4770E0): the first one that starts there, or 0 */
int movementIdByStartStatics(AniObject *ani, int staticsId);
/** AniObject_gotoMovementEnd (474920) */
void gotoMovementEnd(AniObject *ani);
/** AniObject_trySetMessageQueue (4749C0) */
bool trySetMessageQueue(AniObject *ani, int messageNum, int queueId);
/** AniObject_queueMessageQueue (474020) */
void queueMessageQueue(AniObject *ani, MessageQueue *queue);

/** AniObject_makeRunQueue (4752F0): the queue that brings the object to the target statics */
MessageQueue *makeRunQueue(AniObject *ani, int targetX, int targetY, int cycleCount, uint16 *cycle, int endStatics, bool vertical, int startStatics, int startX, int startY, bool fit);
/** AniObject_makeRunQueueTo (487DA0): one run movement, the rest is fitted on both axes */
MessageQueue *makeRunQueueTo(AniObject *ani, int targetX, int targetY, int movementId, int endStatics);

/** AniObject_moveToStatic (473AD0): the queue of the walk, none when the object stands there */
MessageQueue *moveToStatic(AniObject *ani, int staticsId);
/** AniObject_moveToStaticOrIdle (473BB0) */
MessageQueue *moveToStaticOrIdle(AniObject *ani, int staticsId);
/** AniObject_moveToStaticWait (473E20) */
void moveToStaticWait(AniObject *ani, int staticsId);
/** AniObject_setStatic (473C40): the object is at the statics at once */
void setStatic(AniObject *ani, int staticsId);
/** sub_473EB0: the queue that brings the object to the start of the movement and plays it */
MessageQueue *startMovementQueue(AniObject *ani, int movementId);

/** AniObject_getCurrDimensions (474A00): the picture size of the current movement or statics */
Common::Point currentSize(AniObject *ani);
/** MessageQueue_setObjectCopyForId (46E0B0): every command is for the object */
void setQueueObject(MessageQueue *queue, int id, int copy);

/** AniObject_pixelOverlap (474BE0): both shown, a pixel of the pictures overlaps */
bool pixelOverlap(AniObject *ani, AniObject *other);

/** Hero_isWalkMovement (436820): the movement is a walk of the hero, or the statics a stand */
bool isWalk(AniObject *ani);
/** Hero_isWalkMovementNoTurn (436910): a walk that is not a turn */
bool isWalkNoTurn(AniObject *ani);

/** AniObject_update (4740B0): a step of the object */
void update(AniObject *ani);

/** AniObject_addStatics (472C00): the statics of another object joins the list of this one */
void addStatics(AniObject *ani, Statics *statics);
/** sub_472D30: the statics leaves the list (the object does not free it) */
void removeStatics(AniObject *ani, Statics *statics);
/** AniObject_addMovement (472B60): a plain movement goes before the trailing reversed ones */
void addMovement(AniObject *ani, Movement *movement);
/** AniObject_removeMovement (472C90): the movement and its reversed one leave the list */
void removeMovement(AniObject *ani, Movement *movement);

/** Movement_getOriginOffset (472010): the offset from the first frame to the last, from the current
 *  frame with keepFrame; toStart walks back to the first frame instead */
Common::Point originOffset(Movement *movement, bool keepFrame, bool toStart);
/** AniObject_getQueueDisplacement (476E40): the offsets of the movements of an object in a queue */
Common::Point queueDisplacement(AniObject *ani, MessageQueue *queue);
/** AniObject_getChainOffset (476F10): the step at the start of the second queue, when the last
 *  movement of the first queue ends where it starts */
Common::Point chainOffset(AniObject *ani, MessageQueue *first, MessageQueue *second);

}

}

}

#endif
