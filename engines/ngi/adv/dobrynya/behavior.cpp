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
#include "ngi/behavior.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

// BehaviorController_replaceMoveId (451FF0)
void BehaviorController_replaceMoveId(BehaviorController *controller, int oldId, int newId) {
	Common::Array<BehaviorAni> &behaviors = controller->behaviors();

	for (uint i = 0; i < behaviors.size(); i++) {
		// only the ambient behaviors have no animation, the moves of the first entry are the ones
		if (behaviors[i]._ani || behaviors[i]._behaviorAnims.empty())
			continue;

		Common::Array<BehaviorMove> &moves = behaviors[i]._behaviorAnims[0]._behaviorMoves;

		for (uint j = 0; j < moves.size(); j++) {
			if (moves[j]._movementId == oldId)
				moves[j]._movementId = newId;
		}
	}
}

// BehaviorController_pickRandomMoveForAni (452210)
int BehaviorController_pickRandomMoveForAni(BehaviorController *controller, int aniId) {
	Common::Array<BehaviorAni> &behaviors = controller->behaviors();
	uint index = 0;

	while (index < behaviors.size()) {
		AniObject *ani = behaviors[index]._ani;

		if (ani && static_cast<uint16>(ani->_id) == aniId && ani->currStatics())
			break;

		index++;
	}

	if (index >= behaviors.size())
		return -1;

	BehaviorAni &behavior = behaviors[index];

	if (behavior._animsCount <= 0)
		return -1;

	const uint16 staticsId = behavior._ani->currStatics()->_id;
	uint anim = 0;

	while (anim < behavior._behaviorAnims.size() && static_cast<uint16>(behavior._behaviorAnims[anim]._staticsId) != staticsId)
		anim++;

	if (anim >= behavior._behaviorAnims.size())
		return -1;

	Common::Array<int> candidates;
	const Common::Array<BehaviorMove> &moves = behavior._behaviorAnims[anim]._behaviorMoves;

	for (uint i = 0; i < moves.size(); i++) {
		if ((moves[i]._flags & 0x20) && (moves[i]._flags & 4))
			candidates.push_back(moves[i]._movementId);
	}

	if (candidates.empty())
		return -1;

	const int pick = static_cast<int>(static_cast<int64>(static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * 0.00003051850947599719 * candidates.size()));

	return candidates[pick];
}

// behavior_pickRandomMoveForAni (42A8A0)
int behavior_pickRandomMoveForAni(int aniId) {
	return BehaviorController_pickRandomMoveForAni(g_ngi->_behaviorManager.get(), aniId);
}

} // End of namespace Dobrynya

} // End of namespace NGI
