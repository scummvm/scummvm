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
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

// The 20 byte move: +4 queue, movement or sound id, +8 delay, +12 percent, +16 flags
// 1 disabled, 2 autostart, 4 movement, 8 sound, 0x10 looped sound
// BehaviorAni: flag 1 disabled, 2 BANI_DONTMOVEWHENTALKING

namespace {

// the BEHAVIOR var of every scene (+28 of the controller, 8 bytes per entry)
struct SceneVar {
	int _sceneId;
	GameVar *_var;
};

Common::Array<SceneVar> &sceneVars() {
	static Common::Array<SceneVar> vars;

	return vars;
}

} // End of anonymous namespace

// BehaviorMove_init (4525A0)
int BehaviorMove_init(BehaviorMove *move, GameVar *var, Scene *scene) {
	*move = BehaviorMove();

	// guard: a move without the attribute flags would crash strstr
	const char *flags = var->getAttrAsString("flags");

	if (!flags)
		flags = "";

	if (strstr(flags, "QDESC_USEMOVEMENT")) {
		move->_movementId = var->getAttrAsInt("id");
		move->_flags |= 4;
	} else if (strstr(flags, "QDESC_USESOUND")) {
		move->_movementId = var->getAttrAsInt("id");
		move->_flags |= 8;

		if (strstr(flags, "QDESC_PLAYSOUNDLOOPED"))
			move->_flags |= 0x10;
	} else {
		move->_messageQueue = scene->findMessageQueue(var->getAttrAsInt("id"));
	}

	// BehaviorMove_init (451140, 200601): the moves can be off and be started at random
	if (g_ngi->usesEngine2006()) {
		if (strstr(flags, "QDESC_DISABLED"))
			move->_flags |= 1;

		if (strstr(flags, "QDESC_ALLOWRANDOMSTART"))
			move->_flags |= 0x20;
	}

	if (strstr(flags, "QDESC_AUTOSTART"))
		move->_flags |= 2;

	move->_delay = var->getAttrAsInt("dwDelay");
	move->_percent = (0x7FFF * static_cast<uint32>(var->getAttrAsInt("dwPercent"))) / 1000u;

	return var->getAttrAsInt("dwPercent");
}

// BehaviorEntry_init (4526E0)
uint BehaviorEntry_init(BehaviorAnim *entry, GameVar *var, Scene *scene, AniObject *ani) {
	uint minDelay = 0xFFFFFFFF;
	int percentSum = 0;

	entry->_flags = 0;
	entry->_behaviorMoves.clear();
	entry->_staticsId = var->getAttrAsInt("id");

	// the original asks the animation for the statics and drops the result (AniObject_getStatic)

	const int count = var->getSubVarsCount();

	if (count > 0) {
		entry->_behaviorMoves.resize(count);

		for (int i = 0; i < count; i++) {
			percentSum += BehaviorMove_init(&entry->_behaviorMoves[i], var->getSubVarByIndex(i), scene);

			if (static_cast<uint>(entry->_behaviorMoves[i]._delay) < minDelay)
				minDelay = entry->_behaviorMoves[i]._delay;
		}

		if (!minDelay && percentSum == 1000)
			entry->_flags |= 1;
	}

	return minDelay;
}

// BehaviorAni_initObjectBehavior (4527B0)
void BehaviorAni_initObjectBehavior(BehaviorAni *behavior, GameVar *var, Scene *scene, AniObject *ani) {
	behavior->clear();

	behavior->_animsCount = var->getSubVarsCount();
	behavior->_counterMax = -1;

	const char *flags = var->getAttrAsString("dwFlags");

	if (flags && strstr(flags, "BANI_DONTMOVEWHENTALKING"))
		behavior->_flags |= 2;

	if (behavior->_animsCount > 0) {
		behavior->_behaviorAnims.resize(behavior->_animsCount);

		for (int i = 0; i < behavior->_animsCount; i++) {
			const uint minDelay = BehaviorEntry_init(&behavior->_behaviorAnims[i], var->getSubVarByIndex(i), scene, ani);

			if (minDelay < static_cast<uint>(behavior->_counterMax))
				behavior->_counterMax = minDelay;
		}
	}
}

// BehaviorAni_initAmbientBehavior (452870)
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

			if (static_cast<uint>(entry._behaviorMoves[i]._delay) < static_cast<uint>(behavior->_counterMax))
				behavior->_counterMax = entry._behaviorMoves[i]._delay;
		}
	}
}

// BehaviorController_initBehavior (452940)
void BehaviorController_initBehavior(BehaviorController *controller, Scene *scene) {
	controller->clear();
	controller->setScene(nullptr);

	if (!scene)
		return;

	const int index = BehaviorController_findSceneVar(scene->_sceneId);

	if (index < 0)
		return;

	controller->setScene(scene);

	GameVar *var = sceneVars()[index]._var;

	if (!var)
		return;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (child->_varName == "AMBIENT") {
			controller->behaviors().push_back(BehaviorAni());
			BehaviorAni_initAmbientBehavior(&controller->behaviors().back(), child, scene);
		} else if (child->_varName == "BHVR_ANI") {
			const int id = child->getAttrAsInt("id");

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

// BehaviorController_clearSceneVars (452E70)
void BehaviorController_clearSceneVars() {
	for (uint i = 0; i < sceneVars().size(); i++)
		delete sceneVars()[i]._var;

	sceneVars().clear();
}

// the move starts as a movement or as a copy of its queue on the animation (452EC0)
static void startMove(AniObject *ani, const BehaviorMove &move) {
	if (move._flags & 4) {
		ani->startMovement(move._movementId, 0, -1);
		return;
	}

	MessageQueue *mq = new MessageQueue(move._messageQueue, 0, 1);

	// MessageQueue_setObjectCopy (453090)
	mq->setObjectCopy(-1, ani->_copyId);
	ani->setQueue(mq);
}

// BehaviorController_updateStaticAniBehavior (452EC0)
void BehaviorController_updateStaticAniBehavior(AniObject *ani, uint counter, const BehaviorAnim &entry) {
	const int count = entry._behaviorMoves.size();

	if (entry._flags & 1) {
		const uint value = g_ngi->_rnd.getRandomNumber(32767);
		uint runPercent = 0;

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

		if ((move._flags & 1) || counter < static_cast<uint>(move._delay))
			continue;

		if (!move._percent)
			continue;

		if (static_cast<uint>(g_ngi->_rnd.getRandomNumber(32767)) <= move._percent) {
			startMove(ani, move);
			return;
		}
	}
}

// BehaviorController_getAniQueue (453110)
BehaviorMove *BehaviorController_getAniQueue(BehaviorController *controller, AniObject *ani, int staticsId, int queueId) {
	Common::Array<BehaviorAni> &items = controller->behaviors();

	for (uint i = 0; i < items.size(); i++) {
		if (items[i]._ani != ani)
			continue;

		for (int j = 0; j < items[i]._animsCount; j++) {
			BehaviorAnim &entry = items[i]._behaviorAnims[j];

			if (entry._staticsId != staticsId)
				continue;

			for (uint k = 0; k < entry._behaviorMoves.size(); k++) {
				BehaviorMove &move = entry._behaviorMoves[k];

				if (move._flags & 4) {
					if (move._movementId == queueId)
						return &move;
				} else if (move._messageQueue && static_cast<uint16>(move._messageQueue->_id) == static_cast<uint16>(queueId)) {
					return &move;
				}
			}
		}
	}

	return nullptr;
}

// BehaviorController_updateBehavior (453240): the ambient item
void BehaviorController_updateBehavior(BehaviorAni *behavior, BehaviorAnim &entry) {
	for (uint i = 0; i < entry._behaviorMoves.size(); i++) {
		BehaviorMove &move = entry._behaviorMoves[i];

		if (move._flags & 1)
			continue;

		if (move._flags & 2) {
			if (move._flags & 8) {
				sound_playById(move._movementId, (move._flags & 0x10) ? 1 : 0, 0, -1);
			} else {
				MessageQueue *mq = new MessageQueue(move._messageQueue, 0, 1);

				mq->next();
			}

			move._flags &= ~2;
		} else if (static_cast<uint>(behavior->_counter) >= static_cast<uint>(move._delay) && move._percent) {
			if (static_cast<uint>(g_ngi->_rnd.getRandomNumber(32767)) > move._percent)
				continue;

			if (move._flags & 8) {
				sound_playById(move._movementId, (move._flags & 0x10) ? 1 : 0, 0, -1);
			} else {
				MessageQueue *mq = new MessageQueue(move._messageQueue, 0, 1);

				mq->next();
			}

			behavior->_counter = 0;
		}
	}
}

// BehaviorController_resetSceneVars (453460)
int BehaviorController_resetSceneVars(GameVar *var) {
	BehaviorController_clearSceneVars();

	return 0;
}

// BehaviorController_findSceneVar (453470)
int BehaviorController_findSceneVar(int sceneId) {
	for (uint i = 0; i < sceneVars().size(); i++) {
		if (sceneVars()[i]._sceneId == sceneId)
			return i;
	}

	return -1;
}

// BehaviorController_addSceneVar (4534A0)
int BehaviorController_addSceneVar(int sceneId, GameVar *var) {
	GameVar *behavior = var->getSubVarByName("BEHAVIOR");

	if (!behavior)
		return 1;

	GameVar *copy = GameVar_ctorCopy(behavior, 1, 0);
	const int index = BehaviorController_findSceneVar(sceneId);

	if (index >= 0) {
		delete sceneVars()[index]._var;
		sceneVars()[index]._sceneId = sceneId;
		sceneVars()[index]._var = copy;
	} else {
		SceneVar entry;

		entry._sceneId = sceneId;
		entry._var = copy;
		sceneVars().push_back(entry);
	}

	return 1;
}

} // End of namespace Popovich

} // End of namespace NGI
