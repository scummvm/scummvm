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

#include "common/file.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

// The 16 byte move: +0 queue or movement or sound id, +4 delay, +8 percent, +12 flags
// 1 disabled, 2 autostart, 4 movement, 8 sound, 0x10 looped sound

// BehaviorMove_init (404F60): the percent attribute
int BehaviorMove_init(BehaviorMove *move, GameVar *var, Scene *scene) {
	*move = BehaviorMove();

	// guard: a move without the attribute flags would crash strstr
	const char *flags = GameVar_getAttrAsString(var, "flags");

	if (!flags)
		flags = "";

	if (strstr(flags, "QDESC_USEMOVEMENT")) {
		move->_movementId = GameVar_getAttrAsInt(var, "id");
		move->_flags |= 4;
	} else if (strstr(flags, "QDESC_USESOUND")) {
		move->_movementId = GameVar_getAttrAsInt(var, "id");
		move->_flags |= 8;

		if (strstr(flags, "QDESC_PLAYSOUNDLOOPED"))
			move->_flags |= 0x10;
	} else {
		move->_messageQueue = scene->findMessageQueue(GameVar_getAttrAsInt(var, "id"));
	}

	if (strstr(flags, "QDESC_AUTOSTART"))
		move->_flags |= 2;

	move->_delay = GameVar_getAttrAsInt(var, "dwDelay");
	move->_percent = (0x7FFF * static_cast<uint32>(GameVar_getAttrAsInt(var, "dwPercent"))) / 1000u;

	return GameVar_getAttrAsInt(var, "dwPercent");
}

// BehaviorEntry_init (405080): the smallest delay of the moves
uint32 BehaviorEntry_init(BehaviorAnim *entry, GameVar *var, Scene *scene, AniObject *ani) {
	uint32 minDelay = 0xFFFFFFFF;
	int percentSum = 0;

	entry->_flags = 0;
	entry->_behaviorMoves.clear();
	entry->_staticsId = GameVar_getAttrAsInt(var, "id");

	// the original asks the animation for the statics and drops the result (AniObject_getStatic)

	const int count = var->getSubVarsCount();

	if (count > 0) {
		entry->_behaviorMoves.resize(count);

		for (int i = 0; i < count; i++) {
			percentSum += BehaviorMove_init(&entry->_behaviorMoves[i], var->getSubVarByIndex(i), scene);

			if (static_cast<uint32>(entry->_behaviorMoves[i]._delay) < minDelay)
				minDelay = entry->_behaviorMoves[i]._delay;
		}

		if (!minDelay && percentSum == 1000)
			entry->_flags |= 1;
	}

	return minDelay;
}

// BehaviorAni_initObjectBehavior (405150)
void BehaviorAni_initObjectBehavior(BehaviorAni *behavior, GameVar *var, Scene *scene, AniObject *ani) {
	behavior->clear();

	behavior->_animsCount = var->getSubVarsCount();
	behavior->_counterMax = -1;

	if (behavior->_animsCount > 0) {
		behavior->_behaviorAnims.resize(behavior->_animsCount);

		for (int i = 0; i < behavior->_animsCount; i++) {
			const uint32 minDelay = BehaviorEntry_init(&behavior->_behaviorAnims[i], var->getSubVarByIndex(i), scene, ani);

			if (minDelay < static_cast<uint32>(behavior->_counterMax))
				behavior->_counterMax = minDelay;
		}
	}
}

// BehaviorAni_initAmbientBehavior (4051D0)
void BehaviorAni_initAmbientBehavior(BehaviorAni *behavior, GameVar *var, Scene *scene) {
	behavior->clear();

	behavior->_animsCount = 1;
	behavior->_counterMax = -1;
	behavior->_behaviorAnims.resize(1);

	BehaviorAnim &entry = behavior->_behaviorAnims[0];
	const int count = var->getSubVarsCount();

	if (count > 0) {
		entry._behaviorMoves.resize(count);

		for (int i = 0; i < count; i++) {
			BehaviorMove_init(&entry._behaviorMoves[i], var->getSubVarByIndex(i), scene);

			if (static_cast<uint32>(entry._behaviorMoves[i]._delay) < static_cast<uint32>(behavior->_counterMax))
				behavior->_counterMax = entry._behaviorMoves[i]._delay;
		}
	}
}

// BehaviorController_initBehavior (405290)
void BehaviorController_initBehavior(BehaviorController *controller, Scene *scene, GameVar *var) {
	controller->clear();
	controller->setScene(scene);

	GameVar *behavior = var ? var->getSubVarByName("BEHAVIOR") : nullptr;

	if (!behavior)
		return;

	for (GameVar *child = behavior->_subVars; child; child = child->_nextVarObj) {
		if (child->_varName == "AMBIENT") {
			controller->behaviors().push_back(BehaviorAni());
			BehaviorAni_initAmbientBehavior(&controller->behaviors().back(), child, scene);
		} else if (child->_varName == "BHVR_ANI") {
			const int id = GameVar_getAttrAsInt(child, "id");

			// every animation of the scene with the id, the copies too
			for (uint i = 0; i < scene->_aniObjects.size(); i++) {
				AniObject *ani = scene->_aniObjects[i];

				if (static_cast<uint16>(ani->_id) != id)
					continue;

				BehaviorAni item;
				BehaviorAni_initObjectBehavior(&item, child, scene, ani);
				item._ani = ani;
				controller->behaviors().push_back(item);
			}
		}
	}
}

// BehaviorController_updateBehavior (4058F0): the ambient item
void BehaviorController_updateBehavior(BehaviorAni *behavior, BehaviorAnim &entry) {
	for (uint i = 0; i < entry._behaviorMoves.size(); i++) {
		BehaviorMove &move = entry._behaviorMoves[i];

		if (move._flags & 1)
			continue;

		if (move._flags & 2) {
			if (move._flags & 8) {
				g_ngi->playSound(move._movementId, (move._flags & 0x10) ? 1 : 0);
			} else {
				MessageQueue *mq = new MessageQueue(move._messageQueue, 0, 1);

				mq->next();
			}

			move._flags &= ~2;
		} else if (static_cast<uint32>(behavior->_counter) >= static_cast<uint32>(move._delay)) {
			if (!move._percent)
				continue;

			if (static_cast<uint32>(g_ngi->_rnd.getRandomNumber(32767)) > move._percent)
				continue;

			if (move._flags & 8) {
				g_ngi->playSound(move._movementId, (move._flags & 0x10) ? 1 : 0);
			} else {
				MessageQueue *mq = new MessageQueue(move._messageQueue, 0, 1);

				mq->next();
			}

			behavior->_counter = 0;
		}
	}
}

// the move starts as a movement or as a copy of its queue on the animation (405730)
static void startMove(AniObject *ani, const BehaviorMove &move) {
	if (move._flags & 4) {
		ani->startMovement(move._movementId, 0, -1);
		return;
	}

	MessageQueue *mq = new MessageQueue(move._messageQueue, 0, 1);

	mq->setObjectCopy(-1, ani->_copyId);
	ani->setQueue(mq);
}

// BehaviorController_updateStaticAniBehavior (405730)
void BehaviorController_updateStaticAniBehavior(AniObject *ani, uint32 counter, const BehaviorAnim &entry) {
	const int count = entry._behaviorMoves.size();

	if (entry._flags & 1) {
		const uint32 value = g_ngi->_rnd.getRandomNumber(32767);
		uint32 runPercent = 0;

		for (int i = 0; i < count; i++) {
			const BehaviorMove &move = entry._behaviorMoves[i];

			if ((move._flags & 1) || !move._percent)
				continue;

			if ((value >= runPercent && value <= runPercent + move._percent) || i == count - 1) {
				startMove(ani, move);
				return;
			}

			runPercent += move._percent;
		}

		return;
	}

	for (int i = 0; i < count; i++) {
		const BehaviorMove &move = entry._behaviorMoves[i];

		if ((move._flags & 1) || counter < static_cast<uint32>(move._delay))
			continue;

		if (!move._percent)
			continue;

		if (static_cast<uint32>(g_ngi->_rnd.getRandomNumber(32767)) <= move._percent) {
			startMove(ani, move);
			return;
		}
	}
}

// loadVarsFromVarFile (44D490): the root of the var tree of the file, null without the file
GameVar *loadVarsFromVarFile(const Common::Path &path) {
	Common::File file;

	if (!file.open(path))
		return nullptr;

	MfcArchive archive(&file);

	return archive.readClass<GameVar>();
}

// Scene_setAniStaticsById (4049D0); guard: no such animation
void Scene_setAniStaticsById(Scene *scene, int aniId, int staticsId) {
	Scene *saved = g_ngi->_currentScene;

	g_ngi->_currentScene = scene;

	AniObject *ani = scene->findAniObjectById(aniId, -1);

	if (ani)
		ani->setStatic(staticsId);

	g_ngi->_currentScene = saved;
}

} // End of namespace Pilot7

} // End of namespace NGI
