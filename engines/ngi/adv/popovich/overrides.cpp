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
#include "ngi/scene.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/overrides.h"

namespace NGI {

namespace Popovich {

// BehaviorController_dtor (452510)
Behavior::~Behavior() {
	BehaviorController_clearSceneVars();
}

void Behavior::initBehavior(Scene *scene, GameVar *var) {
	BehaviorController_initBehavior(this, scene);
}

void Behavior::updateBehavior(BehaviorAni &behaviorInfo, BehaviorAnim &entry) {
	BehaviorController_updateBehavior(&behaviorInfo, entry);
}

void Behavior::updateStaticAniBehavior(AniObject &ani, int delay, const BehaviorAnim &beh) {
	BehaviorController_updateStaticAniBehavior(&ani, delay, beh);
}

// BehaviorController_update (452C50): BANI_DONTMOVEWHENTALKING holds the animation back
bool Behavior::holdsStaticAni(const BehaviorAni &beh) {
	return (beh._flags & 2) && g_ngi->_currentScene && g_ngi->_currentScene->_popovichDialogs && g_ngi->_currentScene->_popovichDialogs->isTalking(1);
}

BehaviorMove *Behavior::getAniQueue(AniObject *ani, int id1, int id2) {
	return BehaviorController_getAniQueue(this, ani, id1, id2);
}

void Interactions::sortInteractions(int sceneId) {
	InteractionController_sortInteractions(this, sceneId);
}

bool Interactions::handleInteraction(AniObject *subj, VisibleObject *obj, int invId) {
	return InteractionController_handleInteraction(this, subj, obj, invId) != 0;
}

MessageQueue *Motion::startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	return MctlCompound_startMove(this, subj, x, y, fuzzyMatch, staticsId);
}

MessageQueue *Motion::makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	return MctlCompound_makeQueue(this, subj, x, y, fuzzyMatch, staticsId);
}

} // End of namespace Popovich

} // End of namespace NGI
