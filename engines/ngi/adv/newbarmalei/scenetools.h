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

#ifndef NGI_NEWBARMALEI_SCENETOOLS_H
#define NGI_NEWBARMALEI_SCENETOOLS_H

#include "common/rect.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

/** The degrees to radians factor of the exe (a double of 3.1415926535 / 180) */
const double kDegrees = 0.017453292519444445;

/** (int)(__int64)(v + 0.5) for v >= 0 and (v - 0.5) for v < 0: the compiler pattern for rounding */
inline int roundAway(double value) {
	return static_cast<int>(static_cast<int64>(value + (value < 0.0 ? -0.5 : 0.5)));
}

/** IntersectRect: true when the common part is not empty */
inline bool intersectRect(const Common::Rect &a, const Common::Rect &b) {
	const int left = MAX(a.left, b.left);
	const int right = MIN(a.right, b.right);
	const int top = MAX(a.top, b.top);
	const int bottom = MIN(a.bottom, b.bottom);

	return left < right && top < bottom;
}

/** Movement_setPhaseDelays (471E10): the same delay for every phase of a plain movement */
inline void setPhaseDelays(Movement *movement, int delay) {
	if (movement->_currMovement)
		return;

	for (uint i = 0; i < movement->_phases.size(); i++)
		movement->_phases[i]->_delay = delay;
}

/** MessageQueue_ctorCopy (46D300) of a scene queue; flag 1 gives the copy its own commands */
inline MessageQueue *copyQueue(Scene *scene, int queueId, int copyFlag = 0) {
	MessageQueue *source = scene ? scene->queueById(queueId) : nullptr;

	// crash guard: the original copies the queue without a test
	if (!source)
		return nullptr;

	return new MessageQueue(source, 0, copyFlag);
}

/** A copy of a queue of the scene runs on the object (AniObject_queueMessageQueue) */
inline void queueCopy(Scene *scene, AniObject *ani, int queueId) {
	Ani::queueMessageQueue(ani, copyQueue(scene, queueId));
}

/** SoundList_getSoundById (47C020) on the list of the scene; none when there is no such sound */
inline Sound *sceneSound(Game &game, Scene *scene, int id) {
	SoundList *list = scene ? game._sound.list(scene->_sceneId) : nullptr;

	return list ? list->byId(id) : nullptr;
}

/** The sound of the scene stops when it has a buffer */
inline void stopSceneSound(Game &game, Scene *scene, int id) {
	Sound *sound = sceneSound(game, scene, id);

	if (sound && sound->buffer())
		sound->buffer()->stop();
}

/** A copy of a queue of the scene that is for one object (MessageQueue_setObjectCopyForId) */
inline MessageQueue *copyQueueFor(Scene *scene, int queueId, bool deep, int aniId, int copyId) {
	MessageQueue *queue = copyQueue(scene, queueId, deep);

	if (queue)
		Ani::setQueueObject(queue, aniId, copyId);

	return queue;
}

/** The queue of the scene itself (not a copy) is for one object from now on */
inline void setTemplateQueue(Scene *scene, int queueId, int aniId, int copyId) {
	MessageQueue *queue = scene ? scene->queueById(queueId) : nullptr;

	// crash guard: the original takes the queue without a test
	if (queue)
		Ani::setQueueObject(queue, aniId, copyId);
}

/** The queue that AniObject_moveToStaticOrIdle made goes when it holds nothing */
inline void dropIdleQueue(MessageQueue *queue) {
	if (queue && queue->_id == 3333 && !queue->getCommandByIndex(0))
		delete queue;
}

/** AniObject_queueMessageQueue with a queue; nothing without the object or the queue */
inline void queueOn(AniObject *ani, MessageQueue *queue) {
	// crash guard: the original takes both without a test
	if (ani && queue)
		Ani::queueMessageQueue(ani, queue);
}

/** MessageQueue_next of a copy; a missing queue is crash guarded */
inline void runQueue(MessageQueue *queue) {
	if (queue)
		queue->next();
}

/** A copy of the queue of the scene runs */
inline void startQueue(Scene *scene, int queueId, int copyFlag = 0) {
	if (MessageQueue *queue = copyQueue(scene, queueId, copyFlag))
		queue->next();
}

/** The queue goes to the global list and the object runs it (AniObject_queueMessageQueue) */
inline void runOnObject(AniObject *ani, MessageQueue *queue) {
	// crash guard: the original takes the queue without a test
	if (!queue)
		return;

	g_ngi->_globalMessageQueueList->addMessageQueue(queue);
	Ani::queueMessageQueue(ani, queue);
}

/** The animation of another scene joins this scene when it is not there; none without it */
inline AniObject *takeFromScene(Game &game, int sceneId, int aniId) {
	AniObject *ani = game.sceneById(sceneId)->aniById(aniId, 0);

	// crash guard: the original takes the animation without a test
	if (ani && !game._scene->aniById(aniId, 0))
		game._scene->enterAni(ani, true);

	return ani;
}

/** The id of the movement that runs, 0 without one */
inline int movementIdOf(const AniObject *ani) {
	Movement *movement = ani->currMovement();

	return movement ? (movement->_id & 0xFFFF) : 0;
}

/** The id of the statics the object stands in, 0 without one */
inline int staticsIdOf(const AniObject *ani) {
	Statics *statics = ani->currStatics();

	return statics ? (statics->_id & 0xFFFF) : 0;
}

/** Scene1673_isHeroFacingRight (41CDE0): the movement or statics is not turned over */
inline bool facesRight(const AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (movement)
		return (movement->_currMovement != nullptr) == (movement->_flipFlag != 0);

	Statics *statics = ani->currStatics();

	if (statics)
		return !(statics->_id & 0x4000);

	return true;
}

/** GameObject_setFlags (468630): the flags 2 and 4 of the object are set or cleared */
inline void setObjectFlags(GameObject *object, bool flag2, bool flag4) {
	object->_flags = flag2 ? (object->_flags | 2) : (object->_flags & ~2);
	object->_flags = flag4 ? (object->_flags | 4) : (object->_flags & ~4);
}

/** GameObject_setFlags2 (468670): the flags 8 and 0x10 of the object are set or cleared */
inline void setObjectFlags2(GameObject *object, bool flag8, bool flag10) {
	object->_flags = flag8 ? (object->_flags | 8) : (object->_flags & ~8);
	object->_flags = flag10 ? (object->_flags | 0x10) : (object->_flags & ~0x10);
}

/** The width of the first picture of the scene (PictureObject_getFullSize of the background) */
inline int backgroundWidth(Scene *scene) {
	if (!scene || scene->_pictureObjects.empty())
		return 0;

	return scene->_pictureObjects[0]->getFullSize().x;
}

/** The message that the scene code sends to the handler of the game */
inline void postMessage(Game &game, int pid, int kind, int x = 0, int y = 0, int z = 0) {
	game.post(new Message(pid, kind, x, y, z, 1, 0, 0, 0));
}

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif
