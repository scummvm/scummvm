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
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/overrides.h"

namespace NGI {

namespace Dobrynya {

bool Interactions::handleInteraction(AniObject *subj, VisibleObject *obj, int invId) {
	return Dobrynya::InteractionController_handleInteraction(this, subj, obj, invId) != 0;
}

MessageQueue *Motion::startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	return Dobrynya::MctlCompound_startMove(this, subj, x, y, fuzzyMatch, staticsId);
}

MessageQueue *Motion::makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	return Dobrynya::MctlCompound_makeQueue(this, subj, x, y, fuzzyMatch, staticsId);
}

} // End of namespace Dobrynya

} // End of namespace NGI
